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
  int min_area = 200, min_side = 8, max_candidates = 64;
  double max_area_fraction = 0.60, max_aspect_ratio = 5.0;
  std::vector<std::string> allowed_numbers{"3"};
  double min_fill_ratio = 0.15, max_fill_ratio = 0.90;
  // Approximate symmetric foreshortening range for the measured 62.5/102 glyph:
  // upper = (62.5/102)^2 / lower. This is a filter limit, not a view-angle guarantee.
  double min_number_aspect_ratio = 0.20, max_number_aspect_ratio = 1.88;
  CandidateEvaluation evaluateCandidate(const Armor & armor, int foreground_area = -1) const;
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
  cv::Mat getAllNumbersImage() const;
  std::vector<cv::Mat> numberImages() const;
  static void drawResults(cv::Mat & img, const std::vector<Armor> & observations);
  DigitParams digit_params;
  EnemyColor detect_color;
  std::unique_ptr<NumberClassifier> classifier;
  std::unique_ptr<DigitTemplateMatcher> template_matcher;
  std::string template_number = "3";
  int registration_max_candidates = 8;
  cv::Mat binary_img;
  rm_interfaces::msg::DebugArmors debug_armors;

private:
  std::vector<Armor> armors_;
};
}  // namespace fyt::auto_aim
#endif
