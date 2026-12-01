// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include "armor_detector/single_target_selector.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <opencv2/imgproc.hpp>
#include <stdexcept>

namespace fyt::auto_aim
{
namespace
{
bool validMeasurement(const Armor & armor)
{
  if (
    !std::isfinite(armor.center.x) || !std::isfinite(armor.center.y) ||
    !std::isfinite(armor.confidence) || armor.confidence <= 0 || armor.confidence > 1 ||
    armor.number.empty() || armor.type != ArmorType::SMALL || !armor.pose_points_valid)
    return false;
  for (const auto & p : armor.corners)
    if (!std::isfinite(p.x) || !std::isfinite(p.y)) return false;
  const auto points = armor.landmarks();
  // Preserve semantic BL, TL, TR, BR winding; never reorder a measured quad.
  const double area = cv::contourArea(points, true);
  return cv::isContourConvex(points) && std::isfinite(area) && area > 1.0 &&
         cv::pointPolygonTest(points, armor.center, false) >= 0;
}

double diagonal(const Armor & armor)
{
  return std::max(
    cv::norm(armor.corners[0] - armor.corners[2]), cv::norm(armor.corners[1] - armor.corners[3]));
}

double associationCost(
  const Armor & candidate, const Armor & previous, const SingleTargetOptions & options)
{
  const double infinity = std::numeric_limits<double>::infinity();
  if (candidate.number != previous.number || candidate.type != previous.type) return infinity;
  const double ratio =
    std::sqrt(cv::contourArea(candidate.landmarks()) / cv::contourArea(previous.landmarks()));
  if (ratio > options.max_scale_ratio || ratio < 1.0 / options.max_scale_ratio) return infinity;
  const double previous_size = diagonal(previous), candidate_size = diagonal(candidate);
  const double gate =
    options.center_gate_px + options.center_gate_scale * std::max(previous_size, candidate_size);
  const double displacement = cv::norm(candidate.center - previous.center);
  if (displacement > gate) return infinity;
  double squared_error = 0;
  for (size_t i = 0; i < candidate.corners.size(); ++i) {
    const auto difference = (candidate.corners[i] - candidate.center) / candidate_size -
                            (previous.corners[i] - previous.center) / previous_size;
    squared_error += difference.dot(difference);
  }
  const double corner_error = std::sqrt(squared_error / 4);
  // Semantic-index comparison permits modest rotation/deformation but rejects
  // cyclic corner relabels. Trying all cyclic alignments would hide that error.
  constexpr double max_corner_error = 0.35;
  if (!std::isfinite(corner_error) || corner_error > max_corner_error) return infinity;
  return displacement / gate + corner_error + std::abs(std::log(ratio));
}

bool preferred(const Armor & candidate, const Armor & incumbent, cv::Size image_size)
{
  if (candidate.confidence != incumbent.confidence)
    return candidate.confidence > incumbent.confidence;
  const cv::Point2f image_center(image_size.width / 2.0f, image_size.height / 2.0f);
  const double candidate_distance = cv::norm(candidate.center - image_center);
  const double incumbent_distance = cv::norm(incumbent.center - image_center);
  if (candidate_distance != incumbent_distance) return candidate_distance < incumbent_distance;
  if (candidate.center.x != incumbent.center.x) return candidate.center.x < incumbent.center.x;
  if (candidate.center.y != incumbent.center.y) return candidate.center.y < incumbent.center.y;
  if (candidate.number != incumbent.number) return candidate.number < incumbent.number;
  for (size_t i = 0; i < candidate.corners.size(); ++i) {
    if (candidate.corners[i].x != incumbent.corners[i].x)
      return candidate.corners[i].x < incumbent.corners[i].x;
    if (candidate.corners[i].y != incumbent.corners[i].y)
      return candidate.corners[i].y < incumbent.corners[i].y;
  }
  return false;
}
}  // namespace

void SingleTargetOptions::validate() const
{
  for (const double value :
       {confirm_time, lost_timeout, center_gate_scale, center_gate_px, max_scale_ratio,
        ambiguity_margin})
    if (!std::isfinite(value) || value <= 0)
      throw std::invalid_argument("Single-target thresholds must be finite and positive");
  if (
    min_observations < 2 || min_observations > 1000 || max_scale_ratio <= 1 ||
    ambiguity_margin >= 1 || confirm_time > lost_timeout)
    throw std::invalid_argument("Inconsistent single-target thresholds");
}

SingleTargetSelector::SingleTargetSelector(const SingleTargetOptions & options) : options_(options)
{
  options_.validate();
}

std::vector<Armor> SingleTargetSelector::select(
  const std::vector<Armor> & fresh_candidates, double stamp_seconds, cv::Size image_size,
  const std::string & frame_id)
{
  if (
    !std::isfinite(stamp_seconds) || stamp_seconds <= 0 ||
    (has_context_ && stamp_seconds <= last_stamp_) || image_size.width <= 0 ||
    image_size.height <= 0) {
    reset();
    return {};
  }
  if (has_context_ && (image_size != image_size_ || frame_id != frame_id_)) reset();
  has_context_ = true;
  last_stamp_ = stamp_seconds;
  image_size_ = image_size;
  frame_id_ = frame_id;
  if (has_target_ && stamp_seconds - last_seen_ > options_.lost_timeout) {
    has_target_ = false;
    locked_ = false;
    observations_ = 0;
  }

  const Armor * selected = nullptr;
  if (locked_) {
    double best = std::numeric_limits<double>::infinity(), second = best;
    for (const auto & candidate : fresh_candidates) {
      if (!validMeasurement(candidate)) continue;
      const double cost = associationCost(candidate, last_measured_, options_);
      if (cost < best) {
        second = best;
        best = cost;
        selected = &candidate;
      } else {
        second = std::min(second, cost);
      }
    }
    // Neither missing nor ambiguous frames refresh last_seen_. Keep the lock
    // until timeout and publish nothing rather than jumping to another object.
    if (!selected || second - best <= options_.ambiguity_margin) return {};
  } else {
    for (const auto & candidate : fresh_candidates)
      if (validMeasurement(candidate) && (!selected || preferred(candidate, *selected, image_size)))
        selected = &candidate;
    if (!selected) {
      has_target_ = false;
      observations_ = 0;
      return {};
    }
    if (has_target_) {
      double best = std::numeric_limits<double>::infinity(), second = best;
      for (const auto & candidate : fresh_candidates) {
        if (!validMeasurement(candidate)) continue;
        const double cost = associationCost(candidate, last_measured_, options_);
        if (cost < best) {
          second = best;
          best = cost;
        } else {
          second = std::min(second, cost);
        }
      }
      if (std::isfinite(best) && second - best <= options_.ambiguity_margin) {
        has_target_ = false;
        observations_ = 0;
        return {};
      }
    }
    if (!has_target_ || !std::isfinite(associationCost(*selected, last_measured_, options_))) {
      first_seen_ = stamp_seconds;
      observations_ = 0;
    }
  }
  has_target_ = true;
  last_measured_ = *selected;
  last_seen_ = stamp_seconds;
  observations_ = std::min(observations_ + 1, options_.min_observations);
  locked_ = locked_ || (observations_ >= options_.min_observations &&
                        stamp_seconds - first_seen_ >= options_.confirm_time);
  return locked_ ? std::vector<Armor>{*selected} : std::vector<Armor>{};
}

void SingleTargetSelector::reset()
{
  has_context_ = false;
  last_stamp_ = 0;
  image_size_ = {};
  frame_id_.clear();
  has_target_ = false;
  locked_ = false;
  last_measured_ = {};
  first_seen_ = 0;
  last_seen_ = 0;
  observations_ = 0;
}
}  // namespace fyt::auto_aim
