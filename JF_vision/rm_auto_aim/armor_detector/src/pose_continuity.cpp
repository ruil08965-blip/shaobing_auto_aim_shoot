// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include "armor_detector/pose_continuity.hpp"

#include <Eigen/Geometry>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace fyt::auto_aim
{
namespace
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kDegToRad = kPi / 180.0;

double wrapRadians(double angle) { return std::atan2(std::sin(angle), std::cos(angle)); }

bool extractWorldPose(
  const rm_interfaces::msg::Armor & pose, const Eigen::Matrix3d & R_world_camera,
  const Eigen::Vector3d & t_world_camera, Eigen::Vector3d & world_position, double & world_yaw)
{
  const auto & p = pose.pose.position;
  const auto & q = pose.pose.orientation;
  if (
    !std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z) || !std::isfinite(q.x) ||
    !std::isfinite(q.y) || !std::isfinite(q.z) || !std::isfinite(q.w))
    return false;
  const double norm = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  if (!std::isfinite(norm) || norm <= 1e-12) return false;
  const Eigen::Quaterniond quat(q.w / norm, q.x / norm, q.y / norm, q.z / norm);
  const Eigen::Vector3d cam_position(p.x, p.y, p.z);
  world_position = R_world_camera * cam_position + t_world_camera;
  const Eigen::Vector3d world_normal = R_world_camera * quat.toRotationMatrix().col(0);
  world_yaw = std::atan2(world_normal.y(), world_normal.x());
  return world_position.allFinite() && std::isfinite(world_yaw);
}
}  // namespace

void PoseContinuityOptions::validate() const
{
  for (const double value :
       {max_dt_s, max_position_step_m, max_speed_mps, max_yaw_step_deg, max_yaw_rate_deg_s})
    if (!std::isfinite(value) || value <= 0)
      throw std::invalid_argument("Pose continuity thresholds must be finite and positive");
  if (max_consecutive_rejections < 0 || max_consecutive_rejections > 50)
    throw std::invalid_argument("Pose continuity max_consecutive_rejections must be in [0, 50]");
}

PoseContinuityGate::PoseContinuityGate(const PoseContinuityOptions & options) : options_(options)
{
  options_.validate();
}

void PoseContinuityGate::reset()
{
  history_.clear();
  has_stamp_ = false;
  last_stamp_ = 0;
  diagnostic_ = {};
}

void PoseContinuityGate::expire(double stamp_seconds)
{
  history_.erase(
    std::remove_if(
      history_.begin(), history_.end(),
      [&](const State & state) { return stamp_seconds - state.stamp > options_.max_dt_s; }),
    history_.end());
}

void PoseContinuityGate::remember(
  size_t index, const std::string & number, const Eigen::Vector3d & world_position,
  double world_yaw, double stamp_seconds)
{
  State state;
  state.number = number;
  state.x = world_position.x();
  state.y = world_position.y();
  state.z = world_position.z();
  state.yaw = world_yaw;
  state.stamp = stamp_seconds;
  if (index < history_.size())
    history_[index] = state;
  else
    history_.push_back(state);
}

