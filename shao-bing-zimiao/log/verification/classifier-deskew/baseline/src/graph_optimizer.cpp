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

#include "armor_detector/graph_optimizer.hpp"

#include <Eigen/Geometry>
#include <cmath>
#include <opencv2/calib3d.hpp>

namespace fyt::auto_aim
{
void VertexArmorPose::setToOriginImpl() { _estimate = Eigen::Vector4d(0, 0, 0, 1); }

void VertexArmorPose::oplusImpl(const double * update)
{
  _estimate += Eigen::Map<const Eigen::Vector4d>(update);
  _estimate(0) = std::atan2(std::sin(_estimate(0)), std::cos(_estimate(0)));
}

EdgeProjection::EdgeProjection(
  const Eigen::Vector3d & point, const Eigen::Matrix3d & R_camera_world, double pitch,
  const cv::Mat & camera_matrix, const cv::Mat & distortion)
: point_(point),
  R_camera_world_(R_camera_world),
  pitch_(pitch),
  camera_matrix_(camera_matrix),
  distortion_(distortion)
{
}

void EdgeProjection::computeError()
{
  const auto & state = static_cast<const VertexArmorPose *>(_vertices[0])->estimate();
  const Eigen::Matrix3d R =
    R_camera_world_ * Eigen::AngleAxisd(state(0), Eigen::Vector3d::UnitZ()).toRotationMatrix() *
    Eigen::AngleAxisd(pitch_, Eigen::Vector3d::UnitY()).toRotationMatrix();
  const Eigen::Vector3d p = R * point_ + state.tail<3>();
  if (!p.allFinite() || p.z() <= 1e-6) {
    _error.setConstant(1e6);
    return;
  }
  std::vector<cv::Point3d> points{{p.x(), p.y(), p.z()}};
  std::vector<cv::Point2d> projected;
  // Use the same OpenCV distortion model as PnP and final candidate scoring.
  cv::projectPoints(
    points, cv::Vec3d::all(0), cv::Vec3d::all(0), camera_matrix_, distortion_, projected);
  _error = _measurement - Eigen::Vector2d(projected[0].x, projected[0].y);
}
}  // namespace fyt::auto_aim
