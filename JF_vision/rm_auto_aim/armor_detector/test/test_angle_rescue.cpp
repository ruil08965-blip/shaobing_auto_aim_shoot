// Copyright (C) FYT Vision Group. All rights reserved.
// Licensed under the Apache License, Version 2.0.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <opencv2/opencv.hpp>
#include <stdexcept>
#include <string>
#include <vector>

#include "armor_detector/armor_detector.hpp"
#include "rm_utils/url_resolver.hpp"

using namespace fyt;
using namespace fyt::auto_aim;

namespace
{
std::unique_ptr<NumberClassifier> rescueClassifier()
{
  return std::make_unique<NumberClassifier>(
    utils::URLResolver::getResolvedPath("package://armor_detector/model/lenet.onnx").string(),
    utils::URLResolver::getResolvedPath("package://armor_detector/model/label.txt").string(), 0.75,
    std::vector<std::string>{"negative"});
}

Detector rescueDetector(bool enabled)
{
  DigitParams params;
  // These legacy white-digit fixtures exercise the original 3-only profile.
  // The deployed LED 1/3 profile is covered by the LED detector regressions.
  params.allowed_numbers = {"3"};
  Detector result(params);
  result.classifier = rescueClassifier();
  result.angle_rescue_enabled = enabled;
  return result;
}

cv::Mat digitFixture(bool binary = false)
{
  auto image = cv::imread(
    utils::URLResolver::getResolvedPath("package://armor_detector/docs/digit_3.png").string());
  if (image.empty()) throw std::runtime_error("Missing digit-only fixture");
  cv::cvtColor(image, image, cv::COLOR_BGR2RGB);
  if (binary) {
    cv::cvtColor(image, image, cv::COLOR_RGB2GRAY);
    cv::threshold(image, image, 100, 255, cv::THRESH_BINARY);
    cv::cvtColor(image, image, cv::COLOR_GRAY2RGB);
  }
  cv::copyMakeBorder(image, image, 60, 60, 60, 60, cv::BORDER_CONSTANT, 0);
  return image;
}

cv::Mat shearedFixture()
{
  const auto source = digitFixture(true);
  cv::Mat image;
  // A real whole-glyph deformation, not a replacement shape or a score override.
  // Remove fixture padding in the translation so this is x'=x+100,y'=y-x+250.
  const cv::Matx23d shear(1, 0, 40, -1, 1, 250);
  cv::warpAffine(source, image, shear, {800, 900});
  return image;
}

void expectSameMat(const cv::Mat & actual, const cv::Mat & expected)
{
  ASSERT_EQ(actual.size(), expected.size());
  ASSERT_EQ(actual.type(), expected.type());
  if (!actual.empty()) {
    EXPECT_EQ(cv::norm(actual, expected, cv::NORM_INF), 0);
  }
}

void expectSameArmor(const Armor & actual, const Armor & expected)
{
  EXPECT_EQ(actual.number, expected.number);
  EXPECT_EQ(actual.classfication_result, expected.classfication_result);
  EXPECT_EQ(actual.confidence, expected.confidence);
  EXPECT_EQ(actual.corners, expected.corners);
  EXPECT_EQ(actual.center, expected.center);
  EXPECT_EQ(actual.quarter_turns_ccw, expected.quarter_turns_ccw);
  EXPECT_EQ(actual.type, expected.type);
  EXPECT_EQ(actual.pose_points_valid, expected.pose_points_valid);
  EXPECT_EQ(actual.registration_iou, expected.registration_iou);
  EXPECT_EQ(actual.registration_contour_error_px, expected.registration_contour_error_px);
  expectSameMat(actual.component_mask, expected.component_mask);
  expectSameMat(actual.number_img, expected.number_img);
}

void expectFreshNegative(const Armor & armor)
{
  EXPECT_EQ(armor.number, "negative");
  EXPECT_EQ(armor.confidence, 0);
  EXPECT_FALSE(armor.pose_points_valid);
  EXPECT_TRUE(armor.number_img.empty());
}

void expectOriginalEnvelope(const Armor & armor, const cv::Mat & original_mask)
{
  std::vector<cv::Point> pixels;
  cv::findNonZero(original_mask, pixels);
  ASSERT_FALSE(pixels.empty());
  const auto envelope = cv::minAreaRect(pixels);
  EXPECT_LT(cv::norm(armor.center - envelope.center), 0.001);
  cv::Point2f original[4];
  envelope.points(original);
  // A semantic orientation may cyclically reorder the measured rectangle. Its
  // coordinates and winding must remain those of the real original foreground.
  double closest = std::numeric_limits<double>::infinity();
  for (int shift = 0; shift < 4; ++shift) {
    double error = 0;
    for (int point = 0; point < 4; ++point)
      error = std::max(error, cv::norm(armor.corners[point] - original[(point + shift) % 4]));
    closest = std::min(closest, error);
  }
  EXPECT_LT(closest, 0.001);
  EXPECT_TRUE(cv::isContourConvex(armor.landmarks()));
  EXPECT_GT(cv::contourArea(armor.landmarks(), true), 0);
  expectSameMat(armor.component_mask, original_mask(cv::boundingRect(pixels)));
}
}  // namespace

