// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include <gtest/gtest.h>

#include <limits>

#include "hik_camera/camera_geometry.hpp"

namespace
{
sensor_msgs::msg::CameraInfo nativeInfo()
{
  sensor_msgs::msg::CameraInfo info;
  info.width = 1440;
  info.height = 1080;
  info.k = {2583.170104, 0, 691.974378, 0, 2580.434211, 534.778655, 0, 0, 1};
  info.p = {2551.492188, 0, 690.801723, 0, 0, 2560.367920, 532.818836, 0, 0, 0, 1, 0};
  info.r = {1, 0, 0, 0, 1, 0, 0, 0, 1};
  info.d = {-0.158571, 0.109355, -0.004010, -0.000165, 0.623830};
  info.distortion_model = "plumb_bob";
  return info;
}
}  // namespace

TEST(CameraGeometry, HardwareCropTranslatesPrincipalPointsAndPreservesFocalLengths)
{
  const auto original = nativeInfo();
  const auto cropped = hik_camera::cropCameraInfo(original, 1280, 720, 80, 180);
  EXPECT_EQ(cropped.width, 1280U);
  EXPECT_EQ(cropped.height, 720U);
  EXPECT_DOUBLE_EQ(cropped.k[0], original.k[0]);
  EXPECT_DOUBLE_EQ(cropped.k[4], original.k[4]);
  EXPECT_NEAR(cropped.k[2], 611.974378, 1e-9);
  EXPECT_NEAR(cropped.k[5], 354.778655, 1e-9);
  EXPECT_NEAR(cropped.p[2], 610.801723, 1e-9);
  EXPECT_NEAR(cropped.p[6], 352.818836, 1e-9);
  EXPECT_EQ(cropped.d, original.d);
  EXPECT_EQ(cropped.r, original.r);
  EXPECT_EQ(cropped.roi.width, 0U);
  EXPECT_EQ(cropped.roi.x_offset, 0U);
  EXPECT_EQ(cropped.binning_x, 1U);
  EXPECT_DOUBLE_EQ(original.k[2], 691.974378);
}

TEST(CameraGeometry, NormalizedRaysStayIdenticalAfterCropping)
{
  const auto original = nativeInfo();
  const auto cropped = hik_camera::cropCameraInfo(original, 1280, 720, 80, 180);
  for (const double x : {100.0, 700.0, 1300.0})
    for (const double y : {200.0, 500.0, 850.0}) {
      EXPECT_NEAR(
        (x - original.k[2]) / original.k[0], (x - 80 - cropped.k[2]) / cropped.k[0], 1e-12);
      EXPECT_NEAR(
        (y - original.k[5]) / original.k[4], (y - 180 - cropped.k[5]) / cropped.k[4], 1e-12);
    }
}

TEST(CameraGeometry, RejectsInvalidOrAlreadyCroppedCalibration)
{
  auto original = nativeInfo();
  EXPECT_THROW(hik_camera::cropCameraInfo(original, 0, 720, 80, 180), std::invalid_argument);
  EXPECT_THROW(hik_camera::cropCameraInfo(original, 1280, 720, 161, 180), std::invalid_argument);
  EXPECT_THROW(hik_camera::cropCameraInfo(original, 1280, 720, 80, 361), std::invalid_argument);
  EXPECT_THROW(
    hik_camera::cropCameraInfo(original, 1280, 720, UINT32_MAX, 180), std::invalid_argument);
  original.binning_x = 2;
  EXPECT_THROW(hik_camera::cropCameraInfo(original, 1280, 720, 80, 180), std::invalid_argument);
  original = nativeInfo();
  original.roi.x_offset = 80;
  EXPECT_THROW(hik_camera::cropCameraInfo(original, 1280, 720, 80, 180), std::invalid_argument);
  original = nativeInfo();
  original.k[0] = std::numeric_limits<double>::quiet_NaN();
  EXPECT_THROW(hik_camera::cropCameraInfo(original, 1280, 720, 80, 180), std::invalid_argument);
}
