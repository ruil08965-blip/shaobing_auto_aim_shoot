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
#include <cstddef>
#include <execution>
#include <fstream>
#include <future>
#include <map>
#include <string>
#include <vector>
// 3rd party
#include <fmt/format.h>
// project
#include "armor_detector/number_classifier.hpp"
#include "armor_detector/types.hpp"

namespace fyt::auto_aim
{
NumberClassifier::NumberClassifier(
  const std::string & model_path, const std::string & label_path, const double thre,
  const std::vector<std::string> & ignore_classes)
: threshold(thre), ignore_classes_(ignore_classes)
{
  net_ = cv::dnn::readNetFromONNX(model_path);
  std::ifstream label_file(label_path);
  std::string line;
  while (std::getline(label_file, line)) {
    class_names_.push_back(line);
  }
}

void NumberClassifier::classify(Armor & armor)
{
  armor.number = "negative";
  armor.confidence = 0;
  if (armor.component_mask.empty()) return;
  for (int turns = 0; turns < 4; ++turns) {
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
    cv::Mat floating;
    normalized.convertTo(floating, CV_32F, 1.0 / 255.0);
    cv::Mat output;
    {
      const std::lock_guard<std::mutex> lock(mutex_);
      net_.setInput(cv::dnn::blobFromImage(floating));
      output = net_.forward().clone();
    }
    if (output.total() != class_names_.size()) continue;
    double score;
    cv::Point id;
    cv::minMaxLoc(output.reshape(1, 1), nullptr, &score, nullptr, &id);
    const auto & label = class_names_[id.x];
    if (
      label == "negative" || label == "base" ||
      std::find(ignore_classes_.begin(), ignore_classes_.end(), label) != ignore_classes_.end())
      continue;
    if (score > armor.confidence) {
      armor.confidence = static_cast<float>(score);
      armor.number = label;
      armor.quarter_turns_ccw = turns;
      armor.number_img = normalized.clone();
    }
  }
  armor.classfication_result = fmt::format("{}:{:.1f}%", armor.number, armor.confidence * 100.0);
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
