// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include <gtest/gtest.h>

#include <algorithm>
#include <stdexcept>

#include "armor_detector/multi_target_selector.hpp"

using namespace fyt::auto_aim;
namespace
{
// Explicit compatibility policy for the existing temporal-confirmation cases.
SingleTargetOptions confirmationOptions()
{
  SingleTargetOptions options;
  options.min_observations = 2;
  options.confirm_time = 0.04;
  return options;
}
const cv::Size size(1000, 600);
Armor measured(float x, float confidence = 0.9f)
{
  Armor a;
  a.center = {x, 250};
  a.number = "3";
  a.confidence = confidence;
  a.pose_points_valid = true;
  const std::array<cv::Point2f, 4> corners{{{-20, 35}, {-20, -35}, {20, -35}, {20, 35}}};
  for (size_t i = 0; i < corners.size(); ++i) a.corners[i] = a.center + corners[i];
  return a;
}
std::vector<Armor> feed(
  MultiTargetSelector & selector, const std::vector<Armor> & candidates, double t)
{
  return selector.select(candidates, t, size, "camera");
}
std::vector<float> centers(std::vector<Armor> output)
{
  std::vector<float> values;
  for (const auto & a : output) values.push_back(a.center.x);
  std::sort(values.begin(), values.end());
  return values;
}
void confirm(MultiTargetSelector & selector, const std::vector<Armor> & candidates)
{
  EXPECT_TRUE(feed(selector, candidates, 1).empty());
  EXPECT_EQ(feed(selector, candidates, 1.05).size(), candidates.size());
}
}  // namespace

TEST(MultiTargetSelector, ConfirmsThreeIndependentFreshBoards)
{
  MultiTargetSelector selector(confirmationOptions());
  const std::vector<Armor> input{measured(150), measured(450), measured(750)};
  confirm(selector, input);
  EXPECT_EQ(
    centers(feed(selector, {input[2], input[0], input[1]}, 1.10)),
    (std::vector<float>{150, 450, 750}));
  EXPECT_EQ(selector.diagnostic().valid_candidates, 3U);
}

TEST(MultiTargetSelector, FourthHigherScoreArrivalDoesNotEvictConfirmedTracks)
{
  MultiTargetSelector selector(confirmationOptions());
  const std::vector<Armor> initial{measured(150), measured(400), measured(650)};
  confirm(selector, initial);
  const auto output =
    feed(selector, {measured(900, 0.999f), initial[2], initial[0], initial[1]}, 1.10);
  EXPECT_EQ(centers(output), (std::vector<float>{150, 400, 650}));
}

TEST(MultiTargetSelector, OneCandidateCannotUpdateTwoTracksAtCrossing)
{
  MultiTargetSelector selector(confirmationOptions());
  confirm(selector, {measured(200), measured(300)});
  const auto output = feed(selector, {measured(250)}, 1.10);
  EXPECT_TRUE(output.empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::AMBIGUOUS);
  EXPECT_TRUE(feed(selector, {measured(250)}, 1.15).empty());
}

TEST(MultiTargetSelector, DuplicateQuadsCannotProduceMultipleBoxes)
{
  MultiTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200, 0.91f), measured(201)}, 1).empty());
  const auto output = feed(selector, {measured(201), measured(200, 0.91f)}, 1.05);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_FLOAT_EQ(output[0].center.x, 200);
}

TEST(MultiTargetSelector, MissingOneTrackDoesNotHideOtherTwoAndCanResume)
{
  MultiTargetSelector selector(confirmationOptions());
  confirm(selector, {measured(150), measured(450), measured(750)});
  EXPECT_EQ(
    centers(feed(selector, {measured(450), measured(750)}, 1.10)), (std::vector<float>{450, 750}));
  EXPECT_EQ(feed(selector, {measured(150), measured(450), measured(750)}, 1.15).size(), 3U);
  EXPECT_TRUE(selector.diagnostic().resumed);
}

TEST(MultiTargetSelector, NewNeighborStartsIndependentConfirmationAfterExistingMatch)
{
  MultiTargetSelector selector(confirmationOptions());
  confirm(selector, {measured(200)});
  EXPECT_EQ(feed(selector, {measured(200), measured(250)}, 1.10).size(), 1U);
  EXPECT_EQ(
    centers(feed(selector, {measured(250), measured(200)}, 1.15)), (std::vector<float>{200, 250}));
}

