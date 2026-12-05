// Copyright 2026. Licensed under the Apache License, Version 2.0.
//
// 阶段3回归：低延迟角点滤波（EMA、真实 dt、速度自适应、重置/回退/不串目标）。
// 只测试识别链之后的滤波模块；不涉及检测/分类/PnP 内部。

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <string>
#include <vector>

#include "armor_detector/corner_stabilizer.hpp"

using namespace fyt::auto_aim;
namespace
{
const cv::Size kSize(2000, 1000);

Armor makeArmor(
  float cx, float cy, float half_width = 40.0f, float half_height = 80.0f,
  const std::string & number = "3")
{
  Armor armor;
  armor.number = number;
  armor.confidence = 0.95f;
  armor.pose_points_valid = true;
  armor.center = {cx, cy};
  armor.corners = {
    {{cx - half_width, cy + half_height},
     {cx - half_width, cy - half_height},
     {cx + half_width, cy - half_height},
     {cx + half_width, cy + half_height}}};
  return armor;
}

std::vector<StabilizedArmor> step(
  CornerStabilizer & stabilizer, const std::vector<Armor> & armors, double stamp,
  const std::vector<bool> & reset_flags = {})
{
  return stabilizer.update(armors, reset_flags, stamp, kSize, "camera");
}

double stdOf(const std::vector<double> & values)
{
  if (values.size() < 2) return 0.0;
  const double mean =
    std::accumulate(values.begin(), values.end(), 0.0) / static_cast<double>(values.size());
  double squared = 0.0;
  for (const double value : values) squared += (value - mean) * (value - mean);
  return std::sqrt(squared / static_cast<double>(values.size()));
}
}  // namespace

TEST(CornerStabilizer, StaticNoiseIsReduced)
{
  CornerStabilizer stabilizer;
  std::vector<double> raw_x, filtered_x;
  const double dt = 0.01;
  for (int frame = 0; frame < 60; ++frame) {
    Armor armor = makeArmor(500, 300);
    for (size_t corner = 0; corner < 4; ++corner) {
      const double offset_x = ((frame + static_cast<int>(corner)) % 5 - 2) * 1.2;
      armor.corners[corner].x += static_cast<float>(offset_x);
    }
    armor.center = {500, 300};
    const auto outputs = step(stabilizer, {armor}, 1.0 + frame * dt);
    ASSERT_EQ(outputs.size(), 1U);
    raw_x.push_back(armor.corners[0].x);
    filtered_x.push_back(outputs.front().armor.corners[0].x);
  }
  ASSERT_GT(stdOf(filtered_x), 0.0);
  EXPECT_LT(stdOf(filtered_x), 0.7 * stdOf(raw_x)) << "静止噪声应至少降低 30%";
}

TEST(CornerStabilizer, RampLagIsBounded)
{
  CornerStabilizer stabilizer;
  const double dt = 0.01;
  const double velocity = 2.0;  // 像素/帧
  std::vector<double> lags;
  for (int frame = 0; frame < 40; ++frame) {
    Armor armor = makeArmor(static_cast<float>(500 + velocity * frame), 300);
    const auto outputs = step(stabilizer, {armor}, 1.0 + frame * dt);
    ASSERT_EQ(outputs.size(), 1U);
    if (frame >= 15) lags.push_back(armor.corners[0].x - outputs.front().armor.corners[0].x);
  }
  for (const double lag : lags) {
    EXPECT_GT(lag, 0.0);
    EXPECT_LT(lag, 15.0) << "慢速运动滞后应有上界";
  }
}

TEST(CornerStabilizer, FastMotionReducesSmoothing)
{
  CornerStabilizer stabilizer;
  const double dt = 0.01;
  const double velocity = 20.0;  // 2000 像素/秒
  double last_alpha = 0.0, last_lag = 0.0;
  for (int frame = 0; frame < 30; ++frame) {
    Armor armor = makeArmor(static_cast<float>(400 + velocity * frame), 300);
    const auto outputs = step(stabilizer, {armor}, 1.0 + frame * dt);
    ASSERT_EQ(outputs.size(), 1U);
    last_alpha = outputs.front().alpha;
    last_lag = outputs.front().lag_px;
  }
  EXPECT_GT(last_alpha, 0.7) << "快速运动应使用更小时间常数（更高 alpha）";
  EXPECT_LT(last_lag, 10.0) << "快速运动不允许明显滞后";
}

