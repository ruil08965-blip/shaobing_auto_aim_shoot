// Copyright (C) FYT Vision Group. All rights reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <limits>
#include <opencv2/opencv.hpp>

#include "armor_detector/armor_detector.hpp"
#include "rm_utils/url_resolver.hpp"
using namespace fyt;
using namespace fyt::auto_aim;
namespace
{
std::unique_ptr<NumberClassifier> makeClassifier(
  const std::vector<std::string> & ignored = {"negative"})
{
  return std::make_unique<NumberClassifier>(
    utils::URLResolver::getResolvedPath("package://armor_detector/model/lenet.onnx").string(),
    utils::URLResolver::getResolvedPath("package://armor_detector/model/label.txt").string(), 0.7,
    ignored);
}
Detector detector()
{
  Detector result;
  result.classifier = makeClassifier();
  return result;
}
cv::Mat fixture()
{
  auto image = cv::imread(
    utils::URLResolver::getResolvedPath("package://armor_detector/docs/digit_3.png").string());
  if (image.empty()) throw std::runtime_error("Missing digit-only fixture");
  cv::cvtColor(image, image, cv::COLOR_BGR2RGB);
  cv::copyMakeBorder(image, image, 60, 60, 60, 60, cv::BORDER_CONSTANT, 0);
  return image;
}
Armor classifiedArmor(const std::string & number, float confidence)
{
  Armor armor;
  armor.number = number;
  armor.confidence = confidence;
  return armor;
}
}  // namespace
TEST(DigitDetector, FindsPhotoDigitWithoutAnyPairOfLights)
{
  auto d = detector();
  const auto armors = d.detect(fixture());
  ASSERT_EQ(armors.size(), 1U);
  EXPECT_EQ(armors[0].number, "3");
  EXPECT_EQ(armors[0].landmarks().size(), 4U);
  EXPECT_GT(armors[0].confidence, 0.9);
  // The envelope route must produce fresh usable points without a template.
  EXPECT_TRUE(armors[0].pose_points_valid);
}
TEST(DigitCandidateFilter, RejectsUnlistedLabelsSolidBlobsAndThinReflections)
{
  DigitParams params;
  Armor armor;
  armor.number = "3";
  armor.component_mask = cv::Mat::zeros(100, 60, CV_8UC1);
  cv::rectangle(armor.component_mask, {10, 10, 30, 70}, 255, -1);
  armor.setEnvelope(cv::RotatedRect({100, 100}, {60, 100}, 0), 0);
  ASSERT_TRUE(params.acceptsCandidate(armor));
  armor.number = "2";
  EXPECT_FALSE(params.acceptsCandidate(armor));
  params.allowed_numbers = {"2"};
  EXPECT_TRUE(params.acceptsCandidate(armor));
  armor.component_mask.setTo(255);
  EXPECT_FALSE(params.acceptsCandidate(armor));
  armor.component_mask.setTo(0);
  cv::rectangle(armor.component_mask, {10, 10, 2, 70}, 255, -1);
  EXPECT_FALSE(params.acceptsCandidate(armor));
}
TEST(DigitCandidateFilter, NarrowOneKeepsItsOwnAspectLimitWithoutRelaxingThree)
{
  DigitParams params;
  Armor armor;
  armor.number = "1";
  armor.component_mask = cv::Mat::zeros(100, 20, CV_8UC1);
  cv::rectangle(armor.component_mask, {5, 5, 8, 85}, 255, -1);
  armor.setEnvelope(cv::RotatedRect({100, 100}, {19.8f, 100}, 0), 0);
  EXPECT_TRUE(params.acceptsCandidate(armor));
  armor.number = "3";
  EXPECT_FALSE(params.acceptsCandidate(armor));
  armor.number = "1";
  armor.setEnvelope(cv::RotatedRect({100, 100}, {13.0f, 100}, 0), 0);
  EXPECT_FALSE(params.acceptsCandidate(armor));
}

TEST(DigitCandidateFilter, WiderSevenKeepsItsOwnAspectLimitWithoutRelaxingOneOrThree)
{
  DigitParams params;
  Armor armor;
  armor.component_mask = cv::Mat::zeros(100, 200, CV_8UC1);
  cv::rectangle(armor.component_mask, {10, 10, 170, 30}, 255, -1);
  armor.setEnvelope(cv::RotatedRect({100, 100}, {200, 100}, 0), 0);
  armor.number = "7";
  EXPECT_TRUE(params.acceptsCandidate(armor));
  for (const auto & id : {"1", "3"}) {
    armor.number = id;
    EXPECT_FALSE(params.acceptsCandidate(armor));
  }
  armor.number = "7";
  armor.setEnvelope(cv::RotatedRect({100, 100}, {241, 100}, 0), 0);
  EXPECT_FALSE(params.acceptsCandidate(armor));
  params.max_number_7_aspect_ratio = std::numeric_limits<double>::quiet_NaN();
  EXPECT_THROW(params.validate(), std::invalid_argument);
}

