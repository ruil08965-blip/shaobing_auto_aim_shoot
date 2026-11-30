// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_POSE_CONTINUITY_HPP_
#define ARMOR_DETECTOR_POSE_CONTINUITY_HPP_

#include <Eigen/Core>
#include <cstdint>
#include <string>
#include <vector>

#include "rm_interfaces/msg/armor.hpp"

namespace fyt::auto_aim
{
// PnP 位姿连续性门（阶段1）：在识别链之外对已解算位姿做 dt 归一化的合理性
// 检查。只拦截"物理不可能"的跳解（位置步长/速度上界、yaw 步长/转速上界），
// 不改变 PnP 输入、不修改识别链。被拒测量本帧不发布，交下游短时预测。
struct PoseContinuityOptions
{
  bool enabled = true;
  double max_dt_s = 0.20;             // 超过该间隔视为新目标，不做连续性检查
  double max_position_step_m = 0.35;  // 位置步长基础容差（米）
  double max_speed_mps = 6.0;         // 允许的目标速度上界（米/秒）
  double max_yaw_step_deg = 90.0;     // yaw 步长基础容差（度）
  double max_yaw_rate_deg_s = 720.0;  // 允许的目标自旋上界（度/秒）
  // 一致性校验安全阀：同一轨连续被拒且彼此位姿一致达到该帧数后，下一帧重建历史恢复跟踪
  // （消除首帧脏位姿导致的 200ms 死锁盲区）；0=关闭。
  int max_consecutive_rejections = 0;
  void validate() const;
};

struct PoseContinuityDiagnostic
{
  uint32_t accepted = 0;
  uint32_t rejected = 0;
  uint32_t no_history = 0;
  uint32_t reset_count = 0;
};

class PoseContinuityGate
{
public:
  explicit PoseContinuityGate(const PoseContinuityOptions & options = {});

  // 返回与输入一一对应的保留标记；在世界系（odom）下比较位置与法线水平朝向，
  // 避免正对时相机系欧拉角退化以及云台转动导致的误拒。仅保留项更新历史。
  std::vector<bool> filter(
    const std::vector<rm_interfaces::msg::Armor> & poses, double stamp_seconds,
    const Eigen::Matrix3d & R_world_camera = Eigen::Matrix3d::Identity(),
    const Eigen::Vector3d & t_world_camera = Eigen::Vector3d::Zero());

  void reset();
  const PoseContinuityDiagnostic & diagnostic() const { return diagnostic_; }
  const PoseContinuityOptions & options() const { return options_; }

private:
  struct State
  {
    std::string number;
    double x = 0, y = 0, z = 0;
    double yaw = 0;
    double stamp = 0;
    int consecutive_rejections = 0;
    bool has_pending = false;
    double pending_x = 0, pending_y = 0, pending_z = 0;
    double pending_yaw = 0;
    double pending_stamp = 0;
  };
  void remember(
    size_t index, const std::string & number, const Eigen::Vector3d & world_position,
    double world_yaw, double stamp_seconds);
  void expire(double stamp_seconds);

  PoseContinuityOptions options_;
  std::vector<State> history_;
  bool has_stamp_ = false;
  double last_stamp_ = 0;
  PoseContinuityDiagnostic diagnostic_;
};
}  // namespace fyt::auto_aim
#endif  // ARMOR_DETECTOR_POSE_CONTINUITY_HPP_
