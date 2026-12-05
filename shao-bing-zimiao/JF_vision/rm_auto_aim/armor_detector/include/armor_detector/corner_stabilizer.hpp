// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_CORNER_STABILIZER_HPP_
#define ARMOR_DETECTOR_CORNER_STABILIZER_HPP_

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "armor_detector/rotation_compensation.hpp"
#include "armor_detector/types.hpp"

namespace fyt::auto_aim
{
// 低延迟角点滤波（阶段3）：逐帧、只用真实 dt 的一阶自适应 EMA，作用在识别链
// 输出之后、PnP 之前。只对通过角点质量门的观测更新状态；不等待未来帧、不做多
// 帧窗口。输出只改变四角与由其平均得到的中心，其它字段原样保留。
struct CornerStabilizerOptions
{
  bool enabled = true;
  // 时间常数：静止/慢速用 tau_static（中心），快速运动插值到 tau_fast（毫秒）。
  double tau_static_ms = 35.0;
  // 形状通道（四角相对中心偏移）静态时间常数（毫秒）；0=与 tau_static_ms 相同。
  double tau_shape_static_ms = 0.0;
  double tau_fast_ms = 6.0;
  // 归一化速度阈值：|中心位移|/(对角线*dt)，单位“对角线/秒”。
  double speed_low_diag_per_s = 0.25;
  double speed_high_diag_per_s = 3.0;
  // 超过该间隔按新目标处理（重置状态）。
  double reset_gap_s = 0.25;
  // 滤波输出与原始四角最大允许偏差（相对对角线）；超过则回退原始并重置。
  double max_lag_ratio = 0.35;
  double center_gate_px = 16.0;
  double center_gate_scale = 0.8;
  double ambiguity_margin = 0.10;
  // 旋转/缩放感知：目标原地快速自转或快速逼近时，中心位移可能很小，
  // 仅靠中心速度会保持强平滑而造成角度滞后。用相似变换的角速度/尺度变化率
  // 额外触发快速跟随（各自经过低时间常数滤波，避免噪声误触发）。
  double rot_ref_rad_s = 1.5;
  double scale_ref_per_s = 1.0;
  // 3D 偏航透视缩宽感知：灯板绕竖直轴转动时高度几乎不变、仅宽度按 cos(yaw) 收缩/展开，
  // 2D 相似变换角速度为 0 且整体缩放率被竖长高宽比稀释。用对数宽高比变化率驱动形状通道
  // 快速跟随（仅作用于 tau_shape_ms，不扰动中心通道；0=关闭）。
  double aspect_ref_per_s = 1.5;
  double motion_filter_tau_ms = 100.0;
  // 死区保持：原始四角相对上次输出最大偏差不超过该值时冻结输出（0=关闭）。
  // 用于消除静态下的低频“呼吸/扭动”，真实运动超过阈值或触发快速跟随时自动解除。
  double hold_px = 0.0;
  void validate() const;
};

struct StabilizedArmor
{
  Armor armor;  // corners/center = 输出（滤波后或原始），直接送 PnP
  Armor raw;    // 本帧原始测量（仅预览对照）
  bool filtered = false;
  bool reset = false;  // 本帧按原始重建状态（首帧/强制放行/回退/超时）
  bool fallback = false;
  double alpha = 1.0;
  double track_age = 0;
  double speed_diag_per_s = 0;
  double lag_px = 0;
};

struct CornerStabilizerDiagnostic
{
  uint32_t filtered = 0;
  uint32_t passed_through = 0;
  uint32_t reset = 0;
  uint32_t fallback = 0;
  uint32_t ambiguous = 0;
  uint32_t expired = 0;
  uint32_t reset_count = 0;
};

class CornerStabilizer
{
public:
  explicit CornerStabilizer(const CornerStabilizerOptions & options = {});

  // reset_flags 与 armors 对齐；true 表示本帧不滤波、直接以原始四角重建状态
  // （角点门强制放行/首帧/手动重置）。调用方只应传入通过质量门的观测。
  std::vector<StabilizedArmor> update(
    const std::vector<Armor> & armors, const std::vector<bool> & reset_flags, double stamp_seconds,
    cv::Size image_size, const std::string & frame_id,
    const CameraRotationContext & camera_rotation = {});

  void reset();
  const CornerStabilizerDiagnostic & diagnostic() const { return diagnostic_; }
  const CornerStabilizerOptions & options() const { return options_; }

private:
  struct Track
  {
    std::string number;
    std::array<cv::Point2f, 4> corners{};
    cv::Point2f center{};
    double diagonal = 0;
    double stamp = 0;
    // 旋转/缩放/宽高比变化率的低通值，用于自适应触发快速跟随。
    double rotation_rate = 0;
    double scale_rate = 0;
    double aspect_rate = 0;
    double log_aspect = 0;
    bool has_log_aspect = false;
    bool has_rotation = false;
    cv::Matx33d r_world_cam = cv::Matx33d::eye();
  };
  static cv::Point2f meanOf(const std::array<cv::Point2f, 4> & corners);
  static double diagonalOf(const std::array<cv::Point2f, 4> & corners);
  static bool validCorners(const std::array<cv::Point2f, 4> & corners);
  int match(const std::string & number, const cv::Point2f & center, double diagonal) const;
  void resetContext();
  void expire(double stamp_seconds);
  void remember(
    int index, const Armor & armor, double stamp_seconds, bool use_corners,
    const CameraRotationContext & camera_rotation, double rotation_rate = 0.0,
    double scale_rate = 0.0, double aspect_rate = 0.0, double raw_log_aspect = 0.0,
    bool has_log_aspect = false);

  CornerStabilizerOptions options_;
  std::vector<Track> tracks_;
  bool has_context_ = false;
  double last_stamp_ = 0;
  cv::Size image_size_;
  std::string frame_id_;
  CornerStabilizerDiagnostic diagnostic_;
};
}  // namespace fyt::auto_aim
#endif  // ARMOR_DETECTOR_CORNER_STABILIZER_HPP_