TEST(DigitCandidateFilter, UsesUprightAspectAndRejectsInvalidThresholds)
{
  DigitParams params;
  params.max_number_aspect_ratio = 1.10;
  Armor armor;
  armor.number = "3";
  armor.component_mask = cv::Mat::zeros(60, 100, CV_8UC1);
  cv::rectangle(armor.component_mask, {10, 10, 70, 30}, 255, -1);
  armor.setEnvelope(cv::RotatedRect({100, 100}, {100, 60}, 0), 1);
  EXPECT_TRUE(params.acceptsCandidate(armor));
  armor.setEnvelope(cv::RotatedRect({100, 100}, {100, 60}, 0), 0);
  EXPECT_FALSE(params.acceptsCandidate(armor));
  params.min_fill_ratio = 0.95;
  EXPECT_THROW(params.validate(), std::invalid_argument);
  params.min_fill_ratio = 0.15;
  params.allowed_numbers.clear();
  EXPECT_THROW(params.validate(), std::invalid_argument);
}
TEST(DigitCandidateFilter, AllowsPitchCompressionWhileRetainingAspectLimits)
{
  using Reason = rm_interfaces::msg::DebugArmor;
  DigitParams params;
  Armor armor;
  armor.number = "3";
  armor.component_mask = cv::Mat::zeros(100, 150, CV_8UC1);
  cv::rectangle(armor.component_mask, {20, 20, 80, 50}, 255, -1);
  armor.setEnvelope(cv::RotatedRect({100, 100}, {150, 100}, 0), 0);
  const auto pitched = params.evaluateCandidate(armor);
  EXPECT_TRUE(pitched.accepted());
  EXPECT_NEAR(pitched.aspect_ratio, 1.5, 1e-6);
  EXPECT_NEAR(pitched.fill_ratio, 4000.0 / 15000, 1e-6);
  params.max_number_aspect_ratio = 1.10;
  EXPECT_EQ(params.evaluateCandidate(armor).rejection_reason, Reason::ASPECT_TOO_LARGE);
  params.max_number_aspect_ratio = 1.88;
  armor.setEnvelope(cv::RotatedRect({100, 100}, {190, 100}, 0), 0);
  EXPECT_EQ(params.evaluateCandidate(armor).rejection_reason, Reason::ASPECT_TOO_LARGE);
  armor.setEnvelope(cv::RotatedRect({100, 100}, {19, 100}, 0), 0);
  EXPECT_EQ(params.evaluateCandidate(armor).rejection_reason, Reason::ASPECT_TOO_SMALL);
}
TEST(DigitDetector, ReportsClassificationAndAspectRejectionSeparatelyAndResetsCounters)
{
  using Reason = rm_interfaces::msg::DebugArmor;
  auto d = detector();
  d.classifier->threshold = 0.85;
  d.digit_params.max_number_aspect_ratio = 0.3;
  EXPECT_TRUE(d.detect(fixture()).empty());
  ASSERT_EQ(d.debug_armors.data.size(), 1U);
  EXPECT_EQ(d.debug_armors.classified_candidates, 1U);
  EXPECT_EQ(d.debug_armors.filtered_candidates, 0U);
  EXPECT_EQ(d.debug_armors.data[0].rejection_reason, Reason::ASPECT_TOO_LARGE);
  EXPECT_GT(d.debug_armors.data[0].aspect_ratio, 0.3);
  // Force a score failure independently of geometry; production validates 0..1.
  d.classifier->threshold = 1.01;
  EXPECT_TRUE(d.detect(fixture()).empty());
  ASSERT_EQ(d.debug_armors.data.size(), 1U);
  EXPECT_EQ(d.debug_armors.classified_candidates, 0U);
  EXPECT_EQ(d.debug_armors.data[0].rejection_reason, Reason::LOW_CONFIDENCE);
  d.classifier->threshold = 0.85;
  d.digit_params.max_number_aspect_ratio = 1.88;
  EXPECT_EQ(d.detect(fixture()).size(), 1U);
  EXPECT_EQ(d.debug_armors.filtered_candidates, 1U);
  EXPECT_TRUE(d.detect(cv::Mat::zeros(500, 500, CV_8UC3)).empty());
  EXPECT_EQ(d.debug_armors.foreground_components, 0U);
  EXPECT_EQ(d.debug_armors.classified_candidates, 0U);
  EXPECT_EQ(d.debug_armors.filtered_candidates, 0U);
  EXPECT_TRUE(d.debug_armors.data.empty());
}
TEST(DigitDetector, CountsCoarseRejectionsWithoutCreatingNoiseCandidateRecords)
{
  auto d = detector();
  cv::Mat image = cv::Mat::zeros(400, 500, CV_8UC3);
  cv::rectangle(image, {20, 20, 5, 5}, {255, 255, 255}, -1);
  cv::rectangle(image, {50, 20, 4, 100}, {255, 255, 255}, -1);
  cv::rectangle(image, {0, 180, 30, 50}, {255, 255, 255}, -1);
  cv::rectangle(image, {150, 20, 100, 12}, {255, 255, 255}, -1);
  EXPECT_TRUE(d.detect(image).empty());
  EXPECT_EQ(d.debug_armors.foreground_components, 4U);
  EXPECT_EQ(d.debug_armors.rejected_small_area, 1U);
  EXPECT_EQ(d.debug_armors.rejected_short_side, 1U);
  EXPECT_EQ(d.debug_armors.rejected_boundary, 1U);
  EXPECT_EQ(d.debug_armors.rejected_axis_aspect, 1U);
  EXPECT_TRUE(d.debug_armors.data.empty());
}
TEST(DigitDetector, AllQuarterTurnsKeepOriginalPixelCoordinatesAndUprightIds)
{
  for (int turns = 0; turns < 4; ++turns) {
    auto image = fixture();
    if (turns)
      cv::rotate(
        image, image,
        turns == 1   ? cv::ROTATE_90_COUNTERCLOCKWISE
        : turns == 2 ? cv::ROTATE_180
                     : cv::ROTATE_90_CLOCKWISE);
    auto d = detector();
    const auto armors = d.detect(image);
    ASSERT_EQ(armors.size(), 1U);
    EXPECT_EQ(armors[0].number, "3");
    EXPECT_EQ(armors[0].quarter_turns_ccw, (4 - turns) % 4);
    EXPECT_TRUE(armors[0].pose_points_valid);
    EXPECT_TRUE(cv::isContourConvex(armors[0].landmarks()));
    for (const auto & p : armors[0].corners) {
      EXPECT_GE(p.x, 0);
      EXPECT_LT(p.x, image.cols);
      EXPECT_GE(p.y, 0);
      EXPECT_LT(p.y, image.rows);
    }
  }
}
TEST(DigitDetector, DeskewRecognizesTiltAndKeepsSemanticCornersAcrossRoiAndQuarterBoundaries)
{
  auto d = detector();
  d.classifier->threshold = 0.85;
  const auto source = fixture();
  const auto original = d.detect(source);
  ASSERT_EQ(original.size(), 1U);
  for (double angle : {-15.0, -5.0, 5.0, 15.0, 44.0, 46.0, 100.0, 190.0}) {
    SCOPED_TRACE(angle);
    const cv::Point2f center(source.cols / 2.0f, source.rows / 2.0f);
    auto rotation = cv::getRotationMatrix2D(center, angle, 1.0);
    rotation.at<double>(0, 2) += 400 - center.x;
    rotation.at<double>(1, 2) += 400 - center.y;
    cv::Mat image;
    cv::warpAffine(source, image, rotation, {800, 800});
    std::vector<cv::Point2f> expected;
    cv::transform(original[0].landmarks(), expected, rotation);
    for (const auto & region : {cv::Rect(), cv::Rect(50, 50, 700, 700)}) {
      const auto found = d.detect(image, region);
      ASSERT_EQ(found.size(), 1U);
      EXPECT_EQ(found[0].number, "3");
      EXPECT_GE(found[0].confidence, 0.85);
      EXPECT_TRUE(found[0].pose_points_valid);
      for (int i = 0; i < 4; ++i) EXPECT_LT(cv::norm(found[0].corners[i] - expected[i]), 3.0);
    }
  }
}
TEST(DigitClassification, BatchedCompatibilityModeMatchesSerialNetworkScores)
{
  auto d = detector();
  const auto image = fixture();
  const auto observations = d.detect(image);
  ASSERT_EQ(observations.size(), 1U);
  Armor candidate = observations[0];
  d.classifier->deskew_enabled = false;
  d.classifier->classify(candidate);
  auto net = cv::dnn::readNetFromONNX(
    utils::URLResolver::getResolvedPath("package://armor_detector/model/lenet.onnx").string());
  std::ifstream labels(
    utils::URLResolver::getResolvedPath("package://armor_detector/model/label.txt").string());
  std::vector<std::string> names;
  for (std::string line; std::getline(labels, line);) names.push_back(line);
  double best_score = 0;
  std::string best_label;
  int best_turn = 0;
  for (int turn = 0; turn < 4; ++turn) {
    cv::Mat upright, normalized;
    if (turn == 0)
      upright = candidate.component_mask;
    else
      cv::rotate(
        candidate.component_mask, upright,
        turn == 1   ? cv::ROTATE_90_COUNTERCLOCKWISE
        : turn == 2 ? cv::ROTATE_180
                    : cv::ROTATE_90_CLOCKWISE);
    cv::resize(upright, normalized, {20, 28});
    cv::copyMakeBorder(normalized, normalized, 0, 0, 4, 4, cv::BORDER_CONSTANT, 0);
    net.setInput(cv::dnn::blobFromImage(normalized, 1.0 / 255));
    const auto scores = net.forward();
    double score;
    cv::Point id;
    cv::minMaxLoc(scores.reshape(1, 1), nullptr, &score, nullptr, &id);
    if (names[id.x] != "negative" && names[id.x] != "base" && score > best_score) {
      best_score = score;
      best_label = names[id.x];
      best_turn = turn;
    }
  }
  EXPECT_EQ(candidate.number, best_label);
  EXPECT_EQ(candidate.quarter_turns_ccw, best_turn);
  EXPECT_NEAR(candidate.confidence, best_score, 1e-5);
}
TEST(DigitClassification, InvalidDeskewInputClearsPreviousClassification)
{
  auto classifier = makeClassifier();
  Armor candidate;
  candidate.component_mask = cv::Mat::ones(30, 30, CV_8UC1) * 255;
  candidate.number = "3";
  candidate.confidence = 1;
  candidate.pose_points_valid = true;
  candidate.number_img = candidate.component_mask.clone();
  classifier->classify(candidate);
  EXPECT_EQ(candidate.number, "negative");
  EXPECT_EQ(candidate.confidence, 0);
  EXPECT_FALSE(candidate.pose_points_valid);
  EXPECT_TRUE(candidate.number_img.empty());
}
TEST(DigitClassification, SameFrameBatchMatchesSingleCandidateWithRemaindersAndRoiOrigins)
{
  auto d = detector();
  std::vector<Armor> candidates;
  std::vector<cv::Point> origins;
  for (int i = 0; i < 7; ++i) {
    auto image = fixture();
    if (i % 4)
      cv::rotate(
        image, image,
        i % 4 == 1   ? cv::ROTATE_90_COUNTERCLOCKWISE
        : i % 4 == 2 ? cv::ROTATE_180
                     : cv::ROTATE_90_CLOCKWISE);
    const auto measured = d.detect(image);
    ASSERT_EQ(measured.size(), 1U);
    auto armor = measured[0];
    const cv::Point shift(113 * i, 37 * i);
    for (auto & p : armor.corners) p += cv::Point2f(shift);
    armor.center += cv::Point2f(shift);
    std::vector<cv::Point> foreground;
    cv::findNonZero(d.binary_img, foreground);
    origins.push_back(cv::boundingRect(foreground).tl() + shift);
    candidates.push_back(std::move(armor));
  }
  const auto model =
    utils::URLResolver::getResolvedPath("package://armor_detector/model/lenet.onnx");
  const auto labels =
    utils::URLResolver::getResolvedPath("package://armor_detector/model/label.txt");
  for (const bool deskew : {true, false}) {
    auto reference = candidates;
    auto serial = makeClassifier();
    serial->deskew_enabled = deskew;
    for (size_t i = 0; i < reference.size(); ++i) serial->classify(reference[i], origins[i]);
    for (const size_t limit : {1U, 2U, 3U}) {
      NumberClassifier batched(model.string(), labels.string(), 0.7, {"negative"}, limit);
      batched.deskew_enabled = deskew;
      auto actual = candidates;
      batched.classifyBatch(actual, origins);
      ASSERT_EQ(actual.size(), reference.size());
      for (size_t i = 0; i < actual.size(); ++i) {
        SCOPED_TRACE(std::to_string(limit) + "/" + std::to_string(i));
        EXPECT_EQ(actual[i].number, reference[i].number);
        EXPECT_NEAR(actual[i].confidence, reference[i].confidence, 1e-5);
        EXPECT_EQ(actual[i].quarter_turns_ccw, reference[i].quarter_turns_ccw);
        EXPECT_EQ(actual[i].corners, reference[i].corners);
        EXPECT_EQ(actual[i].center, reference[i].center);
        EXPECT_FALSE(actual[i].pose_points_valid);
        EXPECT_EQ(cv::norm(actual[i].number_img, reference[i].number_img, cv::NORM_INF), 0);
      }
    }
  }
}
TEST(DigitClassification, InvalidBatchEntriesDoNotShiftOtherCandidatesOrKeepOldResults)
{
  auto d = detector();
  const auto measured = d.detect(fixture());
  ASSERT_EQ(measured.size(), 1U);
  std::vector<cv::Point> foreground;
  cv::findNonZero(d.binary_img, foreground);
  const auto origin = cv::boundingRect(foreground).tl();
  std::vector<Armor> candidates(7, measured[0]);
  candidates[0].component_mask.release();
  candidates[2].corners[0].x = std::numeric_limits<float>::quiet_NaN();
  candidates[4].component_mask = cv::Mat::zeros(10, 10, CV_8UC3);
  candidates[6].component_mask.release();
  const auto reference = candidates[1];
  d.classifier->classifyBatch(candidates, std::vector<cv::Point>(7, origin));
  for (size_t i = 0; i < candidates.size(); ++i) {
    EXPECT_FALSE(candidates[i].pose_points_valid);
    if (i % 2 == 0) {
      EXPECT_EQ(candidates[i].number, "negative");
      EXPECT_EQ(candidates[i].confidence, 0);
      EXPECT_TRUE(candidates[i].number_img.empty());
    } else {
      EXPECT_EQ(candidates[i].number, "3");
      EXPECT_NEAR(candidates[i].confidence, reference.confidence, 1e-5);
      EXPECT_EQ(candidates[i].corners, reference.corners);
    }
  }
  // A one-candidate remainder completes on this call, with no second frame.
  candidates = {measured[0]};
  d.classifier->classifyBatch(candidates, {origin});
  EXPECT_EQ(candidates[0].number, "3");
  candidates.clear();
  d.classifier->classifyBatch(candidates, {});
  EXPECT_TRUE(candidates.empty());
}
TEST(DigitClassification, ValidatesBatchLimitsAndOriginsBeforeMutatingCandidates)
{
  const auto model =
    utils::URLResolver::getResolvedPath("package://armor_detector/model/lenet.onnx");
  const auto labels =
    utils::URLResolver::getResolvedPath("package://armor_detector/model/label.txt");
  for (const size_t limit : {0U, 4U})
    EXPECT_THROW(
      NumberClassifier(model.string(), labels.string(), 0.7, {"negative"}, limit),
      std::invalid_argument);
  auto classifier = makeClassifier();
  std::vector<Armor> candidates(1, classifiedArmor("unchanged", 1));
  EXPECT_THROW(classifier->classifyBatch(candidates, {}), std::invalid_argument);
  EXPECT_EQ(candidates[0].number, "unchanged");
  EXPECT_EQ(candidates[0].confidence, 1);
}
TEST(DigitDetector, ThreeMovingDigitsUseOnlyCurrentFrameCornersAndClearOnEmptyFrame)
{
  auto d = detector();
  auto digit = fixture();
  cv::resize(digit, digit, {}, 0.4, 0.4);
  const auto local = d.detect(digit);
  ASSERT_EQ(local.size(), 1U);
  for (const cv::Point & shift : {cv::Point(20, 20), cv::Point(350, 210)}) {
    cv::Mat image = cv::Mat::zeros(720, 1440, CV_8UC3);
    for (int i = 0; i < 3; ++i)
      digit.copyTo(image(cv::Rect(shift + cv::Point(230 * i, 0), digit.size())));
    auto found = d.detect(image);
    ASSERT_EQ(found.size(), 3U);
    std::sort(found.begin(), found.end(), [](const Armor & a, const Armor & b) {
      return a.center.x < b.center.x;
    });
    for (int i = 0; i < 3; ++i) {
      ASSERT_TRUE(found[i].pose_points_valid);
      for (int p = 0; p < 4; ++p)
        EXPECT_LT(
          cv::norm(
            found[i].corners[p] - local[0].corners[p] - cv::Point2f(shift + cv::Point(230 * i, 0))),
          0.01);
    }
    EXPECT_TRUE(d.detect(cv::Mat::zeros(image.size(), CV_8UC3)).empty());
  }
}
TEST(DigitDetector, AddingBlueStreaksDoesNotChangeDigitCorners)
{
  auto d = detector();
  auto image = fixture();
  const auto before = d.detect(image);
  cv::rectangle(image, {5, 10, image.cols - 10, 15}, {0, 0, 255}, -1);
  cv::rectangle(image, {5, image.rows - 25, image.cols - 10, 15}, {0, 0, 255}, -1);
  const auto after = d.detect(image);
  ASSERT_EQ(before.size(), 1U);
  ASSERT_EQ(after.size(), 1U);
  for (int i = 0; i < 4; ++i) EXPECT_EQ(before[0].corners[i], after[0].corners[i]);
}
TEST(DigitDetector, TemplateCornersRetainPerspectiveAndOriginalRoiCoordinates)
{
  auto d = detector();
  const auto reference_image = fixture();
  const SemanticQuad source{{{60, 416}, {60, 60}, {279, 60}, {279, 416}}};
  d.template_matcher = std::make_unique<DigitTemplateMatcher>(
    GlyphReference{d.preprocessImage(reference_image), source});
  // Independent projection truth: opposite edges are deliberately nonparallel.
  const SemanticQuad expected{{{150, 530}, {170, 150}, {370, 130}, {400, 510}}};
  const auto homography = cv::getPerspectiveTransform(source.data(), expected.data());
  cv::Mat image;
  cv::warpPerspective(reference_image, image, homography, {640, 700});
  for (const auto & region : {cv::Rect(), cv::Rect(100, 80, 360, 540)}) {
    const auto armors = d.detect(image, region);
    ASSERT_EQ(armors.size(), 1U);
    EXPECT_TRUE(armors[0].pose_points_valid);
    EXPECT_GT(armors[0].registration_iou, 0.8);
    for (int point = 0; point < 4; ++point)
      EXPECT_LT(cv::norm(armors[0].corners[point] - expected[point]), 3.0);
  }
}
TEST(DigitDetector, MultipleDigitsRemainSeparateAndEmptyFramesClearState)
{
  auto image = fixture();
  cv::Mat combined;
  cv::hconcat(image, image, combined);
  auto d = detector();
  const auto armors = d.detect(combined);
  ASSERT_EQ(armors.size(), 2U);
  for (const auto & armor : armors) EXPECT_EQ(armor.number, "3");
  EXPECT_TRUE(d.detect(cv::Mat::zeros(combined.size(), CV_8UC3)).empty());
  EXPECT_TRUE(d.detect({}).empty());
}
TEST(DigitDetector, ColorSegmentationHonorsEnemyColorAndValidatesParameters)
{
  DigitParams params;
  params.foreground_mode = "color";
  Detector d(params, EnemyColor::RED);
  cv::Mat image(100, 100, CV_8UC3, cv::Scalar(0, 0, 0));
  cv::rectangle(image, {20, 20, 20, 40}, {220, 0, 0}, -1);
  EXPECT_GT(cv::countNonZero(d.preprocessImage(image)), 0);
  d.detect_color = EnemyColor::BLUE;
  EXPECT_EQ(cv::countNonZero(d.preprocessImage(image)), 0);
  params.value_min = -1;
  EXPECT_THROW(Detector bad(params), std::invalid_argument);
}
TEST(DigitDetector, ColorSegmentationRejectsGreenDominantClutter)
{
  DigitParams params;
  params.foreground_mode = "color";
  cv::Mat image(100, 100, CV_8UC3, cv::Scalar(0, 0, 0));
  cv::rectangle(image, {20, 20, 20, 40}, {220, 240, 40}, -1);
  Detector red(params, EnemyColor::RED);
  EXPECT_EQ(cv::countNonZero(red.preprocessImage(image)), 0);
  image.setTo(cv::Scalar(0, 0, 0));
  cv::rectangle(image, {20, 20, 20, 40}, {40, 240, 220}, -1);
  Detector blue(params, EnemyColor::BLUE);
  EXPECT_EQ(cv::countNonZero(blue.preprocessImage(image)), 0);
}

