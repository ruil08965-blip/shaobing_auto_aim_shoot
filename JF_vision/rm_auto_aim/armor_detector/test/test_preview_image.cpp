// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include <gtest/gtest.h>

#include <limits>

#include "armor_detector/preview_image.hpp"
#include "armor_detector/preview_overlay.hpp"
using namespace fyt::auto_aim;

TEST(PreviewImage, PreservesWholeNativeFrameIn720pCanvas)
{
  cv::Mat original(1080, 1440, CV_8UC3, cv::Scalar(40, 80, 120));
  const auto preview = letterboxPreview(original, {1280, 720});
  ASSERT_EQ(preview.size(), cv::Size(1280, 720));
  EXPECT_EQ(cv::countNonZero(preview.colRange(0, 160).reshape(1)), 0);
  EXPECT_EQ(cv::countNonZero(preview.colRange(1120, 1280).reshape(1)), 0);
  EXPECT_EQ(preview.at<cv::Vec3b>(0, 160), cv::Vec3b(40, 80, 120));
  EXPECT_EQ(preview.at<cv::Vec3b>(719, 1119), cv::Vec3b(40, 80, 120));
  EXPECT_EQ(original.size(), cv::Size(1440, 1080));
  EXPECT_EQ(original.at<cv::Vec3b>(0, 0), cv::Vec3b(40, 80, 120));
}
TEST(PreviewImage, PreservesPortraitAspectAndRejectsInvalidOutput)
{
  cv::Mat image(600, 300, CV_8UC1, cv::Scalar(255));
  const auto preview = letterboxPreview(image, {1280, 720});
  ASSERT_EQ(preview.size(), cv::Size(1280, 720));
  EXPECT_EQ(cv::countNonZero(preview), 360 * 720);
  EXPECT_EQ(preview.at<unsigned char>(0, 459), 0);
  EXPECT_EQ(preview.at<unsigned char>(0, 460), 255);
  EXPECT_EQ(preview.at<unsigned char>(719, 819), 255);
  EXPECT_EQ(preview.at<unsigned char>(719, 820), 0);
  EXPECT_THROW(letterboxPreview(image, {0, 720}), std::invalid_argument);
  EXPECT_TRUE(letterboxPreview({}, {1280, 720}).empty());
}
TEST(PreviewOverlay, MapsPixelCentersAndUsesRoundedContentDimensions)
{
  const PreviewTransform native({1440, 1080}, {1280, 720});
  EXPECT_EQ(native.content, cv::Size(960, 720));
  EXPECT_EQ(native.offset, cv::Point(160, 0));
  EXPECT_LT(cv::norm(native.map({719.5f, 539.5f}) - cv::Point2f(639.5f, 359.5f)), 1e-4);
  EXPECT_NEAR(native.map({0, 0}).x, 160 + 1.0 / 3 - 0.5, 1e-4);
  const PreviewTransform odd({301, 599}, {1280, 720});
  const auto middle = odd.map({150, 299});
  EXPECT_NEAR(middle.x, odd.offset.x + (odd.content.width - 1) / 2.0, 1e-4);
  EXPECT_NEAR(middle.y, odd.offset.y + (odd.content.height - 1) / 2.0, 1e-4);
  EXPECT_THROW(PreviewTransform({0, 1080}, {1280, 720}), std::invalid_argument);
}
TEST(PreviewOverlay, FractionalMotionChangesPixelsWithoutMutatingMeasurements)
{
  Armor armor;
  armor.corners = {{{300, 600}, {300, 300}, {450, 300}, {450, 600}}};
  armor.center = {375, 450};
  armor.number = "3";
  armor.classfication_result = "3:99.0%";
  const auto before = armor;
  const PreviewTransform transform({1440, 1080}, {1280, 720});
  cv::Mat first = cv::Mat::zeros(720, 1280, CV_8UC3), second = first.clone();
  drawPreviewResults(first, {armor}, transform);
  for (auto & point : armor.corners) point.x += 0.25f;
  armor.center.x += 0.25f;
  drawPreviewResults(second, {armor}, transform);
  // Both positions used to round to the same original-pixel endpoints.
  EXPECT_GT(cv::norm(first, second, cv::NORM_L1), 0);
  EXPECT_EQ(before.corners[0], cv::Point2f(300, 600));
  EXPECT_EQ(armor.corners[0], cv::Point2f(300.25f, 600));
  EXPECT_EQ(armor.center, cv::Point2f(375.25f, 450));
  EXPECT_EQ(armor.number, "3");
  // Original x300 maps near x360; the source-coordinate x300 must stay empty.
  EXPECT_EQ(cv::countNonZero(first.colRange(290, 310).reshape(1)), 0);
  EXPECT_GT(cv::countNonZero(first.colRange(350, 370).reshape(1)), 0);
}
TEST(PreviewOverlay, NewFrameHasNoOldBoxOrHistoryAndPreservesSemanticOrder)
{
  const PreviewTransform transform({1440, 1080}, {1280, 720});
  Armor moving;
  moving.corners = {{{200, 400}, {200, 200}, {300, 200}, {300, 400}}};
  moving.center = {250, 300};
  cv::Mat first = cv::Mat::zeros(720, 1280, CV_8UC3);
  drawPreviewResults(first, {moving}, transform);
  const auto original = moving.corners;
  for (auto & point : moving.corners) point.x += 600;
  moving.center.x += 600;
  cv::Mat next = cv::Mat::zeros(720, 1280, CV_8UC3);
  drawPreviewResults(next, {moving}, transform);
  EXPECT_EQ(cv::countNonZero(next.colRange(200, 500).reshape(1)), 0);
  EXPECT_GT(cv::countNonZero(next.colRange(650, 900).reshape(1)), 0);
  for (size_t i = 0; i < original.size(); ++i)
    EXPECT_EQ(moving.corners[i], original[i] + cv::Point2f(600, 0));
  cv::Mat empty = cv::Mat::zeros(720, 1280, CV_8UC3);
  drawPreviewResults(empty, {}, transform);
  EXPECT_EQ(cv::countNonZero(empty.reshape(1)), 0);
}

