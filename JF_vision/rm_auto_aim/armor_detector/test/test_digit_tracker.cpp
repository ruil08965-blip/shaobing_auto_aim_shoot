// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

#include "armor_detector/digit_tracker.hpp"

using namespace fyt::auto_aim;
namespace
{
const cv::Size image_size(800, 600);
Armor measured(float x = 200, float y = 200, double degrees = 0)
{
  Armor armor;
  armor.center = {x, y};
  armor.number = "3";
  armor.confidence = 0.9f;
  armor.pose_points_valid = true;
  const std::array<cv::Point2f, 4> offsets{{{-20, 35}, {-20, -35}, {20, -35}, {20, 35}}};
  const double angle = degrees * CV_PI / 180;
  for (size_t i = 0; i < 4; ++i) {
    const auto & p = offsets[i];
    armor.corners[i] = armor.center + cv::Point2f(
                                        std::cos(angle) * p.x - std::sin(angle) * p.y,
                                        std::sin(angle) * p.x + std::cos(angle) * p.y);
  }
  return armor;
}
std::vector<TrackedDigit> feed(
  DigitTracker & tracker, const std::vector<Armor> & observations, double time)
{
  return tracker.update(observations, time, image_size, "camera");
}
uint64_t confirm(DigitTracker & tracker, const Armor & observation = measured())
{
  EXPECT_TRUE(feed(tracker, {observation}, 1.0).empty());
  const auto output = feed(tracker, {observation}, 1.05);
  EXPECT_EQ(output.size(), 1U);
  return output.empty() ? 0 : output[0].track_id;
}
}  // namespace

TEST(DigitTracker, RequiresObservationCountAndElapsedTimeBeforePublishing)
{
  DigitTracker tracker;
  EXPECT_TRUE(feed(tracker, {measured()}, 1).empty());
  EXPECT_TRUE(feed(tracker, {measured()}, 1.01).empty());
  EXPECT_TRUE(feed(tracker, {measured()}, 1.03).empty());
  const auto output = feed(tracker, {measured()}, 1.041);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_GT(output[0].track_id, 0U);
  DigitTrackOptions options;
  options.min_observations = 3;
  DigitTracker three(options);
  EXPECT_TRUE(feed(three, {measured()}, 1).empty());
  EXPECT_TRUE(feed(three, {measured()}, 1.1).empty());
  EXPECT_EQ(feed(three, {measured()}, 1.15).size(), 1U);
}

TEST(DigitTracker, TentativeConfirmationRestartsAfterAnyMissedFrame)
{
  DigitTracker tracker;
  EXPECT_TRUE(feed(tracker, {measured()}, 1.0).empty());
  for (const double time : {1.05, 1.10, 1.15, 1.20}) EXPECT_TRUE(feed(tracker, {}, time).empty());
  EXPECT_TRUE(feed(tracker, {measured()}, 1.24).empty());
  EXPECT_TRUE(feed(tracker, {}, 1.25).empty());
  EXPECT_TRUE(feed(tracker, {measured()}, 1.26).empty());
  EXPECT_EQ(feed(tracker, {measured()}, 1.31).size(), 1U);
}

TEST(DigitTracker, SameNumberTargetsKeepIndependentIdsWhenInputOrderChanges)
{
  DigitTracker tracker;
  EXPECT_TRUE(feed(tracker, {measured(150), measured(550)}, 1).empty());
  const auto first = feed(tracker, {measured(152), measured(548)}, 1.05);
  ASSERT_EQ(first.size(), 2U);
  EXPECT_NE(first[0].track_id, first[1].track_id);
  const auto reversed = feed(tracker, {measured(545), measured(155)}, 1.08);
  ASSERT_EQ(reversed.size(), 2U);
  EXPECT_EQ(reversed[0].track_id, first[1].track_id);
  EXPECT_EQ(reversed[1].track_id, first[0].track_id);
}

