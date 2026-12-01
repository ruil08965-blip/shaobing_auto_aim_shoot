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

// OpenCV
#include <opencv2/core.hpp>
#include <opencv2/core/mat.hpp>
#include <opencv2/core/types.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/opencv.hpp>
// std
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <execution>
#include <fstream>
#include <future>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
// 3rd party
#include <fmt/format.h>
// project
#include "armor_detector/number_classifier.hpp"
#include "armor_detector/types.hpp"

namespace fyt::auto_aim
{
namespace
{
// Sample directly into the network's small input using resize's pixel-centre
// convention, without rotating a large ROI first.
cv::Mat deskewInput(
  const Armor & armor, cv::Point origin, const std::array<cv::Point2f, 4> & base, int turns)
{
  const auto top_left = base[(turns + 1) % 4];
  const auto horizontal = base[(turns + 2) % 4] - top_left;
  const auto vertical = base[turns] - top_left;
  const double width = cv::norm(horizontal), height = cv::norm(vertical);
  const auto unit_x = horizontal / width, unit_y = vertical / height;
  const auto step_x = (horizontal + unit_x) / 20;
  const auto step_y = (vertical + unit_y) / 28;
  const auto offset =
    top_left - cv::Point2f(origin) - (unit_x + unit_y) * 0.5f + (step_x + step_y) * 0.5f;
  const cv::Matx23d inverse(step_x.x, step_y.x, offset.x, step_x.y, step_y.y, offset.y);
  cv::Mat patch, normalized;
  cv::warpAffine(
    armor.component_mask, patch, inverse, {20, 28}, cv::INTER_LINEAR | cv::WARP_INVERSE_MAP,
    cv::BORDER_CONSTANT, 0);
  cv::copyMakeBorder(patch, normalized, 0, 0, 4, 4, cv::BORDER_CONSTANT, 0);
  return normalized;
}
}  // namespace

NumberClassifier::NumberClassifier(
  const std::string & model_path, const std::string & label_path, const double thre,
  const std::vector<std::string> & ignore_classes, size_t candidate_batch_size)
: threshold(thre), candidate_batch_size_(candidate_batch_size), ignore_classes_(ignore_classes)
{
  if (candidate_batch_size_ < 1 || candidate_batch_size_ > 3)
    throw std::invalid_argument("Classifier candidate batch size must be in [1,3]");
  net_ = cv::dnn::readNetFromONNX(model_path);
  std::ifstream label_file(label_path);
  std::string line;
  while (std::getline(label_file, line)) {
    class_names_.push_back(line);
  }
}

void NumberClassifier::classify(Armor & armor, cv::Point component_origin)
{
  classifyRange(&armor, &component_origin, 1);
}

void NumberClassifier::classifyBatch(
  std::vector<Armor> & armors, const std::vector<cv::Point> & component_origins)
{
  if (armors.size() != component_origins.size())
    throw std::invalid_argument("Each classifier candidate requires its original ROI origin");
  for (size_t begin = 0; begin < armors.size(); begin += candidate_batch_size_) {
    const auto count = std::min(candidate_batch_size_, armors.size() - begin);
    classifyRange(armors.data() + begin, component_origins.data() + begin, count);
  }
}

void NumberClassifier::classifyRange(Armor * armors, const cv::Point * origins, size_t count)
{
  std::array<std::array<cv::Point2f, 4>, 3> bases;
  std::array<size_t, 3> valid_indices{};
  size_t valid_count = 0;
  std::vector<cv::Mat> inputs;
  inputs.reserve(4 * count);
  for (size_t index = 0; index < count; ++index) {
    auto & armor = armors[index];
    armor.number = "negative";
    armor.confidence = 0;
    armor.quarter_turns_ccw = 0;
    armor.pose_points_valid = false;
    armor.number_img.release();
    armor.classfication_result = "negative:0.0%";
    if (armor.component_mask.empty() || armor.component_mask.type() != CV_8UC1) continue;
    bases[index] = armor.corners;
    if (deskew_enabled) {
      const auto & base = bases[index];
      const auto points = armor.landmarks();
      if (
        !std::all_of(
          base.begin(), base.end(),
          [](const cv::Point2f & p) { return std::isfinite(p.x) && std::isfinite(p.y); }) ||
        !cv::isContourConvex(points) || cv::contourArea(points, true) <= 1.0)
        continue;
      bool short_edge = false;
      for (int i = 0; i < 4; ++i)
        short_edge = short_edge || cv::norm(base[i] - base[(i + 1) % 4]) < 1;
      if (short_edge) continue;
    }
    valid_indices[valid_count++] = index;
    for (int turns = 0; turns < 4; ++turns) {
      if (deskew_enabled) {
        inputs.push_back(deskewInput(armor, origins[index], bases[index], turns));
        continue;
      }
      cv::Mat upright, normalized;
      if (turns == 0)
        upright = armor.component_mask;
      else
        cv::rotate(
          armor.component_mask, upright,
          turns == 1   ? cv::ROTATE_90_COUNTERCLOCKWISE
          : turns == 2 ? cv::ROTATE_180
                       : cv::ROTATE_90_CLOCKWISE);
      cv::resize(upright, normalized, {20, 28});
      cv::copyMakeBorder(normalized, normalized, 0, 0, 4, 4, cv::BORDER_CONSTANT, 0);
      inputs.push_back(std::move(normalized));
    }
  }
  if (inputs.empty()) return;
  const auto blob = cv::dnn::blobFromImages(inputs, 1.0 / 255.0);
  cv::Mat output;
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    net_.setInput(blob);
    output = net_.forward().clone();
  }
  if (output.total() != inputs.size() * class_names_.size()) return;
  output = output.reshape(1, static_cast<int>(inputs.size()));
  for (size_t valid = 0; valid < valid_count; ++valid) {
    const auto index = valid_indices[valid];
    auto & armor = armors[index];
    const auto & base = bases[index];
    for (int turns = 0; turns < 4; ++turns) {
      const size_t row = 4 * valid + turns;
      double score;
      cv::Point id;
      cv::minMaxLoc(output.row(static_cast<int>(row)), nullptr, &score, nullptr, &id);
      const auto & label = class_names_[id.x];
      if (
        !std::isfinite(score) || label == "negative" || label == "base" ||
        std::find(ignore_classes_.begin(), ignore_classes_.end(), label) != ignore_classes_.end())
        continue;
      if (score > armor.confidence) {
        armor.confidence = static_cast<float>(score);
        armor.number = label;
        armor.quarter_turns_ccw = turns;
        // These Mats own this call's memory; the async preview can retain them.
        armor.number_img = inputs[row];
        if (deskew_enabled) {
          // Preserve the winning crop's semantic identities in original pixels.
          for (int i = 0; i < 4; ++i) armor.corners[i] = base[(i + turns) % 4];
          const auto up = armor.corners[1] - armor.corners[0];
          const int quarter =
            static_cast<int>(std::lround((std::atan2(up.y, up.x) + CV_PI / 2) / (CV_PI / 2)));
          armor.quarter_turns_ccw = (quarter % 4 + 4) % 4;
        }
      }
    }
    armor.classfication_result = fmt::format("{}:{:.1f}%", armor.number, armor.confidence * 100.0);
  }
}

void NumberClassifier::eraseIgnoreClasses(std::vector<Armor> & armors) noexcept
{
  armors.erase(
    std::remove_if(
      armors.begin(), armors.end(),
      [this](const Armor & armor) {
        if (armor.confidence < threshold) {
          return true;
        }

        for (const auto & ignore_class : ignore_classes_) {
          if (armor.number == ignore_class) {
            return true;
          }
        }

        return armor.type != ArmorType::SMALL || armor.number == "base";
      }),
    armors.end());
}

}  // namespace fyt::auto_aim
