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
  CornerStabilizer stabilizer;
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
