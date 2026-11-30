// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include <gtest/gtest.h>

#include "armor_detector/target_geometry.hpp"
#include "armor_detector/types.hpp"

using namespace fyt::auto_aim;

TEST(DigitGeometry, Uses160mmLedBoardAndOffsetDigitWithoutBalancingMargins)
{
  TargetGeometry geometry;
  EXPECT_DOUBLE_EQ(geometry.board_width, 0.160);
  EXPECT_DOUBLE_EQ(geometry.board_height, 0.160);
  EXPECT_DOUBLE_EQ(geometry.digit_width, 0.072);
  EXPECT_DOUBLE_EQ(geometry.digit_height, 0.144);
  EXPECT_DOUBLE_EQ(geometry.margin_left, 0.038);
  EXPECT_DOUBLE_EQ(geometry.margin_right, 0.050);
  EXPECT_DOUBLE_EQ(geometry.margin_top, 0.008);
  EXPECT_DOUBLE_EQ(geometry.margin_bottom, 0.008);
  const auto points = geometry.objectPoints<cv::Point3d>();
  ASSERT_EQ(points.size(), 4U);
  EXPECT_NEAR(points[0].y, 0.042, 1e-12);
  EXPECT_NEAR(points[0].z, -0.072, 1e-12);
  EXPECT_NEAR(points[2].y, -0.030, 1e-12);
  EXPECT_NEAR(points[2].z, 0.072, 1e-12);
  EXPECT_NEAR((points[0].y + points[2].y) / 2, 0.006, 1e-12);
  // Right/bottom are audit values, never averaged into the left/top anchor.
  geometry.margin_right = 0.04;
  geometry.margin_bottom = 0.01;
  const auto unchanged = geometry.objectPoints<cv::Point3d>();
  for (size_t i = 0; i < points.size(); ++i) EXPECT_EQ(points[i], unchanged[i]);
}

TEST(DigitGeometry, RejectsInvalidDimensions)
{
  TargetGeometry geometry;
  geometry.digit_width = 0;
  EXPECT_THROW(geometry.validate(), std::invalid_argument);
  geometry.digit_width = 0.0625;
  geometry.margin_top = -0.1;
  EXPECT_THROW(geometry.validate(), std::invalid_argument);
}

TEST(DigitGeometry, SidewaysDigitKeepsUprightCornerIdsInOriginalPixels)
{
  Armor armor;
  armor.setEnvelope(cv::RotatedRect({760, 559.5f}, {356, 219}, 0), 3);
  const auto points = armor.landmarks();
  ASSERT_EQ(points.size(), 4U);
  const std::vector<cv::Point2f> expected{{938, 669}, {582, 669}, {582, 450}, {938, 450}};
  for (size_t i = 0; i < points.size(); ++i) EXPECT_LT(cv::norm(points[i] - expected[i]), 1e-4);
}
