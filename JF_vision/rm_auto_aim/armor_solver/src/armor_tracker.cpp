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

#include "armor_solver/armor_tracker.hpp"
// std
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <memory>
#include <string>
// ros2
#include <tf2/LinearMath/Matrix3x3.h>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2/convert.h>

#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
// third party
#include <angles/angles.h>
// project
#include "rm_utils/logger/log.hpp"

namespace fyt::auto_aim
{
namespace
{
using Diagnostic = rm_interfaces::msg::TrackerDiagnostics;
double stampSeconds(const std_msgs::msg::Header & header)
{
  return static_cast<double>(header.stamp.sec) + header.stamp.nanosec * 1e-9;
}
bool finiteArmor(const Tracker::Armor & armor)
{
  const auto & p = armor.pose.position;
  const auto & q = armor.pose.orientation;
  const double norm = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
  return !armor.number.empty() && std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) &&
         std::isfinite(norm) && norm > 1e-12;
}
double rawArmorYaw(const Tracker::Armor & armor) noexcept
{
  const auto & q = armor.pose.orientation;
  const double norm = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  if (!std::isfinite(norm) || norm <= 1e-12) return 0.0;
  const tf2::Quaternion value(q.x / norm, q.y / norm, q.z / norm, q.w / norm);
  const tf2::Matrix3x3 rot(value);
  // 与上游 pose_continuity 统一：用装甲板 +X 法向轴 R.col(0) 的水平投影提 yaw，
  // 杜绝大俯仰伴随横滚时 ZYX 欧拉角 getRPY 发生 ±180° 等价跳变。
  double nx = rot[0][0];
  double ny = rot[1][0];
  const double n_xy = std::hypot(nx, ny);
  const double px = armor.pose.position.x;
  const double py = armor.pose.position.y;
  const double p_xy = std::hypot(px, py);
  if (n_xy < 1e-4) {
    return p_xy > 1e-4 ? std::atan2(py, px) : 0.0;
  }
  // 物理朝向保护：可见前向装甲板 +X 内法向（指向敌车中心）必须背离原点；
  // 若极端姿态畸变导致法向朝向原点一侧，自动翻回正向，防止把车中心反推到自身云台或背后。
  if (p_xy > 0.1 && (nx * px + ny * py) < 0.0) {
    nx = -nx;
    ny = -ny;
  }
  return std::atan2(ny, nx);
}
double yawNear(const Tracker::Armor & armor, double reference) noexcept
{
  return reference + angles::shortest_angular_distance(reference, rawArmorYaw(armor));
}
}  // namespace

Tracker::Tracker(double max_match_distance, double max_match_yaw_diff)
: tracker_state(LOST),
  tracked_id(""),
  tracked_armors_num(ArmorsNum::NORMAL_4),
  measurement(Eigen::VectorXd::Zero(Z_N)),
  target_state(Eigen::VectorXd::Zero(X_N)),
  d_za(0),
  another_r(0.26),
  d_zc(0),
  max_match_distance_(max_match_distance),
  max_match_yaw_diff_(max_match_yaw_diff),
  detect_count_(0),
  last_yaw_(0)
{
}

void Tracker::reset() noexcept
{
  tracker_state = LOST;
  tracked_id.clear();
  tracked_armors_num = ArmorsNum::NORMAL_4;
  tracked_armor = Armor{};
  target_state = Eigen::VectorXd::Zero(X_N);
  measurement = Eigen::VectorXd::Zero(Z_N);
  detect_count_ = 0;
  last_update_stamp_ = last_match_stamp_ = -1;
  last_yaw_ = 0;
  d_za = d_zc = 0;
  another_r = 0.26;
  dt_ = 0.005;
  if (ekf) ekf->reset(target_state);
}

void Tracker::init(const Armors::SharedPtr & armors_msg) noexcept
{
  reset();
  diagnostic = Diagnostic{};
  diagnostic.header = armors_msg->header;
  diagnostic.position_residual = diagnostic.yaw_residual = -1;
  diagnostic.nis = -1;
  const double stamp = stampSeconds(armors_msg->header);
  if (!std::isfinite(stamp) || stamp <= 0) {
    diagnostic.reason = Diagnostic::INVALID_TIME;
    return;
  }
  const Armor * best = nullptr;
  for (const auto & armor : armors_msg->armors) {
    if (!finiteArmor(armor)) continue;
    if (!best || armor.distance_to_image_center < best->distance_to_image_center) best = &armor;
  }
  if (!best) {
    diagnostic.reason = Diagnostic::NO_INPUT;
    return;
  }
  tracked_armor = *best;
  initEKF(tracked_armor);
  tracked_id = tracked_armor.number;
  tracked_armors_num = tracked_id == "outpost" ? ArmorsNum::OUTPOST_3 : ArmorsNum::NORMAL_4;
  tracker_state = DETECTING;
  last_update_stamp_ = last_match_stamp_ = stamp;
  diagnostic.reason = Diagnostic::INITIALIZING;
  diagnostic.state = tracker_state;
}

