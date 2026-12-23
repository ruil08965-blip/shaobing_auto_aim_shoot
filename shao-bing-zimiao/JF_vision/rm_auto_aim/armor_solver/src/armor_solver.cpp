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

#include "armor_solver/armor_solver.hpp"
// std
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
// ros2
#include <rcl_interfaces/msg/set_parameters_result.hpp>
// project
#include "armor_solver/armor_solver_node.hpp"
#include "rm_utils/logger/log.hpp"
#include "rm_utils/math/utils.hpp"

namespace fyt::auto_aim
{
Solver::Solver(std::weak_ptr<rclcpp::Node> n) : node_(n)
{
  auto node = node_.lock();

  shooting_range_w_ = node->declare_parameter("solver.shooting_range_width", 0.135);
  shooting_range_h_ = node->declare_parameter("solver.shooting_range_height", 0.135);
  max_fire_armor_angle_deg_ = node->declare_parameter("solver.max_fire_armor_angle_deg", 60.0);
  fire_hysteresis_scale_ = node->declare_parameter("solver.fire_hysteresis_scale", 1.25);
  if (!std::isfinite(shooting_range_w_) || shooting_range_w_ <= 0.0) {
    shooting_range_w_ = 0.135;
  }
  if (!std::isfinite(shooting_range_h_) || shooting_range_h_ <= 0.0) {
    shooting_range_h_ = 0.135;
  }
  if (!std::isfinite(max_fire_armor_angle_deg_)) {
    max_fire_armor_angle_deg_ = 60.0;
  }
  if (!std::isfinite(fire_hysteresis_scale_) || fire_hysteresis_scale_ < 1.0) {
    fire_hysteresis_scale_ = 1.0;
  }
  max_tracking_v_yaw_ = node->declare_parameter("solver.max_tracking_v_yaw", 6.0);
  prediction_delay_ = node->declare_parameter("solver.prediction_delay", 0.0);
  controller_delay_ = node->declare_parameter("solver.controller_delay", 0.0);
  side_angle_ = node->declare_parameter("solver.side_angle", 15.0);
  min_switching_v_yaw_ = node->declare_parameter("solver.min_switching_v_yaw", 1.0);
  max_stamp_age_ = node->declare_parameter("solver.max_stamp_age", 0.35);
  max_flying_time_ = node->declare_parameter("solver.max_flying_time", 1.5);
  min_aim_distance_ = node->declare_parameter("solver.min_aim_distance", 0.25);
  min_xy_distance_ = node->declare_parameter("solver.min_xy_distance", 0.15);
  max_aim_yaw_error_deg_ = node->declare_parameter("solver.max_aim_yaw_error_deg", 90.0);
  max_acquire_yaw_step_deg_ = node->declare_parameter("solver.max_acquire_yaw_step_deg", 90.0);
  max_yaw_rate_deg_s_ = node->declare_parameter("solver.max_yaw_rate_deg_s", 540.0);
  max_pitch_rate_deg_s_ = node->declare_parameter("solver.max_pitch_rate_deg_s", 360.0);
  yaw_limit_enabled_ = node->declare_parameter("solver.yaw_limit_enabled", false);
  min_yaw_deg_ = node->declare_parameter("solver.min_yaw_deg", -45.0);
  max_yaw_deg_ = node->declare_parameter("solver.max_yaw_deg", 45.0);
  if (
    !std::isfinite(min_yaw_deg_) || !std::isfinite(max_yaw_deg_) || min_yaw_deg_ < -180.0 ||
    max_yaw_deg_ > 180.0 || min_yaw_deg_ >= max_yaw_deg_) {
    FYT_WARN(
      "armor_solver", "Invalid solver yaw limits [%.2f, %.2f]; falling back to [-45, 45]",
      min_yaw_deg_, max_yaw_deg_);
    min_yaw_deg_ = -45.0;
    max_yaw_deg_ = 45.0;
  }

  std::string compenstator_type = node->declare_parameter("solver.compensator_type", "ideal");
  trajectory_compensator_ = CompensatorFactory::createCompensator(compenstator_type);
  trajectory_compensator_->iteration_times = node->declare_parameter("solver.iteration_times", 20);
  trajectory_compensator_->velocity = node->declare_parameter("solver.bullet_speed", 20.0);
  trajectory_compensator_->gravity = node->declare_parameter("solver.gravity", 9.8);
  trajectory_compensator_->resistance = node->declare_parameter("solver.resistance", 0.001);
  alpha = node->declare_parameter("filter.alpha", 0.1);
  manual_compensator_ = std::make_unique<ManualCompensator>();
  low_pass_filter = std::make_unique<LowPassFilter>(alpha);
  auto angle_offset = node->declare_parameter("solver.angle_offset", std::vector<std::string>{});
  if (!manual_compensator_->updateMapFlow(angle_offset)) {
    FYT_WARN("armor_solver", "Manual compensator update failed!");
  }

  // 通过参数回调缓存动态参数，消除 250Hz 定时器热路径上的重复 get_parameter 查表开销。
  param_cb_handle_ =
    node->add_on_set_parameters_callback([this](const std::vector<rclcpp::Parameter> & params) {
      rcl_interfaces::msg::SetParametersResult result;
      result.successful = true;
      bool next_yaw_limit_enabled = yaw_limit_enabled_;
      double next_min_yaw_deg = min_yaw_deg_;
      double next_max_yaw_deg = max_yaw_deg_;
      for (const auto & p : params) {
        const auto & name = p.get_name();
        if (
          name == "solver.yaw_limit_enabled" &&
          p.get_type() == rclcpp::ParameterType::PARAMETER_BOOL) {
          next_yaw_limit_enabled = p.as_bool();
          continue;
        }
        if (p.get_type() != rclcpp::ParameterType::PARAMETER_DOUBLE) continue;
        const double v = p.as_double();
        if (!std::isfinite(v)) {
          result.successful = false;
          result.reason = "Solver parameters must be finite";
          return result;
        }
        if (
          (name == "solver.shooting_range_width" || name == "solver.shooting_range_height") &&
          v <= 0.0) {
          result.successful = false;
          result.reason = "solver shooting_range_width/height must be positive";
          return result;
        }
        if (name == "solver.fire_hysteresis_scale" && v < 1.0) {
          result.successful = false;
          result.reason = "solver fire_hysteresis_scale must be >= 1.0";
          return result;
        }
        if (name == "solver.min_yaw_deg")
          next_min_yaw_deg = v;
        else if (name == "solver.max_yaw_deg")
          next_max_yaw_deg = v;
      }
      if (
        next_min_yaw_deg < -180.0 || next_max_yaw_deg > 180.0 ||
        next_min_yaw_deg >= next_max_yaw_deg) {
        result.successful = false;
        result.reason = "solver yaw limits must satisfy -180 <= min_yaw_deg < max_yaw_deg <= 180";
        return result;
      }
      yaw_limit_enabled_ = next_yaw_limit_enabled;
      min_yaw_deg_ = next_min_yaw_deg;
      max_yaw_deg_ = next_max_yaw_deg;

      for (const auto & p : params) {
        if (p.get_type() != rclcpp::ParameterType::PARAMETER_DOUBLE) continue;
        const double v = p.as_double();
        const auto & name = p.get_name();
        if (name == "solver.shooting_range_width" && v > 0.0)
          shooting_range_w_ = v;
        else if (name == "solver.shooting_range_height" && v > 0.0)
          shooting_range_h_ = v;
        else if (name == "solver.max_fire_armor_angle_deg")
          max_fire_armor_angle_deg_ = v;
        else if (name == "solver.fire_hysteresis_scale" && v >= 1.0)
          fire_hysteresis_scale_ = v;
        else if (name == "solver.max_tracking_v_yaw")
          max_tracking_v_yaw_ = v;
        else if (name == "solver.prediction_delay")
          prediction_delay_ = v;
        else if (name == "solver.controller_delay")
          controller_delay_ = v;
        else if (name == "solver.side_angle")
          side_angle_ = v;
        else if (name == "solver.min_switching_v_yaw")
          min_switching_v_yaw_ = v;
        else if (name == "solver.min_xy_distance" && v > 0.0)
          min_xy_distance_ = v;
        else if (name == "solver.max_aim_yaw_error_deg" && v > 0.0 && v <= 180.0)
          max_aim_yaw_error_deg_ = v;
        else if (name == "solver.max_acquire_yaw_step_deg" && v > 0.0 && v <= 180.0)
          max_acquire_yaw_step_deg_ = v;
        else if (name == "solver.max_yaw_rate_deg_s" && v > 0.0)
          max_yaw_rate_deg_s_ = v;
        else if (name == "solver.max_pitch_rate_deg_s" && v > 0.0)
          max_pitch_rate_deg_s_ = v;
      }
      return result;
    });

  state = State::TRACKING_ARMOR;
  overflow_count_ = 0;
  transfer_thresh_ = 5;

  node.reset();
}

rm_interfaces::msg::GimbalCmd Solver::solve(
  const rm_interfaces::msg::Target & target, const rclcpp::Time & current_time,
  std::shared_ptr<tf2_ros::Buffer> tf2_buffer_)
{
  // Get current roll, yaw and pitch of gimbal
  try {
    auto gimbal_tf =
      tf2_buffer_->lookupTransform(target.header.frame_id, "aim_link", tf2::TimePointZero);
    auto msg_q = gimbal_tf.transform.rotation;

    tf2::Quaternion tf_q;
    tf2::fromMsg(msg_q, tf_q);
    const double q_norm = std::sqrt(
      tf_q.x() * tf_q.x() + tf_q.y() * tf_q.y() + tf_q.z() * tf_q.z() + tf_q.w() * tf_q.w());
    if (!std::isfinite(q_norm) || q_norm <= 1e-9) {
      throw std::runtime_error("Invalid gimbal TF quaternion");
    }
    tf_q /= q_norm;
    const tf2::Matrix3x3 rot(tf_q);
    const double fwd_x = rot[0][0];
    const double fwd_y = rot[1][0];
    const double fwd_z = rot[2][0];
    const double fwd_xy = std::hypot(fwd_x, fwd_y);
    if (!std::isfinite(fwd_xy) || fwd_xy < 0.1) {
      throw std::runtime_error("Gimbal TF near vertical gimbal lock");
    }
    double dummy_pitch = 0.0, dummy_yaw = 0.0;
    rot.getRPY(rpy_[0], dummy_pitch, dummy_yaw);
    // 用云台前向轴 +X 投影提取姿态，彻底避免近 ±90° 万向节锁下 getRPY 将 yaw 翻转 180°。
    rpy_[1] = std::atan2(fwd_z, fwd_xy);
    rpy_[2] = std::atan2(fwd_y, fwd_x);
  } catch (tf2::TransformException & ex) {
    FYT_ERROR("armor_solver", "{}", ex.what());
    throw ex;
  }

  // Use flying time to approximately predict the position of target (with strict bounds).
  Eigen::Vector3d target_position(target.position.x, target.position.y, target.position.z);
  if (!target_position.allFinite() || !std::isfinite(target.yaw) || !std::isfinite(target.v_yaw)) {
    throw std::runtime_error("Non-finite target state");
  }
  double target_yaw = target.yaw;
  double flying_time = trajectory_compensator_->getFlyingTime(target_position);
  if (!std::isfinite(flying_time) || flying_time < 0.0) {
    throw std::runtime_error("Invalid flying time");
  }
  flying_time = std::clamp(flying_time, 0.0, max_flying_time_);
  const double stamp_age =
    std::clamp((current_time - rclcpp::Time(target.header.stamp)).seconds(), 0.0, max_stamp_age_);
  const double dt = stamp_age + flying_time + std::clamp(prediction_delay_, -0.2, 0.5);
  target_position.x() += dt * target.velocity.x;
  target_position.y() += dt * target.velocity.y;
  target_position.z() += dt * target.velocity.z;
  target_yaw += dt * target.v_yaw;

  // Choose the best armor to shoot
  std::vector<Eigen::Vector3d> armor_positions = getArmorPositions(
    target_position, target_yaw, target.radius_1, target.radius_2, target.d_zc, target.d_za,
    target.armors_num);
  if (armor_positions.empty()) {
    throw std::runtime_error("No armor positions available");
  }
  int idx =
    selectBestArmor(armor_positions, target_position, target_yaw, target.v_yaw, target.armors_num);
  auto chosen_armor_position = armor_positions.at(idx);
  if (
    !chosen_armor_position.allFinite() || chosen_armor_position.norm() < min_aim_distance_ ||
    chosen_armor_position.head<2>().norm() < min_xy_distance_) {
    throw std::runtime_error("No valid armor to shoot");
  }

  // Calculate yaw, pitch, distance
  double yaw, pitch;
  calcYawAndPitch(chosen_armor_position, rpy_, yaw, pitch);
  double distance = chosen_armor_position.norm();

  // Initialize gimbal_cmd
  rm_interfaces::msg::GimbalCmd gimbal_cmd;
  gimbal_cmd.header = target.header;
  gimbal_cmd.header.stamp = current_time;
  gimbal_cmd.distance = distance;
  gimbal_cmd.fire_advice = false;

  bool armor_angle_ok = true;
  switch (state) {
    case TRACKING_ARMOR: {
      if (std::abs(target.v_yaw) > max_tracking_v_yaw_) {
        overflow_count_++;
      } else {
        overflow_count_ = 0;
      }

      if (overflow_count_ > transfer_thresh_) {
        state = TRACKING_CENTER;
        overflow_count_ = 0;
      }

      // If isOnTarget() never returns true, adjust controller_delay to force the gimbal to move
      if (controller_delay_ != 0) {
        const double ctrl_dt = std::clamp(controller_delay_, -0.2, 0.5);
        target_position.x() += ctrl_dt * target.velocity.x;
        target_position.y() += ctrl_dt * target.velocity.y;
        target_position.z() += ctrl_dt * target.velocity.z;
        target_yaw += ctrl_dt * target.v_yaw;
        armor_positions = getArmorPositions(
          target_position, target_yaw, target.radius_1, target.radius_2, target.d_zc, target.d_za,
          target.armors_num);
        chosen_armor_position = armor_positions.at(idx);
        gimbal_cmd.distance = chosen_armor_position.norm();
        if (
          !chosen_armor_position.allFinite() || chosen_armor_position.norm() < min_aim_distance_ ||
          chosen_armor_position.head<2>().norm() < min_xy_distance_) {
          throw std::runtime_error("No valid armor to shoot");
        }
        calcYawAndPitch(chosen_armor_position, rpy_, yaw, pitch);
      }
      if (
        target.armors_num > 0 && max_fire_armor_angle_deg_ > 0.0 &&
        max_fire_armor_angle_deg_ < 180.0) {
        const double sight_yaw = std::atan2(chosen_armor_position.y(), chosen_armor_position.x());
        const double chosen_armor_yaw =
          target_yaw +
          static_cast<double>(idx) * (2.0 * M_PI / static_cast<double>(target.armors_num));
        const double oblique_rad =
          std::abs(angles::shortest_angular_distance(sight_yaw, chosen_armor_yaw));
        armor_angle_ok = oblique_rad <= (max_fire_armor_angle_deg_ * M_PI / 180.0);
      }
      break;
    }
    case TRACKING_CENTER: {
      if (std::abs(target.v_yaw) < max_tracking_v_yaw_) {
        overflow_count_++;
      } else {
        overflow_count_ = 0;
      }

      if (overflow_count_ > transfer_thresh_) {
        state = TRACKING_ARMOR;
        overflow_count_ = 0;
      }
      if (
        !target_position.allFinite() || target_position.norm() < min_aim_distance_ ||
        target_position.head<2>().norm() < min_xy_distance_) {
        throw std::runtime_error("Invalid center target position");
      }
      calcYawAndPitch(target_position, rpy_, yaw, pitch);
      gimbal_cmd.distance = target_position.norm();
      break;
    }
  }

  // Compensate angle by angle_offset_map
  auto angle_offset =
    manual_compensator_->angleHardCorrect(target_position.head(2).norm(), target_position.z());
  double pitch_offset = angle_offset[0] * M_PI / 180;
  double yaw_offset = angle_offset[1] * M_PI / 180;
  double cmd_pitch = pitch + pitch_offset;
  double cmd_yaw = angles::normalize_angle(yaw + yaw_offset);
  // 仅拦非有限值与 85° 垂直奇点，不对正常云台俯仰行程做窄限幅。
  if (
    !std::isfinite(cmd_yaw) || !std::isfinite(cmd_pitch) ||
    std::abs(cmd_pitch * 180.0 / M_PI) >= 85.0) {
    throw std::runtime_error("Gimbal aim angle out of physical singularity bounds");
  }
  // 单前向随动相机前半球门控：真实可见/短时外推目标绝不可能落在云台正后方(> max_aim_yaw_error_deg_)。
  const double max_aim_yaw_err_rad = max_aim_yaw_error_deg_ * M_PI / 180.0;
  if (std::abs(angles::shortest_angular_distance(rpy_[2], cmd_yaw)) > max_aim_yaw_err_rad) {
    throw std::runtime_error("Target aim yaw outside forward hemisphere");
  }

  gimbal_cmd.yaw = cmd_yaw * 180.0 / M_PI;
  gimbal_cmd.pitch = cmd_pitch * 180.0 / M_PI;

  bool cmd_clamped = false;
  // 绝对偏航角软限位：在进低通滤波之前先钳位目标，防止旋转靶车切板/外推把云台拖飞，
  // 同时避免超界后在边界盲打或滤波器跨 ±180° 反向回拉。
  if (yaw_limit_enabled_ && min_yaw_deg_ < max_yaw_deg_) {
    const double wrapped_yaw_deg = LowPassFilter::wrapDegrees(static_cast<float>(gimbal_cmd.yaw));
    const double clamped_yaw_deg = std::clamp(wrapped_yaw_deg, min_yaw_deg_, max_yaw_deg_);
    if (clamped_yaw_deg != wrapped_yaw_deg) {
      gimbal_cmd.yaw = clamped_yaw_deg;
      cmd_clamped = true;
    }
  }

  if (!has_last_cmd_) {
    // 重锁/恢复首帧以当前云台真实朝向 rpy_[2] 为锚点：前半球(±90°)内零延迟一步到位，超出部分限幅拦截。
    const float cur_yaw_deg =
      LowPassFilter::wrapDegrees(static_cast<float>(rpy_[2] * 180.0 / M_PI));
    const float acquire_delta =
      LowPassFilter::wrapDegrees(static_cast<float>(gimbal_cmd.yaw) - cur_yaw_deg);
    const float max_acq = static_cast<float>(max_acquire_yaw_step_deg_);
    if (std::abs(acquire_delta) > max_acq) {
      gimbal_cmd.yaw =
        LowPassFilter::wrapDegrees(cur_yaw_deg + std::clamp(acquire_delta, -max_acq, max_acq));
      cmd_clamped = true;
    }
  }

  double cmd_dt = LowPassFilter::kNominalDtSec;
  bool has_valid_dt = false;
  if (has_last_cmd_ && current_time.get_clock_type() == last_cmd_time_.get_clock_type()) {
    const double measured_dt = (current_time - last_cmd_time_).seconds();
    if (std::isfinite(measured_dt) && measured_dt > 1e-4 && measured_dt < 0.25) {
      cmd_dt = measured_dt;
      has_valid_dt = true;
    }
  }

  low_pass_filter->update(gimbal_cmd.yaw, gimbal_cmd.pitch, cmd_dt);
  double filtered_yaw = low_pass_filter->getFilteredYaw();
  double filtered_pitch = low_pass_filter->getFilteredPitch();

  // 连续追踪单步角速度护栏：物理级拦截单帧大角度异常瞬跳甩头。
  if (has_valid_dt) {
    const double max_yaw_step = max_yaw_rate_deg_s_ * cmd_dt;
    const double max_pitch_step = max_pitch_rate_deg_s_ * cmd_dt;
    const double yaw_step =
      LowPassFilter::wrapDegrees(static_cast<float>(filtered_yaw - last_cmd_yaw_deg_));
    const double pitch_step = filtered_pitch - last_cmd_pitch_deg_;
    bool rate_clamped = false;
    if (std::abs(yaw_step) > max_yaw_step) {
      filtered_yaw = LowPassFilter::wrapDegrees(
        static_cast<float>(last_cmd_yaw_deg_ + std::clamp(yaw_step, -max_yaw_step, max_yaw_step)));
      rate_clamped = true;
    }
    if (std::abs(pitch_step) > max_pitch_step) {
      filtered_pitch =
        last_cmd_pitch_deg_ + std::clamp(pitch_step, -max_pitch_step, max_pitch_step);
      rate_clamped = true;
    }
    if (rate_clamped) {
      cmd_clamped = true;
      low_pass_filter->initialize(
        static_cast<float>(filtered_yaw), static_cast<float>(filtered_pitch));
    }
  }
  if (yaw_limit_enabled_ && min_yaw_deg_ < max_yaw_deg_) {
    const double wrapped_out = LowPassFilter::wrapDegrees(static_cast<float>(filtered_yaw));
    const double clamped_out = std::clamp(wrapped_out, min_yaw_deg_, max_yaw_deg_);
    if (clamped_out != wrapped_out) {
      filtered_yaw = clamped_out;
      cmd_clamped = true;
      low_pass_filter->initialize(
        static_cast<float>(filtered_yaw), static_cast<float>(filtered_pitch));
    }
  }
  has_last_cmd_ = true;
  last_cmd_yaw_deg_ = filtered_yaw;
  last_cmd_pitch_deg_ = filtered_pitch;
  last_cmd_time_ = current_time;

  // 在弹道补偿 + 人工 angle_offset 生效后判定开火建议，并联动装甲板侧角门控、滞回防抖与限幅抑制。
  const bool can_fire =
    armor_angle_ok && !cmd_clamped &&
    isOnTarget(rpy_[2], rpy_[1], cmd_yaw, cmd_pitch, gimbal_cmd.distance, last_fire_advice_);
  gimbal_cmd.fire_advice = can_fire;
  last_fire_advice_ = can_fire;

  gimbal_cmd.yaw = filtered_yaw;
  gimbal_cmd.pitch = filtered_pitch;
  const double filtered_yaw_rad = gimbal_cmd.yaw * M_PI / 180.0;
  const double filtered_pitch_rad = gimbal_cmd.pitch * M_PI / 180.0;
  gimbal_cmd.yaw_diff = angles::shortest_angular_distance(rpy_[2], filtered_yaw_rad) * 180.0 / M_PI;
  gimbal_cmd.pitch_diff = (filtered_pitch_rad - rpy_[1]) * 180.0 / M_PI;
  if (gimbal_cmd.fire_advice) {
    FYT_DEBUG("armor_solver", "You Need Fire!");
  }
  return gimbal_cmd;
}

bool Solver::isOnTarget(
  const double cur_yaw, const double cur_pitch, const double target_yaw, const double target_pitch,
  const double distance, const bool was_on_target) const noexcept
{
  if (!std::isfinite(distance) || distance <= 0.0) {
    return false;
  }
  // Judge whether to shoot (strict 1.0x entry, smooth fire_hysteresis_scale_ hold)
  const double scale =
    (was_on_target && std::isfinite(fire_hysteresis_scale_) && fire_hysteresis_scale_ > 1.0)
      ? fire_hysteresis_scale_
      : 1.0;
  double shooting_range_yaw = std::abs(atan2((shooting_range_w_ * scale) / 2.0, distance));
  double shooting_range_pitch = std::abs(atan2((shooting_range_h_ * scale) / 2.0, distance));
  // Limit the shooting area to 1 degree (scaled on hold) to avoid not shooting at long distance
  const double min_angle_rad = (1.0 * scale) * M_PI / 180.0;
  shooting_range_yaw = std::max(shooting_range_yaw, min_angle_rad);
  shooting_range_pitch = std::max(shooting_range_pitch, min_angle_rad);
  if (
    std::abs(angles::shortest_angular_distance(cur_yaw, target_yaw)) < shooting_range_yaw &&
    std::abs(cur_pitch - target_pitch) < shooting_range_pitch) {
    return true;
  }

  return false;
}

std::vector<Eigen::Vector3d> Solver::getArmorPositions(
  const Eigen::Vector3d & target_center, const double target_yaw, const double r1, const double r2,
  const double d_zc, const double d_za, const size_t armors_num) const noexcept
{
  auto armor_positions = std::vector<Eigen::Vector3d>(armors_num, Eigen::Vector3d::Zero());
  // Calculate the position of each armor
  bool is_current_pair = true;
  double r = 0., target_dz = 0.;
  for (size_t i = 0; i < armors_num; i++) {
    double temp_yaw = target_yaw + i * (2 * M_PI / armors_num);
    if (armors_num == 4) {
      r = is_current_pair ? r1 : r2;
      target_dz = d_zc + (is_current_pair ? 0 : d_za);
      is_current_pair = !is_current_pair;
    } else {
      r = r1;
      target_dz = d_zc;
    }
    armor_positions[i] =
      target_center + Eigen::Vector3d(-r * cos(temp_yaw), -r * sin(temp_yaw), target_dz);
  }
  return armor_positions;
}

int Solver::selectBestArmor(
  const std::vector<Eigen::Vector3d> & /*armor_positions*/, const Eigen::Vector3d & target_center,
  const double target_yaw, const double target_v_yaw, const size_t armors_num) const noexcept
{
  if (armors_num == 0) return 0;
  // Angle between the car's center and the X-axis
  double alpha = std::atan2(target_center.y(), target_center.x());
  // Angle between the front of observed armor and the X-axis
  double beta = target_yaw;

  // clang-format off
  Eigen::Matrix2d R_odom2center;
  Eigen::Matrix2d R_odom2armor;
  R_odom2center << std::cos(alpha), std::sin(alpha), 
                  -std::sin(alpha), std::cos(alpha);
  R_odom2armor << std::cos(beta), std::sin(beta), 
                 -std::sin(beta), std::cos(beta);
  // clang-format on
  Eigen::Matrix2d R_center2armor = R_odom2center.transpose() * R_odom2armor;

  // 使用全象限 atan2 替代 -asin，杜绝 |alpha - beta| > 90° 时镜像折返误选背面装甲板。
  const double decision_angle = std::atan2(-R_center2armor(0, 1), R_center2armor(0, 0));

  // Angle thresh of the armor jump
  double theta = (target_v_yaw > 0 ? side_angle_ : -side_angle_) / 180.0 * M_PI;

  // Avoid the frequent switch between two armor
  if (std::abs(target_v_yaw) < min_switching_v_yaw_) {
    theta = 0;
  }

  const double sector = 2.0 * M_PI / static_cast<double>(armors_num);
  double temp_angle =
    std::fmod(decision_angle + M_PI / static_cast<double>(armors_num) - theta, 2.0 * M_PI);
  if (temp_angle < 0.0) {
    temp_angle += 2.0 * M_PI;
  }

  int selected_id =
    static_cast<int>(std::floor(temp_angle / sector)) % static_cast<int>(armors_num);
  return selected_id;
}

void Solver::calcYawAndPitch(
  const Eigen::Vector3d & p, const std::array<double, 3> rpy, double & yaw,
  double & pitch) const noexcept
{
  // Calculate yaw and pitch
  yaw = atan2(p.y(), p.x());
  pitch = atan2(p.z(), p.head(2).norm());

  if (double temp_pitch = pitch; trajectory_compensator_->compensate(p, temp_pitch)) {
    pitch = temp_pitch;
  }
}

std::vector<std::pair<double, double>> Solver::getTrajectory() const noexcept
{
  auto trajectory = trajectory_compensator_->getTrajectory(15, rpy_[1]);
  // Rotate
  for (auto & p : trajectory) {
    double x = p.first;
    double y = p.second;
    p.first = x * cos(rpy_[1]) + y * sin(rpy_[1]);
    p.second = -x * sin(rpy_[1]) + y * cos(rpy_[1]);
  }
  return trajectory;
}
void Solver::set_interrupted()
{
  low_pass_filter->setInterrupted(1);
  has_last_cmd_ = false;
  last_fire_advice_ = false;
}

}  // namespace fyt::auto_aim
