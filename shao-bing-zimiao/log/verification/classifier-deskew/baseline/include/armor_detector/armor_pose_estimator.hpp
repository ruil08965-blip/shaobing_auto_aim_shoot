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

#ifndef ARMOR_DETECTOR_ARMOR_POSE_ESTIMATOR_HPP_
#define ARMOR_DETECTOR_ARMOR_POSE_ESTIMATOR_HPP_

#include <Eigen/Core>
#include <memory>
#include <sensor_msgs/msg/camera_info.hpp>
#include <string>
#include <vector>

#include "armor_detector/ba_solver.hpp"
#include "rm_interfaces/msg/armor.hpp"
#include "rm_utils/math/pnp_solver.hpp"

namespace fyt::auto_aim
{
struct PoseEstimatorOptions
{
  double armor_pitch_deg = 15.0;
  double outpost_pitch_deg = -15.0;
  double max_roll_deg = 15.0;
  double max_reprojection_error_px = 3.0;
  double pixel_noise_std = 0.6;
  double max_yaw_std_deg = 10.0;
  double min_error_gap_px = 0.15;
  double min_relative_error_gap = 0.25;
  double front_threshold_deg = 5.0;
  double min_edge_length_px = 8.0;
  double history_timeout = 0.2;
  double association_distance = 0.35;
  double history_max_error_increase_px = 0.15;
  double history_max_yaw_delta_deg = 35.0;
  double yaw_display_sign = 1.0;
  int refinement_iterations = 20;
  std::vector<std::string> model_number_ids = {"3"};
};

enum class ArmorDirection { UNKNOWN, FRONT, LEFT, RIGHT };
const char * armorDirectionName(ArmorDirection direction);

struct ArmorOrientation
{
  size_t source_index = 0;
  ArmorDirection direction = ArmorDirection::UNKNOWN;
  double relative_yaw_deg = 0.0;
  double confidence = 0.0;  // Diagnostic quality score, not a calibrated probability.
  double reprojection_error_px = 0.0;
  double yaw_std_deg = 180.0;
  bool used_history = false;
  bool refined = false;
};

class ArmorPoseEstimator
{
public:
  explicit ArmorPoseEstimator(
    sensor_msgs::msg::CameraInfo::SharedPtr camera_info, const TargetGeometry & geometry = {});
  std::vector<rm_interfaces::msg::Armor> extractArmorPoses(
    const std::vector<Armor> & armors, const Eigen::Matrix3d & R_world_camera,
    const Eigen::Vector3d & t_world_camera = Eigen::Vector3d::Zero(), double stamp_seconds = 0.0);
  void enableBA(bool enable) { use_ba_ = enable; }
  void setOptions(const PoseEstimatorOptions & options);
  const std::vector<ArmorOrientation> & orientations() const { return orientations_; }

private:
  struct Candidate
  {
    Eigen::Matrix3d rotation;
    Eigen::Vector3d translation;
    double rms = 0.0;
    double yaw_std_deg = 180.0;
    double world_yaw = 0.0;
    double relative_yaw = 0.0;
    bool refined = false;
  };
  struct History
  {
    std::string number;
    ArmorType type;
    Eigen::Vector3d position;
    double world_yaw = 0.0;
    double stamp = 0.0;
    double reliable_stamp = 0.0;
    bool reliable = false;
  };
  std::vector<cv::Point2d> project(
    const Eigen::Matrix3d & rotation, const Eigen::Vector3d & translation) const;
  double reprojectionRms(const Armor & armor, const Candidate & candidate) const;
  double yawUncertainty(
    const Armor & armor, const Candidate & candidate, const Eigen::Matrix3d & R_world_camera) const;
  bool validCandidate(const Candidate & candidate) const;

  TargetGeometry geometry_;
  bool use_ba_ = true;
  double last_stamp_ = 0.0;
  PoseEstimatorOptions options_;
  cv::Mat camera_matrix_, distortion_;
  std::unique_ptr<BaSolver> ba_solver_;
  std::unique_ptr<PnPSolver> pnp_solver_;
  std::vector<ArmorOrientation> orientations_;
  std::vector<History> history_;
};
}  // namespace fyt::auto_aim
#endif