TEST(CornerStabilizer, ResetFlagPassesRawAndRebaselines)
{
  CornerStabilizer stabilizer;
  for (int frame = 0; frame < 5; ++frame)
    step(stabilizer, {makeArmor(500, 300)}, 1.0 + frame * 0.01);
  const Armor shifted = makeArmor(540, 300);
  auto outputs = step(stabilizer, {shifted}, 1.06, {true});
  ASSERT_EQ(outputs.size(), 1U);
  EXPECT_FALSE(outputs.front().filtered);
  EXPECT_TRUE(outputs.front().reset);
  EXPECT_EQ(outputs.front().armor.corners, shifted.corners);

  outputs = step(stabilizer, {shifted}, 1.07);
  ASSERT_EQ(outputs.size(), 1U);
  EXPECT_TRUE(outputs.front().filtered);
  EXPECT_LT(outputs.front().lag_px, 1.0);
}

TEST(CornerStabilizer, NumberChangeStartsWithoutFiltering)
{
  CornerStabilizer stabilizer;
  step(stabilizer, {makeArmor(500, 300, 40, 80, "3")}, 1.0);
  const auto outputs = step(stabilizer, {makeArmor(500, 300, 40, 80, "7")}, 1.01);
  ASSERT_EQ(outputs.size(), 1U);
  EXPECT_FALSE(outputs.front().filtered);
}

TEST(CornerStabilizer, TimestampRollbackResetsState)
{
  CornerStabilizer stabilizer;
  for (int frame = 0; frame < 5; ++frame)
    step(stabilizer, {makeArmor(500, 300)}, 2.0 + frame * 0.01);
  const auto outputs = step(stabilizer, {makeArmor(500, 300)}, 1.5);
  ASSERT_EQ(outputs.size(), 1U);
  EXPECT_FALSE(outputs.front().filtered);
  EXPECT_GE(stabilizer.diagnostic().reset_count, 1U);
}

TEST(CornerStabilizer, AmbiguousAssociationPassesRaw)
{
  CornerStabilizer stabilizer;
  step(stabilizer, {makeArmor(400, 300), makeArmor(450, 300)}, 1.0);
  const auto outputs = step(stabilizer, {makeArmor(425, 300)}, 1.01);
  ASSERT_EQ(outputs.size(), 1U);
  EXPECT_FALSE(outputs.front().filtered);
  EXPECT_GE(stabilizer.diagnostic().ambiguous, 1U);
}

TEST(CornerStabilizer, LargeLagFallsBackToRaw)
{
  // 关掉速度/旋转/缩放触发，单独验证"滞后超限回退"这条保护路径。
  CornerStabilizerOptions options;
  options.speed_high_diag_per_s = 1e9;
  options.rot_ref_rad_s = 1e9;
  options.scale_ref_per_s = 1e9;
  CornerStabilizer stabilizer(options);
  for (int frame = 0; frame < 5; ++frame)
    step(stabilizer, {makeArmor(500, 300)}, 1.0 + frame * 0.01);
  // 中心不动、尺寸突然收缩一半以上：速度归一化仍低，EMA 滞后相对新对角线超限。
  Armor deformed = makeArmor(500, 300, 10.0f, 20.0f);
  const auto outputs = step(stabilizer, {deformed}, 1.06);
  ASSERT_EQ(outputs.size(), 1U);
  EXPECT_FALSE(outputs.front().filtered);
  EXPECT_TRUE(outputs.front().fallback);
  EXPECT_TRUE(outputs.front().reset);
  EXPECT_EQ(outputs.front().armor.corners, deformed.corners);
}