TEST(AngleRescue, SuccessfulPrimaryResultsRemainIdenticalIncludingThreeDigitsAndEmptyFrames)
{
  auto baseline = rescueDetector(false);
  auto enabled = rescueDetector(true);
  auto digit = digitFixture();
  cv::resize(digit, digit, {}, 0.4, 0.4);
  for (const cv::Point & shift : {cv::Point(20, 20), cv::Point(350, 210)}) {
    cv::Mat image = cv::Mat::zeros(720, 1440, CV_8UC3);
    for (int index = 0; index < 3; ++index)
      digit.copyTo(image(cv::Rect(shift + cv::Point(230 * index, 0), digit.size())));
    const auto expected = baseline.detect(image);
    const auto actual = enabled.detect(image);
    ASSERT_EQ(expected.size(), 3U);
    ASSERT_EQ(actual.size(), expected.size());
    for (size_t index = 0; index < expected.size(); ++index)
      expectSameArmor(actual[index], expected[index]);
    expectSameMat(enabled.binary_img, baseline.binary_img);
    EXPECT_EQ(enabled.debug_armors, baseline.debug_armors);
    EXPECT_TRUE(enabled.detect(cv::Mat::zeros(image.size(), CV_8UC3)).empty());
    EXPECT_TRUE(enabled.numberImages().empty());
    EXPECT_EQ(enabled.debug_armors.foreground_components, 0U);
    EXPECT_EQ(enabled.debug_armors.classified_candidates, 0U);
    EXPECT_EQ(enabled.debug_armors.filtered_candidates, 0U);
    EXPECT_TRUE(enabled.debug_armors.data.empty());
    EXPECT_TRUE(enabled.detect({}).empty());
    EXPECT_TRUE(enabled.binary_img.empty());
  }
}

TEST(AngleRescue, RejectsOversizedBatchesAndOriginMismatchBeforeMutatingCandidates)
{
  auto classifier = rescueClassifier();
  Armor sentinel;
  sentinel.number = "unchanged";
  sentinel.confidence = 1;
  sentinel.pose_points_valid = true;
  for (const size_t count : {1U, 2U, 3U}) {
    std::vector<Armor> candidates(count, sentinel);
    const std::vector<cv::Point> origins(count == 3U ? count : count - 1);
    EXPECT_THROW(classifier->classifyRescueBatch(candidates, origins), std::invalid_argument);
    for (const auto & armor : candidates) expectSameArmor(armor, sentinel);
  }
  std::vector<Armor> empty;
  EXPECT_NO_THROW(classifier->classifyRescueBatch(empty, {}));
  EXPECT_TRUE(empty.empty());
}

