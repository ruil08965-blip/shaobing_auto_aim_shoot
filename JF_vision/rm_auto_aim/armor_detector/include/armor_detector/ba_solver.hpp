// Created by Labor 2023.8.25
// Maintained by Labor, Chengfu Zou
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

#ifndef ARMOR_DETECTOR_BA_SOLVER_HPP_
#define ARMOR_DETECTOR_BA_SOLVER_HPP_

#include <g2o/core/sparse_optimizer.h>

#include <Eigen/Core>
#include <array>
#include <opencv2/core.hpp>
#include <vector>

#include "armor_detector/types.hpp"

namespace fyt::auto_aim
{
struct RefinedArmorPose
{
  Eigen::Matrix3d rotation = Eigen::Matrix3d::Identity();
  Eigen::Vector3d translation = Eigen::Vector3d::Zero();
  bool valid = false;
};

class BaSolver
{
public:
  BaSolver(const std::array<double, 9> & camera_matrix, const std::vector<double> & dist_coeffs);
  RefinedArmorPose solveBa(
    const Armor & armor, const Eigen::Vector3d & t_camera_armor,
    const Eigen::Matrix3d & R_camera_armor, const Eigen::Matrix3d & R_world_camera,
    double pitch_deg, int iterations, const TargetGeometry & geometry);

private:
  cv::Mat camera_matrix_, distortion_;
  g2o::SparseOptimizer optimizer_;
};
}  // namespace fyt::auto_aim
#endif