TEST(DigitTracker, ASeparateSameNumberArrivalCanConfirmBesideAnAlreadyAssignedTrack)
{
  DigitTracker tracker;
  const auto original_id = confirm(tracker);
  const auto arrival = feed(tracker, {measured(200), measured(240)}, 1.10);
  ASSERT_EQ(arrival.size(), 1U);
  EXPECT_EQ(arrival[0].track_id, original_id);
  const auto both = feed(tracker, {measured(240), measured(200)}, 1.15);
  ASSERT_EQ(both.size(), 2U);
  EXPECT_EQ(both[1].track_id, original_id);
  EXPECT_NE(both[0].track_id, original_id);
  EXPECT_FLOAT_EQ(both[0].armor.center.x, 240);
  const auto continued = feed(tracker, {measured(200), measured(240)}, 1.20);
  ASSERT_EQ(continued.size(), 2U);
  EXPECT_EQ(continued[0].track_id, original_id);
  EXPECT_EQ(continued[1].track_id, both[0].track_id);
}

TEST(DigitTracker, AnExtraRelabelAtTheAssignedLocationCannotSeedADuplicateTrack)
{
  DigitTracker tracker;
  const auto original_id = confirm(tracker);
  auto flipped = measured();
  std::rotate(flipped.corners.begin(), flipped.corners.begin() + 1, flipped.corners.end());
  for (const double time : {1.10, 1.15, 1.20}) {
    const auto output = feed(tracker, {measured(), flipped}, time);
    ASSERT_EQ(output.size(), 1U);
    EXPECT_EQ(output[0].track_id, original_id);
    EXPECT_EQ(tracker.predictions(time).size(), 1U);
  }
}

TEST(DigitTracker, AcceptedObservationsPreserveMeasuredCornersWithoutSmoothing)
{
  DigitTracker tracker;
  const auto id = confirm(tracker);
  auto current = measured(206, 203, 7);
  current.corners[2] += cv::Point2f(1.3f, -0.7f);
  const auto output = feed(tracker, {current}, 1.11);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].track_id, id);
  EXPECT_EQ(output[0].armor.center, current.center);
  EXPECT_EQ(output[0].armor.corners, current.corners);
  EXPECT_TRUE(output[0].armor.pose_points_valid);
}

TEST(DigitTracker, PredictionsCannotBeMistakenForRegisteredPoseMeasurements)
{
  DigitTracker tracker;
  EXPECT_TRUE(feed(tracker, {measured()}, 1.0).empty());
  const auto tentative = tracker.predictions(1.01);
  ASSERT_EQ(tentative.size(), 1U);
  EXPECT_FALSE(tentative[0].confirmed);
  EXPECT_FALSE(tentative[0].armor.pose_points_valid);
  const auto confirmed = feed(tracker, {measured()}, 1.05);
  ASSERT_EQ(confirmed.size(), 1U);
  EXPECT_TRUE(confirmed[0].confirmed);
  const auto predicted = tracker.predictions(1.1);
  ASSERT_EQ(predicted.size(), 1U);
  EXPECT_TRUE(predicted[0].confirmed);
  EXPECT_FALSE(predicted[0].armor.pose_points_valid);
  auto current = measured(202);
  current.pose_points_valid = false;
  const auto observed = feed(tracker, {current}, 1.1);
  ASSERT_EQ(observed.size(), 1U);
  EXPECT_FALSE(observed[0].armor.pose_points_valid);
  EXPECT_EQ(observed[0].armor.corners, current.corners);
}

TEST(DigitTracker, BlankFramesPublishNothingWhilePredictionsMoveAndExpire)
{
  DigitTracker tracker;
  EXPECT_TRUE(feed(tracker, {measured(200)}, 1).empty());
  const auto observed = feed(tracker, {measured(210)}, 1.05);
  ASSERT_EQ(observed.size(), 1U);
  EXPECT_TRUE(feed(tracker, {}, 1.10).empty());
  const auto predicted = tracker.predictions(1.10);
  ASSERT_EQ(predicted.size(), 1U);
  EXPECT_EQ(predicted[0].track_id, observed[0].track_id);
  EXPECT_NEAR(predicted[0].armor.center.x, 220, 1e-4);
  EXPECT_NEAR(predicted[0].armor.corners[0].x, 200, 1e-4);
  EXPECT_TRUE(feed(tracker, {}, 1.24).empty());
  EXPECT_TRUE(tracker.predictions(1.301).empty());
  EXPECT_TRUE(feed(tracker, {}, 1.301).empty());
  EXPECT_TRUE(feed(tracker, {measured(210)}, 1.32).empty());
  const auto reacquired = feed(tracker, {measured(210)}, 1.37);
  ASSERT_EQ(reacquired.size(), 1U);
  EXPECT_NE(reacquired[0].track_id, observed[0].track_id);
}