std::vector<bool> PoseContinuityGate::filter(
  const std::vector<rm_interfaces::msg::Armor> & poses, double stamp_seconds,
  const Eigen::Matrix3d & R_world_camera, const Eigen::Vector3d & t_world_camera)
{
  std::vector<bool> keep(poses.size(), false);
  diagnostic_ = {};
  if (
    !std::isfinite(stamp_seconds) || stamp_seconds <= 0 || !R_world_camera.allFinite() ||
    !t_world_camera.allFinite())
    return keep;
  const bool context_reset = !has_stamp_ || stamp_seconds <= last_stamp_;
  if (context_reset) {
    history_.clear();
    ++diagnostic_.reset_count;
  }
  has_stamp_ = true;
  last_stamp_ = stamp_seconds;
  expire(stamp_seconds);

  // 先在世界系下解析各输入位姿，再做一对一独占关联，避免多目标互抢或覆盖同一历史轨。
  std::vector<bool> pose_valid(poses.size(), false);
  std::vector<Eigen::Vector3d> world_positions(poses.size(), Eigen::Vector3d::Zero());
  std::vector<double> world_yaws(poses.size(), 0.0);
  for (size_t index = 0; index < poses.size(); ++index) {
    if (!extractWorldPose(
          poses[index], R_world_camera, t_world_camera, world_positions[index],
          world_yaws[index])) {
      ++diagnostic_.rejected;
      continue;
    }
    pose_valid[index] = true;
  }

  struct MatchPair
  {
    double distance;
    double dt;
    size_t pose_index;
    size_t history_index;
  };
  std::vector<MatchPair> pairs;
  pairs.reserve(poses.size() * history_.size());
  for (size_t index = 0; index < poses.size(); ++index) {
    if (!pose_valid[index]) continue;
    const auto & position = world_positions[index];
    for (size_t history_index = 0; history_index < history_.size(); ++history_index) {
      const auto & state = history_[history_index];
      if (state.number != poses[index].number) continue;
      const double dt = stamp_seconds - state.stamp;
      if (!std::isfinite(dt) || dt <= 1e-6 || dt > options_.max_dt_s) continue;
      const double distance = std::sqrt(
        (position.x() - state.x) * (position.x() - state.x) +
        (position.y() - state.y) * (position.y() - state.y) +
        (position.z() - state.z) * (position.z() - state.z));
      if (!std::isfinite(distance)) continue;
      pairs.push_back({distance, dt, index, history_index});
    }
  }
  std::sort(pairs.begin(), pairs.end(), [](const MatchPair & a, const MatchPair & b) {
    return a.distance < b.distance;
  });
  std::vector<int> matched(poses.size(), -1);
  std::vector<double> matched_distance(poses.size(), 0.0);
  std::vector<double> matched_dt(poses.size(), 0.0);
  std::vector<bool> history_used(history_.size(), false);
  for (const auto & pair : pairs) {
    if (matched[pair.pose_index] >= 0 || history_used[pair.history_index]) continue;
    matched[pair.pose_index] = static_cast<int>(pair.history_index);
    matched_distance[pair.pose_index] = pair.distance;
    matched_dt[pair.pose_index] = pair.dt;
    history_used[pair.history_index] = true;
  }

  for (size_t index = 0; index < poses.size(); ++index) {
    if (!pose_valid[index]) continue;
    const int best = matched[index];
    if (best < 0) {
      // 无历史/间隔过长：按新目标接受，不制造拒绝。
      keep[index] = true;
      ++diagnostic_.no_history;
      continue;
    }
    auto & state = history_[static_cast<size_t>(best)];
    const double best_dt = matched_dt[index];
    const double best_distance = matched_distance[index];
    const double allowed_position = options_.max_position_step_m + options_.max_speed_mps * best_dt;
    const double allowed_yaw =
      (options_.max_yaw_step_deg + options_.max_yaw_rate_deg_s * best_dt) * kDegToRad;
    const double yaw_step = std::abs(wrapRadians(world_yaws[index] - state.yaw));
    if (best_distance > allowed_position || yaw_step > allowed_yaw) {
      if (options_.max_consecutive_rejections > 0) {
        const auto & pos = world_positions[index];
        bool consistent_pending = false;
        if (state.has_pending) {
          const double p_dt = stamp_seconds - state.pending_stamp;
          if (std::isfinite(p_dt) && p_dt > 1e-6 && p_dt <= options_.max_dt_s) {
            const double p_dist = std::sqrt(
              (pos.x() - state.pending_x) * (pos.x() - state.pending_x) +
              (pos.y() - state.pending_y) * (pos.y() - state.pending_y) +
              (pos.z() - state.pending_z) * (pos.z() - state.pending_z));
            const double p_yaw = std::abs(wrapRadians(world_yaws[index] - state.pending_yaw));
            const double p_allowed_pos =
              options_.max_position_step_m + options_.max_speed_mps * p_dt;
            const double p_allowed_yaw =
              (options_.max_yaw_step_deg + options_.max_yaw_rate_deg_s * p_dt) * kDegToRad;
            consistent_pending = p_dist <= p_allowed_pos && p_yaw <= p_allowed_yaw;
          }
        }
        state.consecutive_rejections = consistent_pending ? (state.consecutive_rejections + 1) : 1;
        state.has_pending = true;
        state.pending_x = pos.x();
        state.pending_y = pos.y();
        state.pending_z = pos.z();
        state.pending_yaw = world_yaws[index];
        state.pending_stamp = stamp_seconds;
        if (state.consecutive_rejections > options_.max_consecutive_rejections) {
          // 连续多帧自身一致：判定旧历史已脏或目标真实换位，强制重建历史脱离盲区。
          keep[index] = true;
          ++diagnostic_.accepted;
          continue;
        }
      }
      ++diagnostic_.rejected;
      continue;
    }
    keep[index] = true;
    ++diagnostic_.accepted;
  }

  // 只让保留项更新历史；被拒项不污染下一帧参考。
  for (size_t index = 0; index < poses.size(); ++index) {
    if (!keep[index]) continue;
    if (matched[index] >= 0)
      remember(
        static_cast<size_t>(matched[index]), poses[index].number, world_positions[index],
        world_yaws[index], stamp_seconds);
    else
      remember(
        history_.size(), poses[index].number, world_positions[index], world_yaws[index],
        stamp_seconds);
  }
  return keep;
}
}  // namespace fyt::auto_aim