TEST(CornerStabilizer, EmptyFrameDoesNotEmitHistory)
{
  CornerStabilizer stabilizer;
  for (int frame = 0; frame < 5; ++frame)
    step(stabilizer, {makeArmor(500, 300)}, 1.0 + frame * 0.01);
  const auto empty = step(stabilizer, {}, 1.06);
  EXPECT_TRUE(empty.empty());
  const auto outputs = step(stabilizer, {makeArmor(500, 300)}, 1.07);
  ASSERT_EQ(outputs.size(), 1U);
  EXPECT_TRUE(outputs.front().filtered);
}

TEST(CornerStabilizer, AggressiveStaticSmoothingReducesMore)
{
  CornerStabilizerOptions options;
  options.tau_static_ms = 120.0;
  options.speed_low_diag_per_s = 0.12;
  options.speed_high_diag_per_s = 2.0;
  CornerStabilizer stabilizer(options);
  std::vector<double> raw_x, filtered_x;
  const double dt = 0.01;
  for (int frame = 0; frame < 80; ++frame) {
    Armor armor = makeArmor(500, 300);
    for (size_t corner = 0; corner < 4; ++corner) {
      const double offset_x = ((frame + static_cast<int>(corner)) % 5 - 2) * 1.2;
      armor.corners[corner].x += static_cast<float>(offset_x);
    }
    const auto outputs = step(stabilizer, {armor}, 1.0 + frame * dt);
    ASSERT_EQ(outputs.size(), 1U);
    raw_x.push_back(armor.corners[0].x);
    filtered_x.push_back(outputs.front().armor.corners[0].x);
  }
  ASSERT_GT(stdOf(filtered_x), 0.0);
  EXPECT_LT(stdOf(filtered_x), 0.5 * stdOf(raw_x)) << "激进静态平滑应至少降低 50%";
}

TEST(CornerStabilizer, RotationTriggersFastFollowing)
{
  CornerStabilizer stabilizer;
  const double dt = 0.01;
  const double angle_step = 1.2 * 3.14159265358979323846 / 180.0;  // 120 度/秒
  Armor raw{};
  double last_alpha = 0.0;
  double last_lag_deg = 0.0;
  for (int frame = 0; frame < 60; ++frame) {
    const double angle = frame * angle_step;
    const double c = std::cos(angle), s = std::sin(angle);
    raw = makeArmor(500, 300);
    for (auto & corner : raw.corners) {
      const float x = corner.x - 500.0f, y = corner.y - 300.0f;
      corner = {static_cast<float>(500 + c * x - s * y), static_cast<float>(300 + s * x + c * y)};
    }
    const auto outputs = step(stabilizer, {raw}, 1.0 + frame * dt);
    ASSERT_EQ(outputs.size(), 1U);
    last_alpha = outputs.front().alpha;
    double sum = 0.0;
    for (size_t corner = 0; corner < 4; ++corner) {
      const auto raw_v = raw.corners[corner] - raw.center;
      const auto out_v = outputs.front().armor.corners[corner] - outputs.front().armor.center;
      const double delta = std::atan2(raw_v.y, raw_v.x) - std::atan2(out_v.y, out_v.x);
      sum += std::abs(std::atan2(std::sin(delta), std::cos(delta)));
    }
    last_lag_deg = 180.0 / 3.14159265358979323846 * sum / 4.0;
  }
  EXPECT_GT(last_alpha, 0.5) << "旋转感知应触发快速跟随";
  EXPECT_LT(last_lag_deg, 10.0) << "120 度/秒自转的角度滞后应有上界";
}