TEST(DigitTracker, ShortLossRecoversIdOnlyOnANewMeasurement)
{
  DigitTracker tracker;
  const auto id = confirm(tracker);
  EXPECT_TRUE(feed(tracker, {}, 1.12).empty());
  ASSERT_EQ(tracker.predictions(1.12).size(), 1U);
  const auto output = feed(tracker, {measured(204)}, 1.17);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].track_id, id);
  EXPECT_FLOAT_EQ(output[0].armor.center.x, 204);
}

TEST(DigitTracker, SuddenCyclicCornerRelabelIsRejectedWithoutCreatingAnotherTrack)
{
  for (int shift : {1, 2, 3}) {
    DigitTracker tracker;
    const auto id = confirm(tracker);
    auto flipped = measured();
    std::rotate(flipped.corners.begin(), flipped.corners.begin() + shift, flipped.corners.end());
    EXPECT_TRUE(feed(tracker, {flipped}, 1.08).empty());
    EXPECT_TRUE(feed(tracker, {flipped}, 1.14).empty());
    ASSERT_EQ(tracker.predictions(1.14).size(), 1U);
    const auto recovered = feed(tracker, {measured()}, 1.18);
    ASSERT_EQ(recovered.size(), 1U);
    EXPECT_EQ(recovered[0].track_id, id);
    EXPECT_EQ(recovered[0].armor.corners, measured().corners);
  }
}

TEST(DigitTracker, ContinuousRealRollKeepsSemanticCornersThroughAFullTurn)
{
  DigitTracker tracker;
  const auto id = confirm(tracker);
  for (int step = 1; step <= 36; ++step) {
    const auto current = measured(200 + step * 0.5f, 200, step * 10);
    const auto output = feed(tracker, {current}, 1.05 + step * 0.03);
    ASSERT_EQ(output.size(), 1U) << "at roll " << step * 10;
    EXPECT_EQ(output[0].track_id, id);
    EXPECT_EQ(output[0].armor.corners, current.corners);
  }
}

TEST(DigitTracker, AmbiguousSameNumberEncounterRequiresNewIdsAfterFreshConfirmation)
{
  DigitTracker tracker;
  EXPECT_TRUE(feed(tracker, {measured(180), measured(220)}, 1).empty());
  const auto first = feed(tracker, {measured(180), measured(220)}, 1.05);
  ASSERT_EQ(first.size(), 2U);
  EXPECT_TRUE(feed(tracker, {measured(199), measured(201)}, 1.08).empty());
  EXPECT_TRUE(tracker.predictions(1.08).empty());
  // Whether physical targets crossed or bounced is unobservable. Old IDs must
  // not claim either interpretation once the two measurements separate again.
  EXPECT_TRUE(feed(tracker, {measured(220), measured(180)}, 1.12).empty());
  const auto separate = feed(tracker, {measured(220), measured(180)}, 1.17);
  ASSERT_EQ(separate.size(), 2U);
  EXPECT_NE(separate[0].track_id, separate[1].track_id);
  for (const auto & observation : separate) {
    EXPECT_NE(observation.track_id, first[0].track_id);
    EXPECT_NE(observation.track_id, first[1].track_id);
  }
}

TEST(DigitTracker, IrregularTimesUseSecondsRatherThanFrameCountsForMotion)
{
  DigitTracker tracker;
  EXPECT_TRUE(feed(tracker, {measured(200)}, 2).empty());
  EXPECT_EQ(feed(tracker, {measured(205)}, 2.05).size(), 1U);
  EXPECT_EQ(feed(tracker, {measured(212)}, 2.12).size(), 1U);
  const auto prediction = tracker.predictions(2.16);
  ASSERT_EQ(prediction.size(), 1U);
  EXPECT_NEAR(prediction[0].armor.center.x, 216, 1e-3);
  EXPECT_EQ(feed(tracker, {measured(216)}, 2.16).size(), 1U);
}