TEST(DigitDetector, LedCoreSupportExcludesDiffuseHaloAndAdaptsToDimmerFrames)
{
  DigitParams params;
  params.foreground_mode = "color";
  params.value_min = 100;
  params.color_close_kernel = 1;
  params.color_seed_ratio = 0.98;
  Detector d(params, EnemyColor::RED);
  cv::Mat image(100, 100, CV_8UC3, cv::Scalar(0, 0, 0));
  cv::rectangle(image, {10, 10, 80, 80}, {180, 0, 0}, -1);
  cv::rectangle(image, {45, 45, 10, 10}, {255, 0, 0}, -1);
  auto mask = d.preprocessImage(image);
  EXPECT_EQ(mask.at<unsigned char>(20, 20), 0);
  EXPECT_EQ(mask.at<unsigned char>(50, 50), 255);
  EXPECT_EQ(mask.at<unsigned char>(40, 50), 0);
  // Relative peak preserves the emitter when the whole exposure is lower.
  cv::rectangle(image, {10, 10, 80, 80}, {120, 0, 0}, -1);
  cv::rectangle(image, {45, 45, 10, 10}, {200, 0, 0}, -1);
  mask = d.preprocessImage(image);
  EXPECT_EQ(mask.at<unsigned char>(20, 20), 0);
  EXPECT_EQ(mask.at<unsigned char>(50, 50), 255);
  EXPECT_EQ(cv::countNonZero(d.preprocessImage(cv::Mat::zeros(image.size(), CV_8UC3))), 0);
  params.color_seed_ratio = 1.1;
  EXPECT_THROW(Detector bad(params), std::invalid_argument);
  params.color_seed_ratio = 0.98;
  params.color_close_kernel = 4;
  EXPECT_THROW(Detector bad(params), std::invalid_argument);
}