TEST(MultiTargetSelector, MotionAndShortRecoveryKeepFreshSemanticCorners)
{
  MultiTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200), measured(700)}, 1).empty());
  ASSERT_EQ(feed(selector, {measured(240), measured(700)}, 1.05).size(), 2U);
  EXPECT_EQ(feed(selector, {measured(700)}, 1.10).size(), 1U);
  const auto fresh = measured(360);
  const auto output = feed(selector, {fresh, measured(700)}, 1.20);
  ASSERT_EQ(output.size(), 2U);
  const auto it =
    std::find_if(output.begin(), output.end(), [](const Armor & a) { return a.center.x == 360; });
  ASSERT_NE(it, output.end());
  EXPECT_EQ(it->corners, fresh.corners);
  EXPECT_TRUE(it->pose_points_valid);
  EXPECT_TRUE(selector.diagnostic().resumed);
}

TEST(MultiTargetSelector, LostTracksExpireAndNewBoardsMustConfirm)
{
  MultiTargetSelector selector(confirmationOptions());
  confirm(selector, {measured(150), measured(450), measured(750)});
  EXPECT_TRUE(feed(selector, {}, 1.20).empty());
  const std::vector<Armor> next{measured(250), measured(550), measured(850)};
  EXPECT_TRUE(feed(selector, next, 1.31).empty());
  EXPECT_EQ(feed(selector, next, 1.36).size(), 3U);
  EXPECT_FALSE(selector.diagnostic().resumed);
}

TEST(MultiTargetSelector, ContextChangesAndTimestampErrorsClearAllTracks)
{
  MultiTargetSelector selector(confirmationOptions());
  const std::vector<Armor> input{measured(150), measured(450), measured(750)};
  confirm(selector, input);
  EXPECT_TRUE(selector.select(input, 1.10, size, "other_camera").empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::INVALID_CONTEXT);
  EXPECT_EQ(selector.select(input, 1.15, size, "other_camera").size(), 3U);
  EXPECT_TRUE(selector.select(input, 1.15, size, "other_camera").empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::INVALID_CONTEXT);
}

TEST(MultiTargetSelector, TargetLimitIsBoundedAndConfigurable)
{
  EXPECT_THROW((MultiTargetSelector{{}, 0}), std::invalid_argument);
  EXPECT_THROW((MultiTargetSelector{{}, 4}), std::invalid_argument);
  MultiTargetSelector selector(confirmationOptions(), 1);
  EXPECT_TRUE(feed(selector, {measured(150), measured(450), measured(750)}, 1).empty());
  EXPECT_EQ(feed(selector, {measured(150), measured(450), measured(750)}, 1.05).size(), 1U);
}

TEST(SingleFrameSelection, MultiTargetReturnsThreeDistinctFirstMeasurements)
{
  MultiTargetSelector selector;
  const auto first = measured(150, 0.90f);
  const auto second = measured(450, 0.95f);
  const auto third = measured(750, 0.92f);
  const auto output =
    feed(selector, {first, second, third, measured(451, 0.94f), measured(900, 0.86f)}, 1.0);
  ASSERT_EQ(output.size(), 3U);
  EXPECT_EQ(centers(output), (std::vector<float>{150, 450, 750}));
  for (const auto & armor : output) {
    const auto & original = armor.center.x == 150 ? first : armor.center.x == 450 ? second : third;
    EXPECT_EQ(armor.corners, original.corners);
    EXPECT_FLOAT_EQ(armor.confidence, original.confidence);
  }
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::SELECTED);
}

TEST(SingleFrameSelection, NewNeighborIsReturnedOnItsFirstFrame)
{
  MultiTargetSelector selector;
  ASSERT_EQ(feed(selector, {measured(200)}, 1.0).size(), 1U);
  EXPECT_EQ(
    centers(feed(selector, {measured(200), measured(400)}, 1.001)), (std::vector<float>{200, 400}));
}

TEST(SingleFrameSelection, MultiTargetTimeoutAndContextResetAdmitFreshMeasurements)
{
  MultiTargetSelector selector;
  const std::vector<Armor> initial{measured(150), measured(450), measured(750)};
  ASSERT_EQ(feed(selector, initial, 1.0).size(), 3U);
  EXPECT_TRUE(feed(selector, {}, 1.26).empty());
  const std::vector<Armor> next{measured(250), measured(550), measured(850)};
  EXPECT_EQ(feed(selector, next, 1.27).size(), 3U);
  EXPECT_FALSE(selector.diagnostic().resumed);
  EXPECT_EQ(selector.select(initial, 1.28, size, "other_camera").size(), 3U);
  EXPECT_TRUE(selector.select(initial, 1.28, size, "other_camera").empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::INVALID_CONTEXT);
  EXPECT_EQ(selector.select(initial, 1.29, size, "other_camera").size(), 3U);
}

TEST(SingleFrameSelection, CrossingRemainsAmbiguousWithoutTemporalConfirmation)
{
  MultiTargetSelector selector;
  ASSERT_EQ(feed(selector, {measured(200), measured(300)}, 1.0).size(), 2U);
  EXPECT_TRUE(feed(selector, {measured(250)}, 1.01).empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::AMBIGUOUS);
}