TEST(CornerStabilizer, HoldFreezesLowFrequencyWobble)
{
  CornerStabilizerOptions options;
  options.hold_px = 2.5;
  CornerStabilizer stabilizer(options);
  std::vector<double> raw_x, used_x;
  const double dt = 0.01;
  for (int frame = 0; frame < 200; ++frame) {
    const double wobble = 2.0 * std::sin(2.0 * 3.14159265358979323846 * 0.5 * frame * dt);
    Armor armor = makeArmor(500, 300);
    for (auto & corner : armor.corners) corner.x += static_cast<float>(wobble);
    const auto outputs = step(stabilizer, {armor}, 1.0 + frame * dt);
    ASSERT_EQ(outputs.size(), 1U);
    raw_x.push_back(armor.corners[0].x);
    used_x.push_back(outputs.front().armor.corners[0].x);
  }
  ASSERT_GT(stdOf(raw_x), 1.0);
  EXPECT_LT(stdOf(used_x), 0.2 * stdOf(raw_x)) << "死区保持应基本冻结低频摆动";
}

TEST(CornerStabilizer, HoldReleasesOnRealMotion)
{
  CornerStabilizerOptions options;
  options.hold_px = 2.0;
  CornerStabilizer stabilizer(options);
  auto outputs = step(stabilizer, {makeArmor(500, 300)}, 1.0);
  for (int frame = 1; frame <= 10; ++frame)
    outputs = step(stabilizer, {makeArmor(500, 300)}, 1.0 + frame * 0.01);
  const auto before = outputs.front().armor.center.x;
  for (int frame = 11; frame <= 16; ++frame)
    outputs = step(stabilizer, {makeArmor(500 + 10.0f * (frame - 10), 300)}, 1.0 + frame * 0.01);
  const auto after = outputs.front().armor.center.x;
  EXPECT_GT(after - before, 30.0) << "真实运动必须解除保持并跟上";
  EXPECT_LT(std::abs((500 + 60.0f) - after), 15.0) << "保持解除后滞后应有上界";
}

TEST(CornerStabilizer, HoldBypassedWhenRotationTriggers)
{
  CornerStabilizerOptions options;
  options.hold_px = 3.0;
  CornerStabilizer stabilizer(options);
  const double dt = 0.01;
  const double angle_step = 1.2 * 3.14159265358979323846 / 180.0;  // 120 度/秒
  double lag_deg = 0.0;
  for (int frame = 0; frame < 60; ++frame) {
    const double angle = frame * angle_step;
    const double c = std::cos(angle), s = std::sin(angle);
    Armor armor = makeArmor(500, 300);
    for (auto & corner : armor.corners) {
      const float x = corner.x - 500.0f, y = corner.y - 300.0f;
      corner = {static_cast<float>(500 + c * x - s * y), static_cast<float>(300 + s * x + c * y)};
    }
    const auto outputs = step(stabilizer, {armor}, 1.0 + frame * dt);
    ASSERT_EQ(outputs.size(), 1U);
    double sum = 0.0;
    for (size_t corner = 0; corner < 4; ++corner) {
      const auto raw_v = armor.corners[corner] - armor.center;
      const auto out_v = outputs.front().armor.corners[corner] - outputs.front().armor.center;
      const double delta = std::atan2(raw_v.y, raw_v.x) - std::atan2(out_v.y, out_v.x);
      sum += std::abs(std::atan2(std::sin(delta), std::cos(delta)));
    }
    lag_deg = 180.0 / 3.14159265358979323846 * sum / 4.0;
  }
  EXPECT_LT(lag_deg, 10.0) << "旋转触发时必须绕过死区保持";
}