TEST(DigitDetector, LedModelRecognizesTheSelectedRedOrBlueGlyphAndKeepsFourCorners)
{
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  auto glyph =
    cv::imread((root.parent_path() / "docs/led_3_mask.png").string(), cv::IMREAD_GRAYSCALE);
  ASSERT_FALSE(glyph.empty());
  cv::resize(glyph, glyph, {112, 112});
  // The training mask's resampling greys are not physical RGB LED intensities.
  cv::threshold(glyph, glyph, 100, 255, cv::THRESH_BINARY);
  cv::Mat image = cv::Mat::zeros(240, 400, CV_8UC3);
  for (int y = 0; y < glyph.rows; ++y)
    for (int x = 0; x < glyph.cols; ++x) {
      image.at<cv::Vec3b>(y + 60, x + 35)[0] = glyph.at<unsigned char>(y, x);
      image.at<cv::Vec3b>(y + 60, x + 235)[2] = glyph.at<unsigned char>(y, x);
    }
  DigitParams params;
  params.foreground_mode = "color";
  params.value_min = 160;
  params.color_close_kernel = 7;
  params.color_seed_ratio = 0.98;
  Detector d(params, EnemyColor::RED);
  d.angle_rescue_enabled = true;
  d.classifier = std::make_unique<NumberClassifier>(
    (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.75,
    std::vector<std::string>{"negative"});
  for (auto color : {EnemyColor::RED, EnemyColor::BLUE}) {
    d.detect_color = color;
    const auto armors = d.detect(image);
    ASSERT_EQ(armors.size(), 1U) << "foreground=" << d.debug_armors.foreground_components
                                 << " classified=" << d.debug_armors.classified_candidates;
    EXPECT_EQ(armors[0].number, "3");
    EXPECT_GE(armors[0].confidence, 0.75);
    EXPECT_TRUE(armors[0].pose_points_valid);
    EXPECT_EQ(armors[0].landmarks().size(), 4U);
    EXPECT_EQ(armors[0].center.x < 200, color == EnemyColor::RED);
  }
}

TEST(DigitDetector, LedOneThreeAndSevenKeepTheirIdsInEachSelectedColor)
{
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  for (const auto & number : {"1", "3", "7"}) {
    SCOPED_TRACE(number);
    auto glyph = cv::imread(
      (root.parent_path() / (std::string("docs/led_") + number + "_mask.png")).string(),
      cv::IMREAD_GRAYSCALE);
    ASSERT_FALSE(glyph.empty());
    cv::resize(
      glyph, glyph,
      {number == std::string("1") ? 62 : (number == std::string("7") ? 110 : 86), 172});
    cv::threshold(glyph, glyph, 100, 255, cv::THRESH_BINARY);
    cv::Mat image = cv::Mat::zeros(260, 420, CV_8UC3);
    for (int y = 0; y < glyph.rows; ++y)
      for (int x = 0; x < glyph.cols; ++x) {
        image.at<cv::Vec3b>(y + 40, x + 40)[0] = glyph.at<unsigned char>(y, x);
        image.at<cv::Vec3b>(y + 40, x + 250)[2] = glyph.at<unsigned char>(y, x);
      }
    DigitParams params;
    params.foreground_mode = "color";
    params.value_min = 160;
    params.color_close_kernel = 7;
    params.color_seed_ratio = 0.98;
    Detector detector(params, EnemyColor::RED);
    detector.angle_rescue_enabled = true;
    detector.classifier = std::make_unique<NumberClassifier>(
      (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.75,
      std::vector<std::string>{"negative"});
    for (const auto color : {EnemyColor::RED, EnemyColor::BLUE}) {
      SCOPED_TRACE(color == EnemyColor::RED ? "red" : "blue");
      detector.detect_color = color;
      const auto found = detector.detect(image);
      ASSERT_EQ(found.size(), 1U);
      EXPECT_EQ(found[0].number, number);
      EXPECT_GE(found[0].confidence, 0.75);
      EXPECT_TRUE(found[0].pose_points_valid);
      EXPECT_EQ(found[0].center.x < 210, color == EnemyColor::RED);
      EXPECT_GT(found[0].corners[0].y, found[0].corners[1].y);
      EXPECT_LT(found[0].corners[1].x, found[0].corners[2].x);
    }
  }
}

TEST(DigitClassification, AllowsIdsAndPreservesThresholdIgnoreAndBaseFilters)
{
  auto classifier = makeClassifier();
  std::vector<Armor> armors;
  for (const auto & id : {"1", "2", "3", "4", "5", "outpost", "sentry"})
    armors.push_back(classifiedArmor(id, 0.9f));
  classifier->eraseIgnoreClasses(armors);
  ASSERT_EQ(armors.size(), 7U);
  const float below = 0.7f, above = std::nextafter(below, 1.0f);
  armors = {
    classifiedArmor("1", below), classifiedArmor("1", above), classifiedArmor("base", 1),
    classifiedArmor("negative", 1)};
  classifier->eraseIgnoreClasses(armors);
  ASSERT_EQ(armors.size(), 1U);
  EXPECT_EQ(armors[0].number, "1");
  makeClassifier({"negative", "1"})->eraseIgnoreClasses(armors);
  EXPECT_TRUE(armors.empty());
}

TEST(DigitDetector, LocalSeedPreservesDimTargetAlongsideBrightDistractor)
{
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  auto glyph =
    cv::imread((root.parent_path() / "docs/led_3_mask.png").string(), cv::IMREAD_GRAYSCALE);
  ASSERT_FALSE(glyph.empty());
  cv::resize(glyph, glyph, {86, 172});
  cv::threshold(glyph, glyph, 100, 255, cv::THRESH_BINARY);

  cv::Mat image = cv::Mat::zeros(320, 640, CV_8UC3);
  // Bright 255 red distractor lamp on the left.
  cv::rectangle(image, {40, 60, 40, 40}, {255, 0, 0}, -1);
  // Dimmer real red LED digit 3 (brightness 200) on the right, with diffuse 170 halo.
  cv::rectangle(image, {400, 50, 146, 220}, {170, 0, 0}, -1);
  for (int y = 0; y < glyph.rows; ++y)
    for (int x = 0; x < glyph.cols; ++x)
      if (glyph.at<unsigned char>(y, x)) image.at<cv::Vec3b>(y + 74, x + 430)[0] = 200;

  DigitParams params;
  params.foreground_mode = "color";
  params.value_min = 160;
  params.color_close_kernel = 7;
  params.color_seed_ratio = 0.98;
  params.local_seed_radius_px = 80;

  auto make_led_detector = [&](bool local_seed) {
    params.local_seed_enabled = local_seed;
    Detector d(params, EnemyColor::RED);
    d.classifier = std::make_unique<NumberClassifier>(
      (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.75,
      std::vector<std::string>{"negative"});
    return d;
  };

  // Legacy global peak (255 * 0.98 = 250) erases the brightness-200 real target.
  auto legacy = make_led_detector(false);
  EXPECT_TRUE(legacy.detect(image).empty());

  // Local seed preserves the brightness-200 real digit while still suppressing its 170 halo.
  auto local = make_led_detector(true);
  const auto found = local.detect(image);
  ASSERT_EQ(found.size(), 1U);
  EXPECT_EQ(found[0].number, "3");
  EXPECT_GE(found[0].confidence, 0.75);
  EXPECT_EQ(local.binary_img.at<unsigned char>(55, 405), 0);

  params.local_seed_radius_px = 8;
  EXPECT_THROW(params.validate(), std::invalid_argument);
}

TEST(DigitDetector, ActiveRoiHandlesBorderRejectionAnd1080pLatency)
{
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  auto glyph =
    cv::imread((root.parent_path() / "docs/led_3_mask.png").string(), cv::IMREAD_GRAYSCALE);
  ASSERT_FALSE(glyph.empty());
  cv::resize(glyph, glyph, {86, 172});
  cv::threshold(glyph, glyph, 100, 255, cv::THRESH_BINARY);

  DigitParams params;
  params.foreground_mode = "color";
  params.value_min = 160;
  params.color_close_kernel = 7;
  params.color_seed_ratio = 0.98;
  Detector d(params, EnemyColor::BLUE);
  d.classifier = std::make_unique<NumberClassifier>(
    (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.75,
    std::vector<std::string>{"negative"});

  // Border-touching blob must still be counted as rejected_boundary under active_roi.
  cv::Mat border = cv::Mat::zeros(1080, 1440, CV_8UC3);
  cv::rectangle(border, {0, 400, 40, 80}, {0, 0, 255}, -1);
  EXPECT_TRUE(d.detect(border).empty());
  EXPECT_EQ(d.debug_armors.rejected_boundary, 1U);

  // Measure 1440x1080 empty-frame and single-target preprocess latency.
  cv::Mat empty_1080p = cv::Mat::zeros(1080, 1440, CV_8UC3);
  cv::Mat target_1080p = cv::Mat::zeros(1080, 1440, CV_8UC3);
  for (int y = 0; y < glyph.rows; ++y)
    for (int x = 0; x < glyph.cols; ++x)
      if (glyph.at<unsigned char>(y, x)) target_1080p.at<cv::Vec3b>(y + 450, x + 680)[2] = 240;

  // Warmup
  ASSERT_EQ(d.detect(target_1080p).size(), 1U);
  constexpr int kIters = 20;
  const auto t0 = std::chrono::steady_clock::now();
  for (int i = 0; i < kIters; ++i) d.preprocessImage(empty_1080p);
  const auto t1 = std::chrono::steady_clock::now();
  for (int i = 0; i < kIters; ++i) d.preprocessImage(target_1080p);
  const auto t2 = std::chrono::steady_clock::now();

  const double empty_ms = std::chrono::duration<double, std::milli>(t1 - t0).count() / kIters;
  const double target_ms = std::chrono::duration<double, std::milli>(t2 - t1).count() / kIters;
  std::cout << "[BENCH 1440x1080] preprocess empty=" << empty_ms
            << "ms, single_target=" << target_ms << "ms" << std::endl;
  EXPECT_LT(empty_ms, 25.0);
  EXPECT_LT(target_ms, 25.0);
}

TEST(DigitDetector, GravityAlignedBoxPreventsTaperedThreeAngleSnapAndFollowsCameraRoll)
{
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  auto glyph =
    cv::imread((root.parent_path() / "docs/led_3_mask.png").string(), cv::IMREAD_GRAYSCALE);
  ASSERT_FALSE(glyph.empty());
  cv::resize(glyph, glyph, {86, 172});
  cv::threshold(glyph, glyph, 100, 255, cv::THRESH_BINARY);

  // Create a slightly tapered upright 3 (narrower upper loop like physical LED 3).
  cv::Mat image = cv::Mat::zeros(400, 400, CV_8UC3);
  for (int y = 0; y < glyph.rows; ++y) {
    const double taper = y < glyph.rows / 2 ? 0.88 : 1.0;
    for (int x = 0; x < glyph.cols; ++x) {
      if (!glyph.at<unsigned char>(y, x)) continue;
      const int tx = 155 + cvRound((x - glyph.cols / 2.0) * taper + glyph.cols / 2.0);
      image.at<cv::Vec3b>(y + 110, tx)[2] = 240;
    }
  }

  DigitParams params;
  params.foreground_mode = "color";
  params.value_min = 160;
  params.color_close_kernel = 7;
  params.color_seed_ratio = 0.98;
  params.gravity_aligned_box = true;

  Detector d(params, EnemyColor::BLUE);
  d.classifier = std::make_unique<NumberClassifier>(
    (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.75,
    std::vector<std::string>{"negative"});

  // Level camera: world-up is (0, -1). Box vertical edge must stay strictly vertical (0 deg).
  d.setImageUp({0.0f, -1.0f});
  const auto upright = d.detect(image);
  ASSERT_EQ(upright.size(), 1U);
  EXPECT_EQ(upright[0].number, "3");
  const cv::Point2f up_edge = upright[0].corners[1] - upright[0].corners[0];
  const double tilt_deg = std::atan2(up_edge.x, -up_edge.y) * 180.0 / CV_PI;
  EXPECT_NEAR(tilt_deg, 0.0, 0.05);

  // Simulated +15 deg camera roll: upright digit appears tilted 15 deg CCW in image,
  // and IMU projected up is (-sin 15, -cos 15). Box must track the 15 deg roll cleanly.
  const double roll_rad = 15.0 * CV_PI / 180.0;
  const cv::Mat rot = cv::getRotationMatrix2D({200.0f, 200.0f}, 15.0, 1.0);
  cv::Mat rolled;
  cv::warpAffine(image, rolled, rot, image.size());
  d.setImageUp({static_cast<float>(-std::sin(roll_rad)), static_cast<float>(-std::cos(roll_rad))});
  const auto found = d.detect(rolled);
  ASSERT_EQ(found.size(), 1U);
  EXPECT_EQ(found[0].number, "3");
  const cv::Point2f rolled_up = found[0].corners[1] - found[0].corners[0];
  const double rolled_tilt_deg = std::atan2(-rolled_up.x, -rolled_up.y) * 180.0 / CV_PI;
  EXPECT_NEAR(rolled_tilt_deg, 15.0, 0.1);
}

TEST(DigitDetector, PreClassificationFillFilterSkipsSolidBlobsBeforeClassifier)
{
  using Reason = rm_interfaces::msg::DebugArmor;
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  DigitParams params;
  params.foreground_mode = "color";
  params.value_min = 160;
  params.color_close_kernel = 3;
  params.color_seed_ratio = 0.0;
  Detector d(params, EnemyColor::BLUE);
  d.classifier = std::make_unique<NumberClassifier>(
    (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.75,
    std::vector<std::string>{"negative"});

  // Solid 60x100 blue square (fill_ratio ~ 1.0 > 0.90) must be filtered BEFORE LeNet.
  cv::Mat image = cv::Mat::zeros(300, 300, CV_8UC3);
  cv::rectangle(image, {100, 100, 60, 100}, {0, 0, 240}, -1);
  EXPECT_TRUE(d.detect(image).empty());
  EXPECT_EQ(d.debug_armors.classified_candidates, 0U);
  ASSERT_EQ(d.debug_armors.data.size(), 1U);
  EXPECT_EQ(d.debug_armors.data[0].rejection_reason, Reason::FILL_TOO_LARGE);
}

TEST(DigitDetector, UprightClassifierPreventsUpsideDownFlipAndFallsBackWhenDisabled)
{
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  auto glyph3 =
    cv::imread((root.parent_path() / "docs/led_3_mask.png").string(), cv::IMREAD_GRAYSCALE);
  ASSERT_FALSE(glyph3.empty());
  cv::resize(glyph3, glyph3, {86, 172});
  cv::threshold(glyph3, glyph3, 100, 255, cv::THRESH_BINARY);

  // Symmetric-looking upright digit "1" bar with top-left serif + bottom base:
  // with gravity_aligned_box + classifier_upright_only, corners must NEVER flip 180 degrees.
  cv::Mat digit1 = cv::Mat::zeros(360, 360, CV_8UC3);
  cv::rectangle(digit1, {168, 90, 24, 170}, {0, 0, 240}, -1);
  cv::rectangle(digit1, {152, 96, 16, 18}, {0, 0, 240}, -1);
  cv::rectangle(digit1, {150, 242, 60, 18}, {0, 0, 240}, -1);

  DigitParams params;
  params.foreground_mode = "color";
  params.value_min = 160;
  params.color_close_kernel = 7;
  params.color_seed_ratio = 0.98;
  params.gravity_aligned_box = true;

  Detector d(params, EnemyColor::BLUE);
  d.classifier = std::make_unique<NumberClassifier>(
    (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.75,
    std::vector<std::string>{"negative"});
  d.classifier_upright_only = true;
  d.setImageUp({0.0f, -1.0f});

  const auto found1 = d.detect(digit1);
  ASSERT_EQ(found1.size(), 1U);
  EXPECT_EQ(found1[0].number, "1");
  EXPECT_EQ(found1[0].quarter_turns_ccw, 0);
  // P1(TL) must remain strictly above P0(BL) (never flipped 180 deg).
  EXPECT_LT(found1[0].corners[1].y, found1[0].corners[0].y);
  EXPECT_LT(found1[0].corners[2].y, found1[0].corners[3].y);

  // Build an upright 3 rotated 90 degrees CCW: upright_only rejects it, while toggling
  // gravity_aligned_box=false automatically falls back to 4-orientation search and recovers it.
  cv::Mat closed_glyph3;
  cv::morphologyEx(
    glyph3, closed_glyph3, cv::MORPH_CLOSE, cv::getStructuringElement(cv::MORPH_ELLIPSE, {9, 9}));
  cv::Mat upright3 = cv::Mat::zeros(360, 360, CV_8UC3);
  for (int y = 0; y < closed_glyph3.rows; ++y)
    for (int x = 0; x < closed_glyph3.cols; ++x)
      if (closed_glyph3.at<unsigned char>(y, x)) upright3.at<cv::Vec3b>(y + 94, x + 137)[2] = 240;
  cv::Mat sideways3;
  cv::rotate(upright3, sideways3, cv::ROTATE_90_COUNTERCLOCKWISE);

  EXPECT_TRUE(d.detect(sideways3).empty());
  d.digit_params.gravity_aligned_box = false;
  const auto recovered = d.detect(sideways3);
  ASSERT_EQ(recovered.size(), 1U);
  EXPECT_EQ(recovered[0].number, "3");
}

TEST(DigitDetector, PreClassificationAspectFilterSkipsWideBarWhenUpright)
{
  using Reason = rm_interfaces::msg::DebugArmor;
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  DigitParams params;
  params.foreground_mode = "color";
  params.value_min = 160;
  params.color_close_kernel = 3;
  params.color_seed_ratio = 0.0;
  params.gravity_aligned_box = true;
  Detector d(params, EnemyColor::BLUE);
  d.classifier = std::make_unique<NumberClassifier>(
    (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.75,
    std::vector<std::string>{"negative"});
  d.classifier_upright_only = true;
  d.setImageUp({0.0f, -1.0f});

  // Hollow wide horizontal bar: aspect ~ 3.33 (> max_number_7_aspect_ratio 2.40),
  // fill_ratio ~ 0.55 (passes fill_ratio pre-filter), must be rejected BEFORE LeNet.
  cv::Mat image = cv::Mat::zeros(300, 400, CV_8UC3);
  cv::rectangle(image, {80, 120, 200, 60}, {0, 0, 240}, -1);
  cv::rectangle(image, {100, 134, 160, 32}, {0, 0, 0}, -1);
  EXPECT_TRUE(d.detect(image).empty());
  EXPECT_EQ(d.debug_armors.classified_candidates, 0U);
  ASSERT_EQ(d.debug_armors.data.size(), 1U);
  EXPECT_EQ(d.debug_armors.data[0].rejection_reason, Reason::ASPECT_TOO_LARGE);
}

TEST(DigitDetector, GravityAlignedBoxFollowsLargeBoardRollWhileStayingLockedWhenUpright)
{
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  auto glyph =
    cv::imread((root.parent_path() / "docs/led_3_mask.png").string(), cv::IMREAD_GRAYSCALE);
  ASSERT_FALSE(glyph.empty());
  cv::resize(glyph, glyph, {86, 172});
  cv::threshold(glyph, glyph, 100, 255, cv::THRESH_BINARY);
  cv::morphologyEx(
    glyph, glyph, cv::MORPH_CLOSE, cv::getStructuringElement(cv::MORPH_ELLIPSE, {9, 9}));

  cv::Mat upright = cv::Mat::zeros(400, 400, CV_8UC3);
  for (int y = 0; y < glyph.rows; ++y)
    for (int x = 0; x < glyph.cols; ++x)
      if (glyph.at<unsigned char>(y, x)) upright.at<cv::Vec3b>(y + 114, x + 157)[2] = 240;

  DigitParams params;
  params.foreground_mode = "color";
  params.value_min = 160;
  params.color_close_kernel = 7;
  params.color_seed_ratio = 0.98;
  params.gravity_aligned_box = true;

  Detector d(params, EnemyColor::BLUE);
  d.classifier = std::make_unique<NumberClassifier>(
    (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.75,
    std::vector<std::string>{"negative"});
  d.classifier_upright_only = true;
  // Camera stays strictly level (IMU up = (0, -1)), while the target board itself is rolled ±45 deg.
  d.setImageUp({0.0f, -1.0f});

  for (const double board_roll_deg : {45.0, -50.0}) {
    SCOPED_TRACE(board_roll_deg);
    const cv::Mat rot = cv::getRotationMatrix2D({200.0f, 200.0f}, board_roll_deg, 1.0);
    cv::Mat rolled;
    cv::warpAffine(upright, rolled, rot, upright.size());
    const auto found = d.detect(rolled);
    ASSERT_EQ(found.size(), 1U);
    EXPECT_EQ(found[0].number, "3");
    // P1(TL) must still stay above P0(BL) in world up (never 180-deg inverted).
    EXPECT_LT(found[0].corners[1].y, found[0].corners[0].y);
    const double width = cv::norm(found[0].corners[2] - found[0].corners[1]);
    const double height = cv::norm(found[0].corners[1] - found[0].corners[0]);
    // Box must follow the rolled digit tightly (aspect ~ 0.50), not bloat into a ~1.0 square.
    EXPECT_LT(width / height, 0.70);
  }
}

TEST(DigitDetector, PitchFragmentedLedThreeReassemblesFullDigitAndStaysUpright)
{
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  auto glyph =
    cv::imread((root.parent_path() / "docs/led_3_mask.png").string(), cv::IMREAD_GRAYSCALE);
  ASSERT_FALSE(glyph.empty());
  // Simulate a ~50-deg pitched LED digit 3 where the thin top/bottom bridges dim and
  // sever, leaving right spine + detached upper-left and lower-left terminal balls.
  cv::resize(glyph, glyph, {90, 108});
  cv::threshold(glyph, glyph, 100, 255, cv::THRESH_BINARY);

  cv::Mat intact = cv::Mat::zeros(320, 320, CV_8UC3);
  cv::Mat fragmented = cv::Mat::zeros(320, 320, CV_8UC3);
  for (int y = 0; y < glyph.rows; ++y) {
    for (int x = 0; x < glyph.cols; ++x) {
      if (!glyph.at<unsigned char>(y, x)) continue;
      intact.at<cv::Vec3b>(y + 106, x + 115)[2] = 245;
      // Sever the thin top & bottom horizontal bridges cleanly so >=3 components remain after close.
      if (x >= 26 && x <= 44 && (y < 32 || y > 76)) continue;
      fragmented.at<cv::Vec3b>(y + 106, x + 115)[2] = 245;
    }
  }

  DigitParams params;
  params.foreground_mode = "color";
  params.value_min = 135;
  params.color_close_kernel = 7;
  params.color_seed_ratio = 0.78;
  params.gravity_aligned_box = true;

  Detector d(params, EnemyColor::BLUE);
  d.classifier = std::make_unique<NumberClassifier>(
    (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.75,
    std::vector<std::string>{"negative"});
  d.classifier_upright_only = true;
  d.setImageUp({0.0f, -1.0f});

  const auto baseline = d.detect(intact);
  ASSERT_EQ(baseline.size(), 1U);
  const double intact_width = cv::norm(baseline[0].corners[2] - baseline[0].corners[1]);
  const double intact_height = cv::norm(baseline[0].corners[1] - baseline[0].corners[0]);

  const auto found = d.detect(fragmented);
  ASSERT_GE(d.debug_armors.foreground_components, 3U);
  ASSERT_EQ(found.size(), 1U);
  EXPECT_EQ(found[0].number, "3");
  const double width = cv::norm(found[0].corners[2] - found[0].corners[1]);
  const double height = cv::norm(found[0].corners[1] - found[0].corners[0]);
  // Must reassemble the full digit width/height instead of returning the broken right spine half!
  EXPECT_NEAR(width, intact_width, 3.0);
  EXPECT_NEAR(height, intact_height, 3.0);
  const cv::Point2f up_edge = found[0].corners[1] - found[0].corners[0];
  const double tilt_deg = std::abs(std::atan2(up_edge.x, -up_edge.y) * 180.0 / CV_PI);
  // Nearly-square pitched 3 must stay strictly locked to IMU vertical (0 deg), never snap 20-30 deg.
  EXPECT_LT(tilt_deg, 1.0);
}

TEST(DigitDetector, SatelliteMergeNeverMergesAdjacentFullDigits)
{
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  auto glyph3 =
    cv::imread((root.parent_path() / "docs/led_3_mask.png").string(), cv::IMREAD_GRAYSCALE);
  auto glyph1 =
    cv::imread((root.parent_path() / "docs/led_1_mask.png").string(), cv::IMREAD_GRAYSCALE);
  ASSERT_FALSE(glyph3.empty());
  ASSERT_FALSE(glyph1.empty());
  cv::resize(glyph3, glyph3, {72, 144});
  cv::resize(glyph1, glyph1, {52, 144});
  cv::threshold(glyph3, glyph3, 100, 255, cv::THRESH_BINARY);
  cv::threshold(glyph1, glyph1, 100, 255, cv::THRESH_BINARY);

  // Place digit 3 and digit 1 very close side-by-side (only 24px gap < 0.38*144=54px):
  // both are full-height digits, so satellite size cap must keep them strictly separate!
  cv::Mat image = cv::Mat::zeros(320, 420, CV_8UC3);
  for (int y = 0; y < glyph3.rows; ++y)
    for (int x = 0; x < glyph3.cols; ++x)
      if (glyph3.at<unsigned char>(y, x)) image.at<cv::Vec3b>(y + 88, x + 100)[2] = 240;
  for (int y = 0; y < glyph1.rows; ++y)
    for (int x = 0; x < glyph1.cols; ++x)
      if (glyph1.at<unsigned char>(y, x)) image.at<cv::Vec3b>(y + 88, x + 196)[2] = 240;

  DigitParams params;
  params.foreground_mode = "color";
  params.value_min = 135;
  params.color_close_kernel = 7;
  params.color_seed_ratio = 0.78;
  params.gravity_aligned_box = true;

  Detector d(params, EnemyColor::BLUE);
  d.classifier = std::make_unique<NumberClassifier>(
    (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.75,
    std::vector<std::string>{"negative"});
  d.classifier_upright_only = true;
  d.setImageUp({0.0f, -1.0f});

  const auto found = d.detect(image);
  ASSERT_EQ(found.size(), 2U);
  std::vector<std::string> numbers{found[0].number, found[1].number};
  std::sort(numbers.begin(), numbers.end());
  EXPECT_EQ(numbers, (std::vector<std::string>{"1", "3"}));
}

TEST(DigitDetector, SteepPitchTaperedThreeStaysStrictlyUpright)
{
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  auto glyph =
    cv::imread((root.parent_path() / "docs/led_3_mask.png").string(), cv::IMREAD_GRAYSCALE);
  ASSERT_FALSE(glyph.empty());
  cv::resize(glyph, glyph, {84, 78});  // Steep ~60 deg pitch: wider than tall!
  cv::threshold(glyph, glyph, 100, 255, cv::THRESH_BINARY);

  // Add realistic perspective taper (narrower top edge when pitched backward).
  cv::Mat image = cv::Mat::zeros(300, 300, CV_8UC3);
  for (int y = 0; y < glyph.rows; ++y) {
    const double taper = 0.84 + 0.16 * (static_cast<double>(y) / (glyph.rows - 1));
    for (int x = 0; x < glyph.cols; ++x) {
      if (!glyph.at<unsigned char>(y, x)) continue;
      const int tx = 108 + cvRound((x - glyph.cols / 2.0) * taper + glyph.cols / 2.0);
      image.at<cv::Vec3b>(y + 111, tx)[2] = 240;
    }
  }

  DigitParams params;
  params.foreground_mode = "color";
  params.value_min = 135;
  params.color_close_kernel = 7;
  params.color_seed_ratio = 0.78;
  params.gravity_aligned_box = true;

  Detector d(params, EnemyColor::BLUE);
  d.classifier = std::make_unique<NumberClassifier>(
    (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.75,
    std::vector<std::string>{"negative"});
  d.classifier_upright_only = true;
  d.setImageUp({0.0f, -1.0f});

  const auto found = d.detect(image);
  ASSERT_EQ(found.size(), 1U);
  EXPECT_EQ(found[0].number, "3");
  const cv::Point2f up_edge = found[0].corners[1] - found[0].corners[0];
  const double tilt_deg = std::abs(std::atan2(up_edge.x, -up_edge.y) * 180.0 / CV_PI);
  EXPECT_NEAR(tilt_deg, 0.0, 0.05);
}

TEST(DigitDetector, LedPhysicalCheckAcceptsBlackBoardAndRejectsBrightScreen)
{
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  auto glyph3 =
    cv::imread((root.parent_path() / "docs/led_3_mask.png").string(), cv::IMREAD_GRAYSCALE);
  ASSERT_FALSE(glyph3.empty());
  cv::resize(glyph3, glyph3, {72, 144});
  cv::threshold(glyph3, glyph3, 100, 255, cv::THRESH_BINARY);

  auto makeParams = [](bool check_enabled) {
    DigitParams params;
    params.foreground_mode = "color";
    params.value_min = 158;
    params.color_difference_min = 25;
    params.color_close_kernel = 7;
    params.color_seed_ratio = 0.78;
    params.gravity_aligned_box = true;
    params.led_physical_check_enabled = check_enabled;
    params.led_core_diff_p75_min = 55;
    params.led_border_v_median_max = 115;
    params.led_min_contrast = 55;
    return params;
  };
  auto makeLedDetector = [&](const DigitParams & params, EnemyColor color) {
    Detector d(params, color);
    d.classifier = std::make_unique<NumberClassifier>(
      (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.82,
      std::vector<std::string>{"negative"});
    d.classifier_upright_only = true;
    d.angle_rescue_enabled = true;
    d.setImageUp({0.0f, -1.0f});
    return d;
  };

  // 1) True blue LED digit 3 on dark 160x160mm board must pass.
  cv::Mat dark_blue(320, 320, CV_8UC3, cv::Scalar(18, 20, 22));
  for (int y = 0; y < glyph3.rows; ++y)
    for (int x = 0; x < glyph3.cols; ++x)
      if (glyph3.at<unsigned char>(y, x)) dark_blue.at<cv::Vec3b>(y + 88, x + 124) = {25, 75, 220};
  {
    auto d = makeLedDetector(makeParams(true), EnemyColor::BLUE);
    const auto found = d.detect(dark_blue);
    ASSERT_EQ(found.size(), 1U);
    EXPECT_EQ(found[0].number, "3");
  }

  // 2) Same blue shape on bright monitor/wall background must be rejected when enabled.
  cv::Mat bright_blue(320, 320, CV_8UC3, cv::Scalar(185, 185, 185));
  for (int y = 0; y < glyph3.rows; ++y)
    for (int x = 0; x < glyph3.cols; ++x)
      if (glyph3.at<unsigned char>(y, x))
        bright_blue.at<cv::Vec3b>(y + 88, x + 124) = {25, 75, 220};
  {
    auto d_off = makeLedDetector(makeParams(false), EnemyColor::BLUE);
    ASSERT_EQ(d_off.detect(bright_blue).size(), 1U);
    auto d_on = makeLedDetector(makeParams(true), EnemyColor::BLUE);
    EXPECT_TRUE(d_on.detect(bright_blue).empty());
  }

  // 3) Red LED on dark board passes; red shape on bright background is rejected.
  cv::Mat dark_red(320, 320, CV_8UC3, cv::Scalar(22, 18, 18));
  cv::Mat bright_red(320, 320, CV_8UC3, cv::Scalar(190, 190, 190));
  for (int y = 0; y < glyph3.rows; ++y)
    for (int x = 0; x < glyph3.cols; ++x)
      if (glyph3.at<unsigned char>(y, x)) {
        dark_red.at<cv::Vec3b>(y + 88, x + 124) = {225, 65, 25};
        bright_red.at<cv::Vec3b>(y + 88, x + 124) = {225, 65, 25};
      }
  {
    auto d = makeLedDetector(makeParams(true), EnemyColor::RED);
    ASSERT_EQ(d.detect(dark_red).size(), 1U);
    EXPECT_TRUE(d.detect(bright_red).empty());
  }
}

TEST(DigitDetector, LedPhysicalCheckRejectsWeakReflectionAndLowContrastField)
{
  const auto root = utils::URLResolver::getResolvedPath("package://armor_detector/model");
  auto glyph1 =
    cv::imread((root.parent_path() / "docs/led_1_mask.png").string(), cv::IMREAD_GRAYSCALE);
  ASSERT_FALSE(glyph1.empty());
  cv::resize(glyph1, glyph1, {52, 144});
  cv::threshold(glyph1, glyph1, 100, 255, cv::THRESH_BINARY);

  auto makeParams = [](bool check_enabled) {
    DigitParams params;
    params.foreground_mode = "color";
    params.value_min = 158;
    params.color_difference_min = 25;
    params.color_close_kernel = 7;
    params.color_seed_ratio = 0.78;
    params.gravity_aligned_box = true;
    params.led_physical_check_enabled = check_enabled;
    params.led_core_diff_p75_min = 55;
    params.led_border_v_median_max = 115;
    params.led_min_contrast = 55;
    return params;
  };
  auto makeLedDetector = [&](const DigitParams & params) {
    Detector d(params, EnemyColor::BLUE);
    d.classifier = std::make_unique<NumberClassifier>(
      (root / "lenet_led.onnx").string(), (root / "label_led.txt").string(), 0.82,
      std::vector<std::string>{"negative"});
    d.classifier_upright_only = true;
    d.angle_rescue_enabled = true;
    d.setImageUp({0.0f, -1.0f});
    return d;
  };

  // Weak blue reflection (diff = 185 - 140 = 45 > 36, but < led_core_diff_p75_min=55).
  cv::Mat weak_reflection(320, 320, CV_8UC3, cv::Scalar(15, 15, 15));
  for (int y = 0; y < glyph1.rows; ++y)
    for (int x = 0; x < glyph1.cols; ++x)
      if (glyph1.at<unsigned char>(y, x))
        weak_reflection.at<cv::Vec3b>(y + 88, x + 134) = {135, 140, 185};
  {
    auto d_off = makeLedDetector(makeParams(false));
    ASSERT_EQ(d_off.detect(weak_reflection).size(), 1U);
    auto d_on = makeLedDetector(makeParams(true));
    EXPECT_TRUE(d_on.detect(weak_reflection).empty());
  }

  // Mid-bright uniform background with insufficient contrast (core V=195, border V=150).
  cv::Mat low_contrast(320, 320, CV_8UC3, cv::Scalar(145, 150, 150));
  for (int y = 0; y < glyph1.rows; ++y)
    for (int x = 0; x < glyph1.cols; ++x)
      if (glyph1.at<unsigned char>(y, x))
        low_contrast.at<cv::Vec3b>(y + 88, x + 134) = {20, 60, 195};
  {
    auto d_off = makeLedDetector(makeParams(false));
    ASSERT_EQ(d_off.detect(low_contrast).size(), 1U);
    auto d_on = makeLedDetector(makeParams(true));
    EXPECT_TRUE(d_on.detect(low_contrast).empty());
  }

  // Parameter range validation.
  DigitParams invalid = makeParams(true);
  invalid.led_core_diff_p75_min = -1;
  EXPECT_THROW(invalid.validate(), std::invalid_argument);
  invalid = makeParams(true);
  invalid.led_border_v_median_max = 256;
  EXPECT_THROW(invalid.validate(), std::invalid_argument);
  invalid = makeParams(true);
  invalid.led_min_contrast = -5;
  EXPECT_THROW(invalid.validate(), std::invalid_argument);
}
