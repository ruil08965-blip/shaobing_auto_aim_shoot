// Copyright 2026. Licensed under the Apache License, Version 2.0.
//
// 阶段1安全阀配套：被门控跳过的原始检测以灰色框显示，前端视觉不明显掉帧。
// 只验证绘制函数与输入不被修改；不涉及识别/PnP。

#include <gtest/gtest.h>

#include <algorithm>
#include <limits>
#include <string>
#include <vector>

#include "armor_detector/preview_image.hpp"
#include "armor_detector/preview_overlay.hpp"

using namespace fyt::auto_aim;

TEST(PreviewSkipped, DrawsGrayQuadAndPreservesMeasurements)
{
  cv::Mat canvas = cv::Mat::zeros(720, 1280, CV_8UC3);
  Armor armor;
  armor.corners = {{{300, 600}, {300, 300}, {450, 300}, {450, 600}}};
  armor.center = {375, 450};
  armor.number = "3";
  const auto before = armor;
  std::vector<Armor> armors{armor};
  const std::vector<std::string> labels{"SUSPECT"};
  const PreviewTransform transform({1440, 1080}, {1280, 720});
  drawSkippedCorners(canvas, armors, labels, transform);

  EXPECT_GT(cv::countNonZero(canvas.reshape(1)), 0);
  // 原图 (300,300) 映射到预览约 (360,200)，灰框线附近应有非黑像素。
  const auto mapped = transform.map({300.0f, 300.0f});
  const cv::Rect around(
    std::max(0, static_cast<int>(mapped.x) - 4), std::max(0, static_cast<int>(mapped.y) - 4), 9, 9);
  EXPECT_GT(cv::countNonZero(canvas(around).reshape(1)), 0);
  // 绘制不修改测量数据。
  ASSERT_EQ(armors.size(), 1U);
  EXPECT_EQ(armors.front().corners, before.corners);
  EXPECT_EQ(armors.front().center, before.center);
  EXPECT_EQ(armors.front().number, before.number);
}

TEST(PreviewSkipped, EmptyOrInvalidInputsDrawNothing)
{
  cv::Mat canvas = cv::Mat::zeros(720, 1280, CV_8UC3);
  const PreviewTransform transform({1440, 1080}, {1280, 720});
  drawSkippedCorners(canvas, {}, {}, transform);
  EXPECT_EQ(cv::countNonZero(canvas.reshape(1)), 0);

  Armor broken;
  broken.center = {100, 100};
  broken.corners = {
    {{std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::quiet_NaN()},
     {std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::quiet_NaN()},
     {std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::quiet_NaN()},
     {std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::quiet_NaN()}}};
  std::vector<Armor> armors{broken};
  drawSkippedCorners(canvas, armors, {}, transform);
  EXPECT_EQ(cv::countNonZero(canvas.reshape(1)), 0);
}