TEST(CornerStabilizer, CameraRotationCompensationEliminatesGimbalTrackingLag)
{
  const std::array<double, 9> k{1000.0, 0.0, 720.0, 0.0, 1000.0, 540.0, 0.0, 0.0, 1.0};
  const std::array<cv::Vec3d, 4> world_quad{{
    {-0.08, 0.16, 2.0},
    {-0.08, -0.16, 2.0},
    {0.08, -0.16, 2.0},
    {0.08, 0.16, 2.0},
  }};
  auto projectAtYaw = [&](double yaw_rad) {
    const double c = std::cos(yaw_rad), s = std::sin(yaw_rad);
    const cv::Matx33d r_world_cam(c, 0.0, s, 0.0, 1.0, 0.0, -s, 0.0, c);
    const auto ctx = makeCameraRotationContext(k, r_world_cam);
    Armor armor;
    armor.number = "3";
    armor.confidence = 0.95f;
    armor.pose_points_valid = true;
    cv::Point2f center(0, 0);
    for (size_t i = 0; i < 4; ++i) {
      const cv::Vec3d p_cam = r_world_cam.t() * world_quad[i];
      const cv::Vec3d uvw = ctx.k * (p_cam * (1.0 / p_cam[2]));
      armor.corners[i] = {static_cast<float>(uvw[0]), static_cast<float>(uvw[1])};
      center += armor.corners[i];
    }
    armor.center = center * 0.25f;
    return std::pair<Armor, CameraRotationContext>{armor, ctx};
  };

  CornerStabilizerOptions options;
  options.tau_static_ms = 60.0;
  options.tau_shape_static_ms = 90.0;
  options.tau_fast_ms = 6.0;
  CornerStabilizer compensated(options);
  CornerStabilizer uncompensated(options);

  const double dt = 0.005;  // 200 FPS
  double max_comp_lag = 0.0;
  double last_uncomp_lag = 0.0;
  for (int frame = 0; frame < 60; ++frame) {
    // 6 deg/s fine-aiming gimbal pan across a world-stationary target (~105 px/s image sweep):
    // without rotation compensation, slow gimbal corrections drag behind and induce oscillation.
    const double yaw_rad = (-5.0 + 0.03 * frame) * 3.14159265358979323846 / 180.0;
    const auto [raw, ctx] = projectAtYaw(yaw_rad);
    const auto out_comp = compensated.update({raw}, {}, 1.0 + frame * dt, kSize, "camera", ctx);
    const auto out_uncomp = uncompensated.update({raw}, {}, 1.0 + frame * dt, kSize, "camera");
    ASSERT_EQ(out_comp.size(), 1U);
    ASSERT_EQ(out_uncomp.size(), 1U);
    if (frame > 0) {
      EXPECT_TRUE(out_comp.front().filtered);
      max_comp_lag = std::max(max_comp_lag, out_comp.front().lag_px);
      last_uncomp_lag = out_uncomp.front().lag_px;
    }
  }
  EXPECT_LT(max_comp_lag, 0.1) << "纯云台旋转下静止靶经旋转补偿后不应产生滞后与虚假世界漂移";
  EXPECT_GT(last_uncomp_lag, 1.0) << "无旋转补偿对照应出现明显像素拖尾";
}

TEST(CornerStabilizer, DecoupledCenterAndShapeFilterKeepsCenterLowLatencyAndShapeSmooth)
{
  CornerStabilizerOptions options;
  options.tau_static_ms = 18.0;
  options.tau_shape_static_ms = 80.0;
  options.tau_fast_ms = 4.0;
  options.hold_px = 0.0;
  CornerStabilizer decoupled(options);

  const double dt = 0.005;  // 200 FPS
  std::vector<double> raw_width, filtered_width;
  double steady_center_lag = 0.0;
  for (int frame = 0; frame < 80; ++frame) {
    // Slow center drift (0.4 px/frame = 80 px/s) + ±2 px symmetric width flicker.
    const float cx = 500.0f + 0.4f * static_cast<float>(frame);
    const float jitter = (frame % 2 == 0 ? 2.0f : -2.0f);
    Armor armor = makeArmor(cx, 300.0f, 40.0f + jitter, 80.0f);
    const auto outputs = step(decoupled, {armor}, 1.0 + frame * dt);
    ASSERT_EQ(outputs.size(), 1U);
    const auto & out = outputs.front().armor;
    const double w_raw = cv::norm(armor.corners[2] - armor.corners[1]);
    const double w_filt = cv::norm(out.corners[2] - out.corners[1]);
    if (frame >= 20) {
      raw_width.push_back(w_raw);
      filtered_width.push_back(w_filt);
      steady_center_lag = std::abs(armor.center.x - out.center.x);
    }
  }
  EXPECT_LT(steady_center_lag, 2.0) << "中心通道低时间常数应保持极小跟踪滞后";
  EXPECT_LT(stdOf(filtered_width), 0.2 * stdOf(raw_width)) << "形状通道应显著压制高频框宽抖动";
}

