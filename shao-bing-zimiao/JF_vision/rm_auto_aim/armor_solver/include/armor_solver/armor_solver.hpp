// Created by Chengfu Zou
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

#ifndef ARMOR_SOLVER_SOLVER_HPP_
#define ARMOR_SOLVER_SOLVER_HPP_

// std
#include <memory>
// ros2
#include <angles/angles.h>
#include <tf2_ros/buffer.h>

#include <rclcpp/node_interfaces/node_parameters_interface.hpp>
#include <rclcpp/time.hpp>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
// 3rd party
#include <Eigen/Dense>
// project
#include "armor_solver/low_pass_filter.hpp"
#include "rm_interfaces/msg/gimbal_cmd.hpp"
#include "rm_interfaces/msg/target.hpp"
#include "rm_utils/math/manual_compensator.hpp"
#include "rm_utils/math/trajectory_compensator.hpp"
namespace fyt::auto_aim
{
// Solver class used to solve the gimbal command from tracked target
class Solver
{
public:
  explicit Solver(std::weak_ptr<rclcpp::Node> node);
  // explicit Solver(std::string trajectory_compensator_type, float max_tracking_v_yaw);
  ~Solver() = default;

  // Solve the gimbal command from tracked target
  // Throw: tf2::TransformException if the transform from "odom" to "aim_link" is not available
  rm_interfaces::msg::GimbalCmd solve(
    const rm_interfaces::msg::Target & target_msg, const rclcpp::Time & current_time,
    std::shared_ptr<tf2_ros::Buffer> tf2_buffer_);

  enum State { TRACKING_ARMOR = 0, TRACKING_CENTER = 1 } state;

  std::vector<std::pair<double, double>> getTrajectory() const noexcept;
  void set_interrupted();
  void resetFireAdvice() noexcept { last_fire_advice_ = false; }

  // Select the best armor to shoot (public for direct unit verification).
  // Return: selected idx in {0, 1, ..., armors_num - 1}
  int selectBestArmor(
    const std::vector<Eigen::Vector3d> & armor_positions, const Eigen::Vector3d & target_center,
    const double target_yaw, const double target_v_yaw, const size_t armors_num) const noexcept;

private:
  // Get the armor positions from the target robot
  std::vector<Eigen::Vector3d> getArmorPositions(
    const Eigen::Vector3d & target_center, const double yaw, const double r1, const double r2,
    const double d_zc, const double d_za, const size_t armors_num) const noexcept;

  void calcYawAndPitch(
    const Eigen::Vector3d & p, const std::array<double, 3> rpy, double & yaw,
    double & pitch) const noexcept;

  bool isOnTarget(
    const double cur_yaw, const double cur_pitch, const double target_yaw,
    const double target_pitch, const double distance,
    const bool was_on_target = false) const noexcept;

  std::unique_ptr<TrajectoryCompensator> trajectory_compensator_;
  std::unique_ptr<ManualCompensator> manual_compensator_;
  std::unique_ptr<LowPassFilter> low_pass_filter;

  std::array<double, 3> rpy_{0.0, 0.0, 0.0};

  double prediction_delay_{0.0};
  double controller_delay_{0.0};

  double shooting_range_w_{0.135};
  double shooting_range_h_{0.135};
  double max_fire_armor_angle_deg_{60.0};
  double fire_hysteresis_scale_{1.25};

  double max_tracking_v_yaw_{6.0};
  int overflow_count_{0};
  int transfer_thresh_{5};

  double side_angle_{15.0};
  double min_switching_v_yaw_{1.0};

  double max_stamp_age_{0.35};
  double max_flying_time_{1.5};
  double min_aim_distance_{0.25};
  double min_xy_distance_{0.15};
  double max_aim_yaw_error_deg_{90.0};
  double max_acquire_yaw_step_deg_{90.0};
  double max_yaw_rate_deg_s_{540.0};
  double max_pitch_rate_deg_s_{360.0};
  bool yaw_limit_enabled_{false};
  double min_yaw_deg_{-45.0};
  double max_yaw_deg_{45.0};

  bool has_last_cmd_{false};
  bool last_fire_advice_{false};
  double last_cmd_yaw_deg_{0.0};
  double last_cmd_pitch_deg_{0.0};
  rclcpp::Time last_cmd_time_{0, 0, RCL_ROS_TIME};

  float alpha{0.1f};
  std::weak_ptr<rclcpp::Node> node_;
  rclcpp::node_interfaces::OnSetParametersCallbackHandle::SharedPtr param_cb_handle_;
};
}  // namespace fyt::auto_aim
#endif  // ARMOR_SOLVER_SOLVER_HPP_
