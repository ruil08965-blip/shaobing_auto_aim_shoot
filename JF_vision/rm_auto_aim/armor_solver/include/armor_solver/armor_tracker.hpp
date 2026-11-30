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

#ifndef ARMOR_SOLVER_TRACKER_HPP_
#define ARMOR_SOLVER_TRACKER_HPP_

// std
#include <memory>
#include <string>
// ros2
#include <geometry_msgs/msg/point.hpp>
#include <geometry_msgs/msg/quaternion.hpp>
#include <geometry_msgs/msg/vector3.hpp>
// third party
#include <Eigen/Eigen>
// project
#include "armor_solver/motion_model.hpp"
#include "rm_interfaces/msg/armors.hpp"
#include "rm_interfaces/msg/target.hpp"
#include "rm_interfaces/msg/tracker_diagnostics.hpp"
#include "rm_utils/math/extended_kalman_filter.hpp"

namespace fyt::auto_aim
{

enum class ArmorsNum { NORMAL_4 = 4, OUTPOST_3 = 3 };

class Tracker
{
public:
  Tracker(double max_match_distance, double max_match_yaw);

  using Armors = rm_interfaces::msg::Armors;
  using Armor = rm_interfaces::msg::Armor;

  void init(const Armors::SharedPtr & armors_msg) noexcept;

  void update(const Armors::SharedPtr & armors_msg) noexcept;
  void reset() noexcept;
  double prediction_dt() const noexcept { return dt_; }
  rm_interfaces::msg::TrackerDiagnostics diagnostic;

  enum State {
    LOST,
    DETECTING,
    TRACKING,
    TEMP_LOST,
  } tracker_state;

  std::unique_ptr<RobotStateEKF> ekf;

  int tracking_thres = 5;            // Consecutive matches during initial confirmation.
  double lost_time_thres = 0.3;      // Seconds since the last successful measurement.
  double max_prediction_gap = 0.25;  // Reset after a long interruption.
  // 异常测量门控（阶段2）：默认关闭，先观察 NIS 与拒绝原因，再按实机日志开启。
  bool nis_gate_enabled = false;
  double nis_threshold = 13.28;  // 4 维测量 chi-square 99% 起点，按实际日志校准。
  // 换板跳变需同时满足位置残差与 yaw 跳变上限，避免坏观测直写状态。
  bool armor_jump_guard = true;
  double max_armor_jump_yaw = 2.8274;  // 162 度；真实换板跳变应小于该值。
  // 物理速度硬限幅，防止偶发噪声微分出虚假高速并在 TEMP_LOST 期间甩头。
  double max_linear_velocity = 6.0;    // m/s (x, y)
  double max_z_velocity = 3.0;         // m/s (z)
  double max_angular_velocity = 15.0;  // rad/s (v_yaw)

  Armor tracked_armor;
  std::string tracked_id;
  ArmorsNum tracked_armors_num;
  Eigen::VectorXd measurement;
  Eigen::VectorXd target_state;

  // To store another pair of armors message
  double d_za, another_r;

  // To store offset relative to the reference plane
  double d_zc;

private:
  void initEKF(const Armor & a) noexcept;

  void handleArmorJump(const Armor & a) noexcept;

  double orientationToYaw(const Armor & a) noexcept;

  static Eigen::Vector3d getArmorPositionFromState(const Eigen::VectorXd & x) noexcept;

  double max_match_distance_;
  double max_match_yaw_diff_;

  int detect_count_;
  double last_update_stamp_ = -1;
  double last_match_stamp_ = -1;
  double dt_ = 0.005;

  double last_yaw_;
};

}  // namespace fyt::auto_aim

#endif  // ARMOR_SOLVER_ARMOR_TRACKER_HPP_
