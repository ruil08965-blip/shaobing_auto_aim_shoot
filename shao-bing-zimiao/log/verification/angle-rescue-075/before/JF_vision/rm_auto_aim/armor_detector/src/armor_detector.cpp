// Copyright Chen Jun 2023. Licensed under the MIT License.
//
// Additional modifications and features by Chengfu Zou, Labor. Licensed under Apache License 2.0.
//
// Copyright (C) FYT Vision Group. All rights reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "armor_detector/armor_detector.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <opencv2/imgproc.hpp>
#include <stdexcept>
namespace fyt::auto_aim
{
void DigitParams::validate() const
{
  if (
    (foreground_mode != "white" && foreground_mode != "color") || value_min < 0 ||
    value_min > 255 || saturation_max < 0 || saturation_max > 255 || color_difference_min < 0 ||
    color_difference_min > 255 || min_area < 1 || min_side < 2 || max_candidates < 1 ||
    max_candidates > 256 || !std::isfinite(max_area_fraction) || max_area_fraction <= 0 ||
    max_area_fraction > 1 || !std::isfinite(max_aspect_ratio) || max_aspect_ratio < 1)
    throw std::invalid_argument("Invalid digit foreground/geometry parameters");
  if (
    allowed_numbers.empty() || allowed_numbers.size() > 32 ||
    std::any_of(
      allowed_numbers.begin(), allowed_numbers.end(),
      [](const std::string & id) { return id.empty() || id == "negative" || id == "base"; }) ||
    !std::isfinite(min_fill_ratio) || !std::isfinite(max_fill_ratio) || min_fill_ratio <= 0 ||
    max_fill_ratio > 1 || min_fill_ratio >= max_fill_ratio ||
    !std::isfinite(min_number_aspect_ratio) || !std::isfinite(max_number_aspect_ratio) ||
    min_number_aspect_ratio <= 0 || min_number_aspect_ratio >= max_number_aspect_ratio)
    throw std::invalid_argument("Invalid digit whitelist or contour thresholds");
}
CandidateEvaluation DigitParams::evaluateCandidate(const Armor & armor, int foreground_area) const
{
  using Reason = rm_interfaces::msg::DebugArmor;
  CandidateEvaluation result;
  if (
    std::find(allowed_numbers.begin(), allowed_numbers.end(), armor.number) ==
    allowed_numbers.end()) {
    result.rejection_reason = Reason::UNLISTED_NUMBER;
    return result;
  }
  if (
    armor.component_mask.empty() || armor.component_mask.type() != CV_8UC1 ||
    !std::all_of(armor.corners.begin(), armor.corners.end(), [](const cv::Point2f & p) {
      return std::isfinite(p.x) && std::isfinite(p.y);
    })) {
    result.rejection_reason = Reason::INVALID_GEOMETRY;
    return result;
  }
  const double width = (cv::norm(armor.corners[1] - armor.corners[2]) +
                        cv::norm(armor.corners[0] - armor.corners[3])) /
                       2;
  const double height = (cv::norm(armor.corners[0] - armor.corners[1]) +
                         cv::norm(armor.corners[2] - armor.corners[3])) /
                        2;
  if (!std::isfinite(width) || !std::isfinite(height) || width < 1 || height < 1) {
    result.rejection_reason = Reason::INVALID_GEOMETRY;
    return result;
  }
  result.aspect_ratio = width / height;
  // connectedComponentsWithStats already counted this label's foreground pixels.
  // Reuse that count rather than rescanning the same mask at each filter stage.
  result.fill_ratio =
    (foreground_area >= 0 ? foreground_area : cv::countNonZero(armor.component_mask)) /
    (width * height);
  if (result.aspect_ratio < min_number_aspect_ratio)
    result.rejection_reason = Reason::ASPECT_TOO_SMALL;
  else if (result.aspect_ratio > max_number_aspect_ratio)
    result.rejection_reason = Reason::ASPECT_TOO_LARGE;
  else if (result.fill_ratio < min_fill_ratio)
    result.rejection_reason = Reason::FILL_TOO_SMALL;
  else if (result.fill_ratio > max_fill_ratio)
    result.rejection_reason = Reason::FILL_TOO_LARGE;
  return result;
}
bool DigitParams::acceptsCandidate(const Armor & armor) const
{
  return evaluateCandidate(armor).accepted();
}
Detector::Detector(const DigitParams & params, EnemyColor color)
: digit_params(params), detect_color(color)
{
  digit_params.validate();
}
cv::Mat Detector::preprocessImage(const cv::Mat & input) const
{
  if (input.empty() || input.type() != CV_8UC3) return {};
  cv::Mat hsv, mask;
  cv::cvtColor(input, hsv, cv::COLOR_RGB2HSV);
  if (digit_params.foreground_mode == "white") {
    cv::inRange(
      hsv, cv::Scalar(0, 0, digit_params.value_min),
      cv::Scalar(179, digit_params.saturation_max, 255), mask);
  } else {
    std::vector<cv::Mat> channels, hsv_channels;
    cv::split(input, channels);
    cv::split(hsv, hsv_channels);
    cv::Mat difference;
    if (detect_color == EnemyColor::RED)
      cv::subtract(channels[0], channels[2], difference);
    else
      cv::subtract(channels[2], channels[0], difference);
    cv::compare(difference, digit_params.color_difference_min, mask, cv::CMP_GT);
    cv::Mat brightness;
    cv::compare(hsv_channels[2], digit_params.value_min, brightness, cv::CMP_GE);
    cv::bitwise_and(mask, brightness, mask);
  }
  cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, cv::Mat::ones(3, 3, CV_8U));
  return mask;
}
std::vector<Armor> Detector::detect(
  const cv::Mat & input, const cv::Rect & search_region, const std::vector<Armor> & predictions)
{
  armors_.clear();
  rm_interfaces::msg::DebugArmors fresh_debug;
  fresh_debug.data = std::move(debug_armors.data);
  fresh_debug.data.clear();
  debug_armors = std::move(fresh_debug);
  binary_img.release();
  if (input.empty() || input.type() != CV_8UC3) return armors_;
  const cv::Rect full_frame(0, 0, input.cols, input.rows);
  const auto region = search_region.empty() ? full_frame : (search_region & full_frame);
  if (region.empty()) return armors_;
  const auto mask = preprocessImage(input(region));
  if (mask.empty()) return armors_;
  binary_img = cv::Mat::zeros(input.size(), CV_8UC1);
  mask.copyTo(binary_img(region));
  cv::Mat labels, stats, centers;
  const int count = cv::connectedComponentsWithStats(mask, labels, stats, centers);
  debug_armors.foreground_components = count - 1;
  std::vector<int> candidates;
  for (int i = 1; i < count; ++i) {
    const int x = stats.at<int>(i, 0), y = stats.at<int>(i, 1);
    const int w = stats.at<int>(i, 2), h = stats.at<int>(i, 3), area = stats.at<int>(i, 4);
    if (area < digit_params.min_area) {
      ++debug_armors.rejected_small_area;
      continue;
    }
    if (area > input.total() * digit_params.max_area_fraction) {
      ++debug_armors.rejected_large_area;
      continue;
    }
    if (std::min(w, h) < digit_params.min_side) {
      ++debug_armors.rejected_short_side;
      continue;
    }
    if (x == 0 || y == 0 || x + w >= region.width || y + h >= region.height) {
      ++debug_armors.rejected_boundary;
      continue;
    }
    if (
      std::max(static_cast<double>(w) / h, static_cast<double>(h) / w) >
      digit_params.max_aspect_ratio) {
      ++debug_armors.rejected_axis_aspect;
      continue;
    }
    candidates.push_back(i);
  }
  std::sort(candidates.begin(), candidates.end(), [&](int a, int b) {
    return stats.at<int>(a, 4) > stats.at<int>(b, 4);
  });
  if (candidates.size() > static_cast<size_t>(digit_params.max_candidates)) {
    debug_armors.rejected_candidate_limit = candidates.size() - digit_params.max_candidates;
    candidates.resize(digit_params.max_candidates);
  }
  // Everything in these vectors belongs to this input image. The classifier
  // flushes bounded chunks synchronously, including the final one/two entries.
  std::vector<Armor> prepared;
  std::vector<cv::Point> origins;
  std::vector<cv::RotatedRect> envelopes;
  std::vector<int> areas;
  prepared.reserve(candidates.size());
  origins.reserve(candidates.size());
  envelopes.reserve(candidates.size());
  areas.reserve(candidates.size());
  for (int i : candidates) {
    const cv::Rect roi(
      stats.at<int>(i, 0), stats.at<int>(i, 1), stats.at<int>(i, 2), stats.at<int>(i, 3));
    Armor armor;
    cv::compare(labels(roi), i, armor.component_mask, cv::CMP_EQ);
    const auto origin = roi.tl() + region.tl();
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(
      armor.component_mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE, origin);
    std::vector<cv::Point> pixels;
    for (const auto & contour : contours)
      pixels.insert(pixels.end(), contour.begin(), contour.end());
    if (pixels.size() < 4) {
      ++debug_armors.rejected_invalid_contour;
      continue;
    }
    const auto envelope = cv::minAreaRect(pixels);
    armor.setEnvelope(envelope, 0);
    prepared.push_back(std::move(armor));
    origins.push_back(origin);
    envelopes.push_back(envelope);
    areas.push_back(stats.at<int>(i, 4));
  }
  if (classifier) classifier->classifyBatch(prepared, origins);
  int registrations = 0;
  for (size_t index = 0; index < prepared.size(); ++index) {
    auto & armor = prepared[index];
    const auto & envelope = envelopes[index];
    const auto origin = origins[index];
    if (classifier) {
      // Deskew classification already maps semantic corners to original pixels.
      if (!classifier->deskew_enabled) armor.setEnvelope(envelope, armor.quarter_turns_ccw);
    }
    using Reason = rm_interfaces::msg::DebugArmor;
    auto evaluation = digit_params.evaluateCandidate(armor, areas[index]);
    uint8_t rejection = evaluation.rejection_reason;
    const bool classified = classifier && armor.number != "negative" && armor.number != "base" &&
                            std::isfinite(armor.confidence) &&
                            armor.confidence >= classifier->threshold;
    if (classified) ++debug_armors.classified_candidates;
    if (!classifier)
      rejection = Reason::NO_CLASSIFIER;
    else if (armor.number == "negative" || armor.number == "base")
      rejection = Reason::CLASSIFIER_REJECTED;
    else if (!classified)
      rejection = Reason::LOW_CONFIDENCE;
    if (!template_matcher) armor.pose_points_valid = rejection == Reason::ACCEPTED;
    if (
      template_matcher && rejection == Reason::ACCEPTED && armor.number == template_number &&
      registrations < registration_max_candidates) {
      ++registrations;
      std::optional<GlyphMatch> match;
      // A nearby track supplies semantic point identity, never a stale observation.
      const Armor * nearest = nullptr;
      double nearest_distance = std::numeric_limits<double>::infinity();
      const double diagonal =
        std::max(1.0, std::hypot(static_cast<double>(envelope.size.width), envelope.size.height));
      for (const auto & prediction : predictions) {
        const auto distance = cv::norm(prediction.center - armor.center) / diagonal;
        if (
          prediction.number == template_number && distance < 0.75 && distance < nearest_distance) {
          nearest = &prediction;
          nearest_distance = distance;
        }
      }
      if (nearest) match = template_matcher->match(armor.component_mask, origin, nearest->corners);
      // Each seed keeps the reference's BL/TL/TR/BR labels. Matching decides
      // which whole-glyph orientation is supported; output points are never sorted.
      for (int shift = 0; !match && shift < 4; ++shift) {
        SemanticQuad seed;
        for (int point = 0; point < 4; ++point) seed[point] = armor.corners[(point + shift) % 4];
        match = template_matcher->match(armor.component_mask, origin, seed);
      }
      if (match) {
        armor.corners = match->corners_original;
        armor.center = match->center_original;
        armor.pose_points_valid = true;
        armor.registration_iou = match->iou;
        armor.registration_contour_error_px = match->contour_p90_px;
        const auto upward = armor.corners[1] - armor.corners[0];
        const int turns =
          static_cast<int>(std::lround((std::atan2(upward.y, upward.x) + CV_PI / 2) / (CV_PI / 2)));
        armor.quarter_turns_ccw = (turns % 4 + 4) % 4;
        // Registration changed the quad; only this optional route needs a new
        // geometric evaluation, still reusing the label's cached pixel count.
        evaluation = digit_params.evaluateCandidate(armor, areas[index]);
        rejection = evaluation.rejection_reason;
      }
    }
    if (template_matcher && rejection == Reason::ACCEPTED && !armor.pose_points_valid)
      rejection = Reason::REGISTRATION_FAILED;
    rm_interfaces::msg::DebugArmor debug;
    debug.center_x = static_cast<int>(armor.center.x);
    debug.type = armorTypeToString(armor.type);
    debug.number = armor.number;
    debug.confidence = armor.confidence;
    debug.area = areas[index];
    debug.quarter_turns_ccw = armor.quarter_turns_ccw;
    debug.rejection_reason = rejection;
    debug.aspect_ratio = evaluation.aspect_ratio;
    debug.fill_ratio = evaluation.fill_ratio;
    debug.accepted = rejection == Reason::ACCEPTED;
    if (debug.accepted) {
      ++debug_armors.filtered_candidates;
      armors_.push_back(std::move(armor));
    }
    debug_armors.data.push_back(std::move(debug));
  }
  return armors_;
}
cv::Mat Detector::getAllNumbersImage() const
{
  const auto images = numberImages();
  if (images.empty()) return cv::Mat::zeros(28, 28, CV_8UC1);
  cv::Mat result;
  cv::vconcat(images, result);
  return result;
}
std::vector<cv::Mat> Detector::numberImages() const
{
  std::vector<cv::Mat> images;
  images.reserve(armors_.size());
  for (const auto & armor : armors_)
    if (!armor.number_img.empty()) images.push_back(armor.number_img);
  return images;
}
void Detector::drawResults(cv::Mat & image, const std::vector<Armor> & observations)
{
  for (const auto & armor : observations) {
    for (int i = 0; i < 4; ++i) {
      cv::line(image, armor.corners[i], armor.corners[(i + 1) % 4], {0, 255, 0}, 2);
      cv::circle(image, armor.corners[i], 4, {255, 160, 0}, -1);
      cv::putText(
        image, "P" + std::to_string(i), armor.corners[i] + cv::Point2f(5, -5),
        cv::FONT_HERSHEY_SIMPLEX, 0.5, {255, 200, 0}, 1);
    }
    cv::drawMarker(image, armor.center, {255, 255, 0}, cv::MARKER_CROSS, 16, 2);
    cv::putText(
      image, "digit " + armor.classfication_result, armor.center + cv::Point2f(-65, -25),
      cv::FONT_HERSHEY_SIMPLEX, 0.65, {0, 255, 0}, 2);
  }
}
}  // namespace fyt::auto_aim