TEST(PreviewOverlay, StableVisibleEdgesReduceWidthJitter)
{
  cv::Mat background(180, 240, CV_8UC3, cv::Scalar::all(24));
  cv::rectangle(background, {76, 51, 44, 66}, cv::Scalar::all(224), cv::FILLED);
  Armor narrow;
  narrow.corners = {{{77, 116}, {77, 51}, {118, 51}, {118, 116}}};
  narrow.center = {97.5f, 83.5f};
  Armor wide = narrow;
  wide.corners = {{{75, 116}, {75, 51}, {120, 51}, {120, 116}}};
  const std::vector<Armor> narrow_observations{narrow};
  const std::vector<Armor> wide_observations{wide};
  const PreviewTransform transform(background.size(), background.size());
  auto first = background.clone(), second = background.clone();

  drawPreviewResults(first, narrow_observations, transform);
  drawPreviewResults(second, wide_observations, transform);

  EXPECT_GT(cv::norm(first, background, cv::NORM_INF), 0);
  EXPECT_EQ(cv::norm(first, second, cv::NORM_INF), 0);
  EXPECT_EQ(narrow_observations.front().corners, narrow.corners);
  EXPECT_EQ(wide_observations.front().corners, wide.corners);
}

TEST(PreviewOverlay, BlurryEdgesKeepTheCurrentMeasuredBox)
{
  cv::Mat background(180, 240, CV_8UC3, cv::Scalar::all(24));
  cv::rectangle(background, {76, 51, 44, 66}, cv::Scalar::all(224), cv::FILLED);
  cv::GaussianBlur(background, background, {}, 3.0);
  Armor narrow;
  narrow.corners = {{{77, 116}, {77, 51}, {118, 51}, {118, 116}}};
  narrow.center = {97.5f, 83.5f};
  Armor wide = narrow;
  wide.corners = {{{75, 116}, {75, 51}, {120, 51}, {120, 116}}};
  const PreviewTransform transform(background.size(), background.size());
  auto first = background.clone(), second = background.clone();

  drawPreviewResults(first, {narrow}, transform);
  drawPreviewResults(second, {wide}, transform);

  // Inspect the green edge away from the corner dots and labels.
  EXPECT_GT(first.at<cv::Vec3b>(100, 77)[1], first.at<cv::Vec3b>(100, 75)[1]);
  EXPECT_GT(second.at<cv::Vec3b>(100, 75)[1], second.at<cv::Vec3b>(100, 77)[1]);
}

TEST(PreviewOverlay, RejectsMismatchedFrameIdentityWithoutWaiting)
{
  std_msgs::msg::Header image, measured;
  image.frame_id = measured.frame_id = "camera_optical_frame";
  image.stamp.sec = measured.stamp.sec = 10;
  image.stamp.nanosec = measured.stamp.nanosec = 20;
  EXPECT_TRUE(samePreviewFrame(image, measured));
  measured.stamp.nanosec = 21;
  EXPECT_FALSE(samePreviewFrame(image, measured));
  measured.stamp = image.stamp;
  measured.frame_id = "another_camera";
  EXPECT_FALSE(samePreviewFrame(image, measured));
}
TEST(PreviewRate, LimitsSixtyHzSourceToThirtyWithoutDrift)
{
  PreviewRateLimiter limiter;
  int published = 0;
  for (int frame = 0; frame < 120; ++frame) {
    const double now = 10.0 + frame / 60.0;
    published += limiter.ready(now, 30);
    EXPECT_FALSE(limiter.ready(now, 30));
  }
  EXPECT_EQ(published, 60);
}
TEST(PreviewRate, HandlesClockResetAndInvalidTimes)
{
  PreviewRateLimiter limiter;
  EXPECT_TRUE(limiter.ready(10, 30));
  EXPECT_FALSE(limiter.ready(10.01, 30));
  EXPECT_TRUE(limiter.ready(5, 30));
  EXPECT_FALSE(limiter.ready(std::numeric_limits<double>::quiet_NaN(), 30));
  EXPECT_TRUE(limiter.ready(5.04, 30));
  EXPECT_THROW(limiter.ready(6, 0), std::invalid_argument);
}