TEST(AngleRescue, APrimarySuccessPreventsRescueOfOtherCandidatesInTheSameFrame)
{
  cv::Mat image = cv::Mat::zeros(900, 1200, CV_8UC3);
  const auto shear = shearedFixture();
  shear.copyTo(image(cv::Rect(0, 0, shear.cols, shear.rows)));
  const auto normal = digitFixture();
  normal.copyTo(image(cv::Rect(820, 120, normal.cols, normal.rows)));
  auto baseline = rescueDetector(false);
  const auto expected = baseline.detect(image);
  ASSERT_EQ(expected.size(), 1U);
  EXPECT_GT(expected[0].center.x, 800);
  auto enabled = rescueDetector(true);
  const auto actual = enabled.detect(image);
  ASSERT_EQ(actual.size(), expected.size());
  expectSameArmor(actual[0], expected[0]);
  EXPECT_EQ(enabled.debug_armors, baseline.debug_armors);
}

TEST(AngleRescue, InvalidMasksAndGeometryClearStaleResultsWithoutShiftingValidCandidate)
{
  auto d = rescueDetector(false);
  const auto measured = d.detect(digitFixture());
  ASSERT_EQ(measured.size(), 1U);
  std::vector<cv::Point> foreground;
  cv::findNonZero(d.binary_img, foreground);
  const auto origin = cv::boundingRect(foreground).tl();
  auto classifier = rescueClassifier();
  for (int invalid_case = 0; invalid_case < 3; ++invalid_case) {
    SCOPED_TRACE(invalid_case);
    std::vector<Armor> candidates(2, measured[0]);
    if (invalid_case == 0)
      candidates[0].component_mask.release();
    else if (invalid_case == 1)
      candidates[0].component_mask = cv::Mat::zeros(30, 30, CV_8UC3);
    else
      candidates[0].corners[0].x = std::numeric_limits<float>::quiet_NaN();
    classifier->classifyRescueBatch(candidates, {origin, origin});
    expectFreshNegative(candidates[0]);
    EXPECT_EQ(candidates[1].number, "3");
    EXPECT_GE(candidates[1].confidence, 0.75);
    EXPECT_FALSE(candidates[1].pose_points_valid);
    EXPECT_FALSE(candidates[1].number_img.empty());
  }
}

TEST(AngleRescue, RecoversShearedDigitInFirstFrameWithOriginalEnvelopeAndRoiCoordinates)
{
  const auto image = shearedFixture();
  auto baseline = rescueDetector(false);
  ASSERT_TRUE(baseline.detect(image).empty());
  auto enabled = rescueDetector(true);
  const auto original_mask = enabled.preprocessImage(image);
  // A fresh detector must finish this rescue on its first call. The second
  // region also checks that classification-local coordinates do not leak out.
  for (const auto & region : {cv::Rect(), cv::Rect(50, 50, 700, 750)}) {
    auto fresh = rescueDetector(true);
    const auto found = fresh.detect(image, region);
    ASSERT_EQ(found.size(), 1U);
    EXPECT_EQ(found[0].number, "3");
    EXPECT_GE(found[0].confidence, 0.75);
    EXPECT_TRUE(found[0].pose_points_valid);
    expectOriginalEnvelope(found[0], original_mask);
    EXPECT_TRUE(fresh.detect(cv::Mat::zeros(image.size(), CV_8UC3)).empty());
    EXPECT_TRUE(fresh.numberImages().empty());
    EXPECT_EQ(fresh.debug_armors.filtered_candidates, 0U);
  }
}

