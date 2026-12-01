// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include <algorithm>
#include <cmath>
#include <numeric>
#include <opencv2/imgproc.hpp>

#include "armor_detector/armor_detector.hpp"

namespace fyt::auto_aim
{
namespace
{
constexpr size_t max_rescue_candidates = 2;

cv::Rect componentBounds(const cv::Mat & stats, int label)
{
  return {
    stats.at<int>(label, 0), stats.at<int>(label, 1), stats.at<int>(label, 2),
    stats.at<int>(label, 3)};
}

bool nearby(const cv::Rect & a, const cv::Rect & b, int gap)
{
  return std::max({0, a.x - b.br().x, b.x - a.br().x}) <= gap &&
         std::max({0, a.y - b.br().y, b.y - a.br().y}) <= gap;
}

bool duplicateRegion(const Armor & a, const Armor & b)
{
  std::vector<cv::Point2f> intersection;
  const double overlap = cv::intersectConvexConvex(a.landmarks(), b.landmarks(), intersection);
  const double total = cv::contourArea(a.landmarks()) + cv::contourArea(b.landmarks()) - overlap;
  return total > 0 && overlap / total >= 0.5;
}

bool possibleGeometry(Armor armor, int area, const DigitParams & params, bool upright_only)
{
  auto acceptedByAnyAllowed = [&](Armor candidate) {
    for (const auto & number : params.allowed_numbers) {
      candidate.number = number;
      if (params.evaluateCandidate(candidate, area).accepted()) return true;
    }
    return false;
  };
  if (acceptedByAnyAllowed(armor)) return true;
  if (upright_only) return false;
  // Classification has not established the semantic width/height yet.
  std::rotate(armor.corners.begin(), armor.corners.begin() + 1, armor.corners.end());
  return acceptedByAnyAllowed(armor);
}
}  // namespace

void Detector::rescueAngleCandidates(
  const cv::Mat & input, const cv::Mat & labels, const cv::Mat & stats, cv::Point image_offset,
  cv::Point region_offset, cv::Size region_size, size_t frame_pixels,
  const std::vector<Armor> & prepared, const std::vector<cv::Point> & origins,
  const std::vector<int> & areas)
{
  const bool upright_only = classifier && classifier->upright_only;
  std::vector<Armor> candidates;
  std::vector<cv::Point> candidate_origins;
  std::vector<int> candidate_areas;
  const auto append = [&](Armor armor, cv::Point origin, int area) {
    if (
      candidates.size() >= max_rescue_candidates ||
      !possibleGeometry(armor, area, digit_params, upright_only) ||
      std::any_of(candidates.begin(), candidates.end(), [&](const Armor & previous) {
        return duplicateRegion(armor, previous);
      }))
      return;
    candidates.push_back(std::move(armor));
    candidate_origins.push_back(origin);
    candidate_areas.push_back(area);
  };

  // Bound grouping independently of the inference budget. Reuse existing labels;
  // a merged candidate contains only current, actually observed foreground pixels.
  std::vector<int> seeds;
  for (int label = 1; label < stats.rows; ++label) {
    const auto bounds = componentBounds(stats, label);
    const int area = stats.at<int>(label, 4);
    if (
      area >= std::max(1, digit_params.min_area / 8) &&
      area <= frame_pixels * digit_params.max_area_fraction && bounds.x + region_offset.x > 0 &&
      bounds.y + region_offset.y > 0 && bounds.br().x + region_offset.x < region_size.width &&
      bounds.br().y + region_offset.y < region_size.height &&
      std::min(bounds.width, bounds.height) >= 2)
      seeds.push_back(label);
  }
  const size_t seed_count = std::min<size_t>(64, seeds.size());
  std::partial_sort(seeds.begin(), seeds.begin() + seed_count, seeds.end(), [&](int a, int b) {
    return stats.at<int>(a, 4) > stats.at<int>(b, 4);
  });
  seeds.resize(seed_count);
  for (size_t anchor = 0; anchor < std::min<size_t>(8, seeds.size()); ++anchor) {
    if (candidates.size() >= max_rescue_candidates) break;
    auto bounds = componentBounds(stats, seeds[anchor]);
    const int gap = std::clamp(cvRound(std::max(bounds.width, bounds.height) * 0.06), 2, 8);
    std::vector<int> group{seeds[anchor]};
    for (int pass = 0; pass < 3 && group.size() < 4; ++pass) {
      const auto previous_size = group.size();
      for (const int neighbor : seeds) {
        if (group.size() >= 4) break;
        const auto next = componentBounds(stats, neighbor);
        const auto combined = bounds | next;
        if (
          std::find(group.begin(), group.end(), neighbor) == group.end() &&
          nearby(bounds, next, gap) && combined.width <= 512 && combined.height <= 512) {
          group.push_back(neighbor);
          bounds = combined;
        }
      }
      if (group.size() == previous_size) break;
    }
    if (group.size() < 2 || bounds.width > 512 || bounds.height > 512) continue;
    int area = 0;
    for (const int label : group) area += stats.at<int>(label, 4);
    if (
      area < digit_params.min_area || area > frame_pixels * digit_params.max_area_fraction ||
      std::min(bounds.width, bounds.height) < digit_params.min_side ||
      std::max(
        static_cast<double>(bounds.width) / bounds.height,
        static_cast<double>(bounds.height) / bounds.width) > digit_params.max_aspect_ratio)
      continue;
    Armor merged;
    merged.component_mask = cv::Mat::zeros(bounds.size(), CV_8UC1);
    for (const int label : group) {
      cv::Mat part;
      cv::compare(labels(bounds), label, part, cv::CMP_EQ);
      cv::bitwise_or(merged.component_mask, part, merged.component_mask);
    }
    const auto origin = bounds.tl() + image_offset;
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(
      merged.component_mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE, origin);
    std::vector<cv::Point> points;
    for (const auto & contour : contours)
      points.insert(points.end(), contour.begin(), contour.end());
    if (points.size() < 4) continue;
    assignBoxCorners(merged, points);
    append(std::move(merged), origin, area);
  }

  std::vector<size_t> order(prepared.size());
  std::iota(order.begin(), order.end(), 0);
  std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) {
    return prepared[a].confidence > prepared[b].confidence;
  });
  for (const size_t index : order) {
    if (candidates.size() >= max_rescue_candidates) break;
    append(prepared[index], origins[index], areas[index]);
  }
  if (candidates.empty()) return;
  classifier->classifyRescueBatch(candidates, candidate_origins);
  for (size_t index = 0; index < candidates.size(); ++index) {
    auto & armor = candidates[index];
    auto evaluation = digit_params.evaluateCandidate(armor, candidate_areas[index]);
    const bool classified = std::isfinite(armor.confidence) &&
                            armor.confidence >= classifier->threshold &&
                            armor.number != "negative" && armor.number != "base";
    using Reason = rm_interfaces::msg::DebugArmor;
    if (classified) {
      ++debug_armors.classified_candidates;
      if (
        evaluation.accepted() && !passesLedPhysicalCheck(input, armor, candidate_origins[index])) {
        evaluation.rejection_reason = Reason::CLASSIFIER_REJECTED;
      }
    } else {
      evaluation.rejection_reason = Reason::LOW_CONFIDENCE;
    }
    armor.pose_points_valid = evaluation.accepted();
    rm_interfaces::msg::DebugArmor debug;
    debug.center_x = static_cast<int>(armor.center.x);
    debug.type = armorTypeToString(armor.type);
    debug.number = armor.number;
    debug.confidence = armor.confidence;
    debug.area = candidate_areas[index];
    debug.quarter_turns_ccw = armor.quarter_turns_ccw;
    debug.rejection_reason = evaluation.rejection_reason;
    debug.aspect_ratio = evaluation.aspect_ratio;
    debug.fill_ratio = evaluation.fill_ratio;
    debug.accepted = armor.pose_points_valid;
    if (debug.accepted) {
      ++debug_armors.filtered_candidates;
      armors_.push_back(std::move(armor));
    }
    debug_armors.data.push_back(std::move(debug));
  }
}
}  // namespace fyt::auto_aim