void Tracker::update(const Armors::SharedPtr & armors_msg) noexcept
{
  diagnostic = Diagnostic{};
  diagnostic.header = armors_msg->header;
  diagnostic.position_residual = diagnostic.yaw_residual = -1;
  diagnostic.nis = -1;
  const double stamp = stampSeconds(armors_msg->header);
  const double elapsed = stamp - last_update_stamp_;
  if (!std::isfinite(stamp) || stamp <= 0 || !std::isfinite(elapsed) || elapsed <= 0) {
    reset();
    diagnostic.reason = Diagnostic::INVALID_TIME;
    diagnostic.state = tracker_state;
    return;
  }
  const double age = stamp - last_match_stamp_;
  if (elapsed > max_prediction_gap || age > lost_time_thres) {
    const auto reason = elapsed > max_prediction_gap ? Diagnostic::GAP_RESET : Diagnostic::TIMEOUT;
    init(armors_msg);
    diagnostic.reason = reason;
    return;
  }
  dt_ = elapsed;
  diagnostic.dt = dt_;
  diagnostic.since_last_match = age;
  ekf->setPredictFunc(Predict{
    dt_, tracked_id == "outpost" ? MotionModel::CONSTANT_ROTATION : MotionModel::CONSTANT_VEL_ROT});
  target_state = ekf->predict();
  const auto predicted_position = getArmorPositionFromState(target_state);
  const Armor * selected = nullptr;
  double min_position_diff = DBL_MAX, selected_yaw = 0, yaw_diff = DBL_MAX;
  int same_id_count = 0;
  for (const auto & armor : armors_msg->armors) {
    if (armor.number != tracked_id || !finiteArmor(armor)) continue;
    ++same_id_count;
    const auto & p = armor.pose.position;
    const double error = (predicted_position - Eigen::Vector3d(p.x, p.y, p.z)).norm();
    if (error < min_position_diff) {
      selected = &armor;
      min_position_diff = error;
      selected_yaw = yawNear(armor, target_state(6));
      yaw_diff = std::abs(selected_yaw - target_state(6));
    }
  }
  diagnostic.reason = armors_msg->armors.empty() ? Diagnostic::NO_INPUT : Diagnostic::NO_SAME_ID;
  bool matched = false;
  if (selected) {
    diagnostic.position_residual = min_position_diff;
    diagnostic.yaw_residual = yaw_diff;
    if (min_position_diff < max_match_distance_ && yaw_diff < max_match_yaw_diff_) {
      tracked_armor = *selected;
      last_yaw_ = selected_yaw;
      const auto & p = selected->pose.position;
      measurement = Eigen::Vector4d(p.x, p.y, p.z, selected_yaw);
      if (nis_gate_enabled) {
        // 异常测量不写入状态与速度：NIS 超阈值时按未匹配处理，交短时预测兜底。
        const auto gated = ekf->updateGated(measurement, nis_threshold);
        diagnostic.nis = gated.nis;
        if (gated.accepted) {
          target_state = gated.state;
          matched = true;
          diagnostic.reason = Diagnostic::MATCHED;
        } else {
          diagnostic.reason = Diagnostic::INNOVATION_GATE;
        }
      } else {
        target_state = ekf->update(measurement);
        matched = true;
        diagnostic.reason = Diagnostic::MATCHED;
      }
    } else if (
      same_id_count == 1 && yaw_diff > max_match_yaw_diff_ &&
      (!armor_jump_guard ||
       (min_position_diff < max_match_distance_ && std::abs(yaw_diff) <= max_armor_jump_yaw))) {
      tracked_armor = *selected;
      handleArmorJump(*selected);
      diagnostic.reason = Diagnostic::ARMOR_JUMP;
    } else {
      diagnostic.reason =
        min_position_diff >= max_match_distance_ ? Diagnostic::POSITION_GATE : Diagnostic::YAW_GATE;
    }
  }
  if (!target_state.allFinite() || !ekf->covariance().allFinite()) {
    reset();
    diagnostic.reason = Diagnostic::INVALID_TIME;
    diagnostic.state = tracker_state;
    return;
  }
  bool clamped = false;
  auto clampState = [&](int index, double lower, double upper) {
    if (target_state(index) < lower || target_state(index) > upper) {
      target_state(index) = std::clamp(target_state(index), lower, upper);
      clamped = true;
    }
  };
  clampState(1, -max_linear_velocity, max_linear_velocity);
  clampState(3, -max_linear_velocity, max_linear_velocity);
  clampState(5, -max_z_velocity, max_z_velocity);
  clampState(7, -max_angular_velocity, max_angular_velocity);
  clampState(8, 0.12, 0.4);
  if (clamped) ekf->setState(target_state);
  const bool was_temporarily_lost = tracker_state == TEMP_LOST;
  if (matched) {
    last_match_stamp_ = stamp;
    diagnostic.since_last_match = 0;
    if (tracker_state == DETECTING) {
      ++detect_count_;
      if (detect_count_ > tracking_thres) {
        tracker_state = TRACKING;
        detect_count_ = 0;
      } else {
        diagnostic.reason = Diagnostic::CONFIRMING;
      }
    } else {
      tracker_state = TRACKING;
    }
  } else if (tracker_state == DETECTING) {
    reset();
  } else {
    tracker_state = TEMP_LOST;
  }
  diagnostic.measurement_matched = matched;
  diagnostic.resumed = matched && was_temporarily_lost;
  diagnostic.prediction_only =
    !matched && tracker_state == TEMP_LOST && diagnostic.reason != Diagnostic::ARMOR_JUMP;
  diagnostic.state = tracker_state;
  if (tracker_state != LOST) last_update_stamp_ = stamp;
}

