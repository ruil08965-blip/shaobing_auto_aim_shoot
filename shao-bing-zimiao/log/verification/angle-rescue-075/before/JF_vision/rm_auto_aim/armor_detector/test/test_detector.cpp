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
#include <fstream>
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
  armor.number = "1";
  EXPECT_FALSE(params.acceptsCandidate(armor));
  params.allowed_numbers = {"1"};
  EXPECT_TRUE(params.acceptsCandidate(armor));
  armor.component_mask.setTo(255);
  EXPECT_FALSE(params.acceptsCandidate(armor));
  armor.component_mask.setTo(0);
  cv::rectangle(armor.component_mask, {10, 10, 2, 70}, 255, -1);
  EXPECT_FALSE(params.acceptsCandidate(armor));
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
