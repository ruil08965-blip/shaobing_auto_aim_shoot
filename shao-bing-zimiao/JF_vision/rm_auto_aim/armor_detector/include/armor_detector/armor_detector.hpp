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

#ifndef ARMOR_DETECTOR_DETECTOR_HPP_
#define ARMOR_DETECTOR_DETECTOR_HPP_
#include <cstdint>
#include <memory>
#include <opencv2/core.hpp>
#include <utility>

#include "armor_detector/digit_template_matcher.hpp"
#include "armor_detector/number_classifier.hpp"
#include "armor_detector/types.hpp"
#include "rm_interfaces/msg/debug_armors.hpp"
namespace fyt::auto_aim
{
struct CandidateEvaluation
{
  uint8_t rejection_reason = rm_interfaces::msg::DebugArmor::ACCEPTED;
  double aspect_ratio = 0, fill_ratio = 0;
  bool accepted() const { return rejection_reason == rm_interfaces::msg::DebugArmor::ACCEPTED; }
};
struct DigitParams
{
  std::string foreground_mode = "white";
  int value_min = 75, saturation_max = 90, color_difference_min = 25;
  int color_close_kernel = 3;
  double color_seed_ratio = 0;  // 0 disables bounded LED-core support for legacy callers.
  bool local_seed_enabled = true;
  int local_seed_radius_px = 80;
  // Use IMU-projected world-up/right 4-direction bounds instead of minAreaRect
  // rotating calipers (enabled by default in ROS node / production YAML).
  bool gravity_aligned_box = false;
  int min_area = 200, min_side = 8, max_candidates = 64;
  double max_area_fraction = 0.60, max_aspect_ratio = 5.0;
  std::vector<std::string> allowed_numbers{"1", "3", "7"};
  double min_fill_ratio = 0.15, max_fill_ratio = 0.90;
  // Retain the existing tilt tolerance for the new LED glyph. These are filter
  // limits, not physical dimensions or a guaranteed view-angle range.
  double min_number_aspect_ratio = 0.20, max_number_aspect_ratio = 1.88;
  // 7 is 92mm wide versus 3's 72mm; preserve a similar pitch tolerance.
  double max_number_7_aspect_ratio = 2.40;
  // 1 is 52.1mm wide versus 3's 72mm: retain a similar relative yaw tolerance.
  double min_number_1_aspect_ratio = 0.145;
  // Post-classification physical verification for self-luminous 160x160mm
  // black-board LED digits. Runs only on 1..3 classified candidates (sparse
  // pointer sampling, zero heap allocation). Disabled by default for legacy
  // white-mode callers and unit tests; enabled in production color YAML.
  bool led_physical_check_enabled = false;
  int led_core_diff_p75_min = 55;
  int led_border_v_median_max = 115;
  int led_min_contrast = 55;
  CandidateEvaluation evaluateCandidate(const Armor & armor, int foreground_area = -1) const;
  std::pair<double, double> allowedAspectBounds() const;
  bool acceptsCandidate(const Armor & armor) const;
  void validate() const;
};
class Detector
{
public:
  explicit Detector(const DigitParams & params = {}, EnemyColor color = EnemyColor::BLUE);
  std::vector<Armor> detect(
    const cv::Mat & input, const cv::Rect & search_region = {},
    const std::vector<Armor> & predictions = {});
  cv::Mat preprocessImage(const cv::Mat & input) const;
  // Set image-plane unit vector pointing toward world +Z (default (0, -1) = image up).
  void setImageUp(cv::Point2f up) noexcept;
  cv::Point2f imageUp() const noexcept { return image_up_; }
  cv::Mat getAllNumbersImage() const;
  std::vector<cv::Mat> numberImages() const;
  static void drawResults(cv::Mat & img, const std::vector<Armor> & observations);
  DigitParams digit_params;
  EnemyColor detect_color;
  std::unique_ptr<NumberClassifier> classifier;
  std::unique_ptr<DigitTemplateMatcher> template_matcher;
  std::string template_number = "3";
  int registration_max_candidates = 8;
  bool angle_rescue_enabled = false;
  bool classifier_upright_only = false;
  cv::Mat binary_img;
  rm_interfaces::msg::DebugArmors debug_armors;

private:
  cv::Mat preprocessImageWithBounds(const cv::Mat & input, cv::Rect & active_roi) const;
  cv::Size2f assignBoxCorners(Armor & armor, const std::vector<cv::Point> & pixels) const;
  bool passesLedPhysicalCheck(
    const cv::Mat & input, const Armor & armor, cv::Point component_origin) const;
  void rescueAngleCandidates(
    const cv::Mat & input, const cv::Mat & labels, const cv::Mat & stats, cv::Point image_offset,
    cv::Point region_offset, cv::Size region_size, size_t frame_pixels,
    const std::vector<Armor> & prepared, const std::vector<cv::Point> & origins,
    const std::vector<int> & areas);
  cv::Point2f image_up_{0.0f, -1.0f};
  std::vector<Armor> armors_;
};
}  // namespace fyt::auto_aim
#endif