void Tracker::initEKF(const Armor & a) noexcept
{
  double xa = a.pose.position.x;
  double ya = a.pose.position.y;
  double za = a.pose.position.z;
  last_yaw_ = 0;
  double yaw = orientationToYaw(a);

  // Set initial position at 0.2m behind the target
  target_state = Eigen::VectorXd::Zero(X_N);
  double r = 0.26;
  double xc = xa + r * cos(yaw);
  double yc = ya + r * sin(yaw);
  double zc = za;
  d_za = 0, d_zc = 0, another_r = r;
  target_state << xc, 0, yc, 0, zc, 0, yaw, 0, r, d_zc;

  ekf->reset(target_state);
}

void Tracker::handleArmorJump(const Armor & current_armor) noexcept
{
  double last_yaw = target_state(6);
  double yaw = orientationToYaw(current_armor);

  if (std::abs(yaw - last_yaw) > 0.4) {
    // Armor angle also jumped, take this case as target spinning
    target_state(6) = yaw;
    // Only 4 armors has 2 radius and height
    if (tracked_armors_num == ArmorsNum::NORMAL_4) {
      d_za = target_state(4) + target_state(9) - current_armor.pose.position.z;
      std::swap(target_state(8), another_r);
      d_zc = d_zc == 0 ? -d_za : 0;
      target_state(9) = d_zc;
    }
    FYT_DEBUG("armor_solver", "Armor Jump!");
  }

  auto p = current_armor.pose.position;
  Eigen::Vector3d current_p(p.x, p.y, p.z);
  Eigen::Vector3d infer_p = getArmorPositionFromState(target_state);

  if ((current_p - infer_p).norm() > max_match_distance_) {
    // If the distance between the current armor and the inferred armor is too
    // large, the state is wrong, reset center position and velocity in the
    // state
    d_zc = 0;
    double r = target_state(8);
    target_state(0) = p.x + r * cos(yaw);  // xc
    target_state(1) = 0;                   // vxc
    target_state(2) = p.y + r * sin(yaw);  // yc
    target_state(3) = 0;                   // vyc
    target_state(4) = p.z;                 // zc
    target_state(5) = 0;                   // vzc
    target_state(9) = d_zc;                // d_zc
    FYT_WARN("armor_solver", "State wrong!");
  }

  ekf->setState(target_state);
}

double Tracker::orientationToYaw(const Armor & a) noexcept
{
  // Make yaw change continuous (-pi~pi to -inf~inf) using gimbal-lock-free normal projection.
  const double yaw = last_yaw_ + angles::shortest_angular_distance(last_yaw_, rawArmorYaw(a));
  last_yaw_ = yaw;
  return yaw;
}

Eigen::Vector3d Tracker::getArmorPositionFromState(const Eigen::VectorXd & x) noexcept
{
  // Calculate predicted position of the current armor
  double xc = x(0), yc = x(2), za = x(4) + x(9);
  double yaw = x(6), r = x(8);
  double xa = xc - r * cos(yaw);
  double ya = yc - r * sin(yaw);
  return Eigen::Vector3d(xa, ya, za);
}

}  // namespace fyt::auto_aim
