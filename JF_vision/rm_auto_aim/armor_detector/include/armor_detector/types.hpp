// Created by Chengfu Zou on 2023.10.26
// Maintained by Chengfu Zou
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

#ifndef ARMOR_DETECTOR_TYPES_HPP_
#define ARMOR_DETECTOR_TYPES_HPP_
#include <algorithm>
#include <array>
#include <limits>
#include <opencv2/core.hpp>
#include <string>
#include <vector>

#include "armor_detector/target_geometry.hpp"
#include "rm_utils/common.hpp"
namespace fyt::auto_aim
{
enum class ArmorType { SMALL = 0, INVALID = 2 };
inline std::string armorTypeToString(ArmorType type)
{
  return type == ArmorType::SMALL ? "small" : "invalid";
}
struct Armor
{
  static constexpr int N_LANDMARKS = 4;
  // Upright glyph order BL, TL, TR, BR; pixels remain in the ORIGINAL frame.
  std::array<cv::Point2f, 4> corners{};
  cv::Point2f center{};
  cv::Mat component_mask, number_img;
  std::string number, classfication_result;
  float confidence = 0;
  ArmorType type = ArmorType::SMALL;
  int quarter_turns_ccw = 0;
  // Fresh accepted measurements from the selected corner method may enter PnP.
  // Unclassified coarse envelopes and temporal predictions keep this false.
  bool pose_points_valid = false;
  double registration_iou = 0;
  double registration_contour_error_px = 0;
  std::vector<cv::Point2f> landmarks() const { return {corners.begin(), corners.end()}; }
  void setEnvelope(const cv::RotatedRect & rect, int turns)
  {
    pose_points_valid = false;
    quarter_turns_ccw = turns;
    center = rect.center;
    cv::Point2f raw[4];
    rect.points(raw);
    std::array<cv::Point2f, 4> upright;
    for (int i = 0; i < 4; ++i) {
      const auto p = raw[i] - center;
      switch (turns % 4) {
        case 1:
          upright[i] = {p.y, -p.x};
          break;
        case 2:
          upright[i] = {-p.x, -p.y};
          break;
        case 3:
          upright[i] = {-p.y, p.x};
          break;
        default:
          upright[i] = p;
      }
    }
    float xmin = upright[0].x, xmax = xmin, ymin = upright[0].y, ymax = ymin;
    for (const auto & p : upright) {
      xmin = std::min(xmin, p.x);
      xmax = std::max(xmax, p.x);
      ymin = std::min(ymin, p.y);
      ymax = std::max(ymax, p.y);
    }
    const std::array<cv::Point2f, 4> target{
      {{xmin, ymax}, {xmin, ymin}, {xmax, ymin}, {xmax, ymax}}};
    std::array<int, 4> order{0, 1, 2, 3}, best = order;
    double minimum = std::numeric_limits<double>::infinity();
    do {
      double cost = 0;
      for (int i = 0; i < 4; ++i) cost += cv::norm(upright[order[i]] - target[i]);
      if (cost < minimum) {
        minimum = cost;
        best = order;
      }
    } while (std::next_permutation(order.begin(), order.end()));
    for (int i = 0; i < 4; ++i) corners[i] = raw[best[i]];
  }
};
}  // namespace fyt::auto_aim
#endif
