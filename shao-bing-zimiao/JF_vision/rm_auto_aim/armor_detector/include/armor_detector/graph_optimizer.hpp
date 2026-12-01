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

#ifndef ARMOR_DETECTOR_GRAPH_OPTIMIZER_HPP_
#define ARMOR_DETECTOR_GRAPH_OPTIMIZER_HPP_

#include <g2o/core/base_unary_edge.h>
#include <g2o/core/base_vertex.h>

#include <Eigen/Core>
#include <opencv2/core.hpp>

namespace fyt::auto_aim
{
// Both IPPE hypotheses optimize yaw and translation with identical freedom.
class VertexArmorPose : public g2o::BaseVertex<4, Eigen::Vector4d>
{
public:
  EIGEN_MAKE_ALIGNED_OPERATOR_NEW
  void setToOriginImpl() override;
  void oplusImpl(const double * update) override;
  bool read(std::istream &) override { return false; }
  bool write(std::ostream &) const override { return false; }
};

class EdgeProjection : public g2o::BaseUnaryEdge<2, Eigen::Vector2d, VertexArmorPose>
{
public:
  EIGEN_MAKE_ALIGNED_OPERATOR_NEW
  EdgeProjection(
    const Eigen::Vector3d & point, const Eigen::Matrix3d & R_camera_world, double pitch,
    const cv::Mat & camera_matrix, const cv::Mat & distortion);
  void computeError() override;
  bool read(std::istream &) override { return false; }
  bool write(std::ostream &) const override { return false; }

private:
  Eigen::Vector3d point_;
  Eigen::Matrix3d R_camera_world_;
  double pitch_;
  cv::Mat camera_matrix_, distortion_;
};
}  // namespace fyt::auto_aim
#endif