TEST(CornerStabilizer, YawForeshorteningTriggersFastShapeFollowingWithoutStaticNarrowJitter)
{
  CornerStabilizerOptions with_aspect;
  with_aspect.tau_static_ms = 18.0;
  with_aspect.tau_shape_static_ms = 55.0;
  with_aspect.tau_fast_ms = 4.0;
  with_aspect.aspect_ref_per_s = 1.5;

  CornerStabilizerOptions without_aspect = with_aspect;
  without_aspect.aspect_ref_per_s = 0.0;

  CornerStabilizer fast_shape(with_aspect);
  CornerStabilizer legacy_shape(without_aspect);

  // 1) In-place 3D yaw rotation (15 deg -> 68 deg over 0.25 s at 200 FPS, center fixed):
  // height stays 160 px while width foreshortens as cos(yaw).
  const double dt = 0.005;
  double fast_width_lag = 0.0;
  double legacy_width_lag = 0.0;
  for (int frame = 0; frame <= 50; ++frame) {
    const double yaw_deg = 15.0 + (53.0 / 50.0) * static_cast<double>(frame);
    const float half_width =
      static_cast<float>(40.0 * std::cos(yaw_deg * 3.14159265358979323846 / 180.0));
    const Armor raw = makeArmor(500.0f, 300.0f, half_width, 80.0f, "3");
    const auto out_fast = step(fast_shape, {raw}, 1.0 + frame * dt);
    const auto out_legacy = step(legacy_shape, {raw}, 1.0 + frame * dt);
    ASSERT_EQ(out_fast.size(), 1U);
    ASSERT_EQ(out_legacy.size(), 1U);
    const double raw_w = cv::norm(raw.corners[2] - raw.corners[1]);
    const double fast_w =
      cv::norm(out_fast.front().armor.corners[2] - out_fast.front().armor.corners[1]);
    const double legacy_w =
      cv::norm(out_legacy.front().armor.corners[2] - out_legacy.front().armor.corners[1]);
    fast_width_lag = std::abs(fast_w - raw_w);
    legacy_width_lag = std::abs(legacy_w - raw_w);
  }
  EXPECT_LT(fast_width_lag, 2.5) << "3D 偏航缩宽应切入快速形状通道，避免 55ms 滞后";
  EXPECT_LT(fast_width_lag, 0.45 * legacy_width_lag) << "相比未开启宽高比感知应显著降低宽度滞后";

  // 2) Far-range narrow digit "1" (width ~16 px, height ~44 px) with ±0.8 px static breathing:
  // must NOT falsely trigger fast shape channel or degrade static width smoothing.
  CornerStabilizer narrow_static(with_aspect);
  std::vector<double> raw_narrow_w, filt_narrow_w;
  for (int frame = 0; frame < 80; ++frame) {
    const float jitter = ((frame % 4 < 2) ? 0.4f : -0.4f);  // ±0.8 px total width flicker
    const Armor raw = makeArmor(500.0f, 300.0f, 8.0f + jitter, 22.0f, "1");
    const auto out = step(narrow_static, {raw}, 2.0 + frame * dt);
    ASSERT_EQ(out.size(), 1U);
    if (frame >= 20) {
      raw_narrow_w.push_back(cv::norm(raw.corners[2] - raw.corners[1]));
      const double filt_w = cv::norm(out.front().armor.corners[2] - out.front().armor.corners[1]);
      filt_narrow_w.push_back(filt_w);
    }
  }
  EXPECT_LT(stdOf(filt_narrow_w), 0.35 * stdOf(raw_narrow_w))
    << "远距离窄数字 1 静态 ±0.8px 边缘呼吸不应误触发快速通道";
}