TEST(DigitTracker, TinyPositiveTimeIntervalsCannotCreateRunawaySearchPredictions)
{
  DigitTracker tracker;
  confirm(tracker);
  ASSERT_EQ(feed(tracker, {measured(204)}, 1.050001).size(), 1U);
  const auto prediction = tracker.predictions(1.15);
  ASSERT_EQ(prediction.size(), 1U);
  EXPECT_TRUE(std::isfinite(prediction[0].armor.center.x));
  EXPECT_LT(cv::norm(prediction[0].armor.center - cv::Point2f(204, 200)), 100);
  for (const auto & corner : prediction[0].armor.corners) {
    EXPECT_TRUE(std::isfinite(corner.x));
    EXPECT_TRUE(std::isfinite(corner.y));
  }
}

TEST(DigitTracker, InvalidAndNonincreasingTimestampsClearStateAndEmitNothing)
{
  for (const double invalid :
       {0.0, -1.0, 1.05, 1.04, std::numeric_limits<double>::infinity(),
        std::numeric_limits<double>::quiet_NaN()}) {
    DigitTracker tracker;
    confirm(tracker);
    EXPECT_TRUE(feed(tracker, {measured()}, invalid).empty());
    EXPECT_TRUE(tracker.predictions(1.1).empty());
    EXPECT_TRUE(feed(tracker, {measured()}, 2).empty());
    EXPECT_EQ(feed(tracker, {measured()}, 2.05).size(), 1U);
  }
}

TEST(DigitTracker, SizeFrameAndLargeGapChangesRequireFreshConfirmation)
{
  for (int changed = 0; changed < 3; ++changed) {
    DigitTracker tracker;
    const auto id = confirm(tracker);
    const auto size = changed == 0 ? cv::Size(801, 600) : image_size;
    const auto frame = changed == 1 ? "other_camera" : "camera";
    const double time = changed == 2 ? 2.0 : 1.1;
    EXPECT_TRUE(tracker.update({measured()}, time, size, frame).empty());
    const auto output = tracker.update({measured()}, time + 0.05, size, frame);
    ASSERT_EQ(output.size(), 1U);
    EXPECT_NE(output[0].track_id, id);
  }
}

TEST(DigitTracker, ResetInvalidDimensionsAndInvalidQuadsCannotPublish)
{
  DigitTracker tracker;
  confirm(tracker);
  tracker.reset();
  EXPECT_TRUE(tracker.predictions(1.1).empty());
  EXPECT_TRUE(feed(tracker, {measured()}, 1.1).empty());
  EXPECT_TRUE(tracker.update({measured()}, 1.2, {0, 600}, "camera").empty());
  EXPECT_TRUE(tracker.predictions(1.2).empty());
  auto invalid = measured();
  invalid.corners[1].x = std::numeric_limits<float>::quiet_NaN();
  EXPECT_TRUE(feed(tracker, {invalid}, 1.3).empty());
  EXPECT_TRUE(feed(tracker, {invalid}, 1.4).empty());
  auto reflected = measured();
  std::swap(reflected.corners[0], reflected.corners[2]);
  EXPECT_TRUE(feed(tracker, {reflected}, 1.5).empty());
  EXPECT_TRUE(feed(tracker, {reflected}, 1.6).empty());
  EXPECT_TRUE(tracker.predictions(1.6).empty());
}

TEST(DigitTracker, InvalidOptionsAreRejectedInsteadOfDisablingGates)
{
  const double invalid = std::numeric_limits<double>::quiet_NaN();
  for (int field = 0; field < 10; ++field) {
    DigitTrackOptions options;
    switch (field) {
      case 0:
        options.min_observations = 1;
        break;
      case 1:
        options.confirm_time = invalid;
        break;
      case 2:
        options.loss_timeout = -1;
        break;
      case 3:
        options.reset_gap = 0;
        break;
      case 4:
        options.center_gate_px = invalid;
        break;
      case 5:
        options.center_gate_scale = 0;
        break;
      case 6:
        options.max_scale_ratio = 1;
        break;
      case 7:
        options.corner_gate_scale = -1;
        break;
      case 8:
        options.ambiguity_margin = invalid;
        break;
      case 9:
        options.prediction_horizon = -1;
        break;
    }
    EXPECT_THROW(DigitTracker{options}, std::invalid_argument) << "field " << field;
  }
}
