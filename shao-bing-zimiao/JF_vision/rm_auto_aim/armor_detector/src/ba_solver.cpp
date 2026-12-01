// Created by Labor 2023.8.25
// Maintained by Chengfu Zou, Labor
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

#include "armor_detector/ba_solver.hpp"

#include <g2o/core/optimization_algorithm_factory.h>
#include <g2o/core/optimization_algorithm_levenberg.h>
#include <g2o/core/robust_kernel_impl.h>

#include <Eigen/Geometry>
#include <cmath>
#include <stdexcept>

#include "armor_detector/graph_optimizer.hpp"

namespace fyt::auto_aim
{
G2O_USE_OPTIMIZATION_LIBRARY(dense)

BaSolver::BaSolver(
  const std::array<double, 9> & camera_matrix, const std::vector<double> & dist_coeffs)
: camera_matrix_(cv::Mat(3, 3, CV_64F, const_cast<double *>(camera_matrix.data())).clone()),
  distortion_(cv::Mat(dist_coeffs).clone())
{
  g2o::OptimizationAlgorithmProperty property;
  auto * algorithm = g2o::OptimizationAlgorithmFactory::instance()->construct("lm_dense", property);
  if (algorithm == nullptr) throw std::runtime_error("Cannot create g2o lm_dense optimizer");
  optimizer_.setAlgorithm(algorithm);
  optimizer_.setVerbose(false);
}

RefinedArmorPose BaSolver::solveBa(
  const Armor & armor, const Eigen::Vector3d & t_camera_armor,
  const Eigen::Matrix3d & R_camera_armor, const Eigen::Matrix3d & R_world_camera, double pitch_deg,
  int iterations, const TargetGeometry & geometry)
{
  RefinedArmorPose result;
  optimizer_.clear();
  const Eigen::Matrix3d R_world_armor = R_world_camera * R_camera_armor;
  const double yaw = std::atan2(R_world_armor(1, 0), R_world_armor(0, 0));
  const double pitch = pitch_deg * CV_PI / 180.0;
  auto * pose = new VertexArmorPose();
  pose->setId(0);
  pose->setEstimate(
    Eigen::Vector4d(yaw, t_camera_armor.x(), t_camera_armor.y(), t_camera_armor.z()));
  optimizer_.addVertex(pose);

  const auto points = geometry.objectPoints<Eigen::Vector3d>();
  const auto landmarks = armor.landmarks();
  for (size_t i = 0; i < points.size(); ++i) {
    auto * edge =
      new EdgeProjection(points[i], R_world_camera.transpose(), pitch, camera_matrix_, distortion_);
    edge->setId(static_cast<int>(i));
    edge->setVertex(0, pose);
    edge->setMeasurement(Eigen::Vector2d(landmarks[i].x, landmarks[i].y));
    edge->setInformation(Eigen::Matrix2d::Identity());
    auto * kernel = new g2o::RobustKernelHuber();
    kernel->setDelta(1.5);
    edge->setRobustKernel(kernel);
    optimizer_.addEdge(edge);
  }
  optimizer_.initializeOptimization();
  if (optimizer_.optimize(iterations) <= 0) return result;
  const Eigen::Vector4d state = pose->estimate();
  if (!state.allFinite() || state(3) <= 1e-6) return result;
  result.rotation = R_world_camera.transpose() *
                    Eigen::AngleAxisd(state(0), Eigen::Vector3d::UnitZ()).toRotationMatrix() *
                    Eigen::AngleAxisd(pitch, Eigen::Vector3d::UnitY()).toRotationMatrix();
  result.translation = state.tail<3>();
  result.valid = result.rotation.allFinite();
  return result;
}
}  // namespace fyt::auto_aim