TEST(AngleRescue, RecoversNearbyBrokenDigitUsingOnlyOriginalForegroundPixels)
{
  auto image = digitFixture(true);
  // Five absent rows split the photographed glyph into two real components;
  // the normal 3x3 close cannot bridge them.
  image(cv::Rect(0, 238, image.cols, 5)).setTo(0);
  auto baseline = rescueDetector(false);
  const auto mask = baseline.preprocessImage(image);
  cv::Mat labels;
  ASSERT_EQ(cv::connectedComponents(mask, labels), 3);
  ASSERT_TRUE(baseline.detect(image).empty());
  auto enabled = rescueDetector(true);
  const auto found = enabled.detect(image);
  ASSERT_EQ(found.size(), 1U);
  EXPECT_EQ(found[0].number, "3");
  EXPECT_GE(found[0].confidence, 0.75);
  EXPECT_TRUE(found[0].pose_points_valid);
  expectOriginalEnvelope(found[0], mask);
  EXPECT_EQ(cv::countNonZero(found[0].component_mask), cv::countNonZero(mask));
}

TEST(AngleRescue, ThreeFailedCandidatesRescueAtMostTwoWithoutWaitingForAnotherFrame)
{
  const auto shear = shearedFixture();
  cv::Mat image = cv::Mat::zeros(shear.rows, 3 * shear.cols, CV_8UC3);
  for (int index = 0; index < 3; ++index)
    shear.copyTo(image(cv::Rect(index * shear.cols, 0, shear.cols, shear.rows)));
  auto baseline = rescueDetector(false);
  ASSERT_TRUE(baseline.detect(image).empty());
  auto enabled = rescueDetector(true);
  const auto found = enabled.detect(image);
  ASSERT_EQ(found.size(), 2U);
  EXPECT_EQ(enabled.debug_armors.foreground_components, 3U);
  for (const auto & armor : found) {
    EXPECT_EQ(armor.number, "3");
    EXPECT_GE(armor.confidence, 0.75);
    EXPECT_TRUE(armor.pose_points_valid);
  }
  EXPECT_TRUE(enabled.detect(cv::Mat::zeros(image.size(), CV_8UC3)).empty());
  EXPECT_TRUE(enabled.numberImages().empty());
}

TEST(AngleRescue, DistantBarsAndDisconnectedNoiseDoNotBecomeAnAcceptedDigit)
{
  auto enabled = rescueDetector(true);
  cv::Mat image = cv::Mat::zeros(400, 600, CV_8UC3);
  for (int x : {60, 240, 420}) cv::rectangle(image, cv::Rect(x, 100, 12, 120), {255, 255, 255}, -1);
  for (const cv::Point & point : {cv::Point(100, 300), cv::Point(300, 300)})
    cv::rectangle(image, cv::Rect(point, cv::Size(5, 5)), {255, 255, 255}, -1);
  EXPECT_TRUE(enabled.detect(image).empty());
  EXPECT_EQ(enabled.debug_armors.filtered_candidates, 0U);
}

TEST(AngleRescue, MergedFragmentsStillRespectCoarseSizeAreaAndAspectLimits)
{
  auto image = digitFixture(true);
  image(cv::Rect(0, 238, image.cols, 5)).setTo(0);
  for (int limit = 0; limit < 3; ++limit) {
    SCOPED_TRACE(limit);
    auto enabled = rescueDetector(true);
    if (limit == 0) {
      enabled.digit_params.min_side = 400;
    } else if (limit == 1) {
      cv::Mat labels, stats, centers;
      const auto mask = enabled.preprocessImage(image);
      ASSERT_EQ(cv::connectedComponentsWithStats(mask, labels, stats, centers), 3);
      const int first = stats.at<int>(1, 4), second = stats.at<int>(2, 4);
      enabled.digit_params.max_area_fraction =
        (std::max(first, second) + first + second) / (2.0 * mask.total());
    } else {
      enabled.digit_params.max_aspect_ratio = 1.2;
    }
    EXPECT_TRUE(enabled.detect(image).empty());
    EXPECT_EQ(enabled.debug_armors.filtered_candidates, 0U);
  }
}
