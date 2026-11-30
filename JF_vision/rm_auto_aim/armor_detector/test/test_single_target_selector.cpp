// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

#include "armor_detector/single_target_selector.hpp"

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
const cv::Size image_size(800, 600);
Armor measured(float x = 200, float y = 200, float confidence = 0.9f, float scale = 1)
{
  Armor armor;
  armor.center = {x, y};
  armor.number = "3";
  armor.confidence = confidence;
  armor.pose_points_valid = true;
  const std::array<cv::Point2f, 4> offsets{{{-20, 35}, {-20, -35}, {20, -35}, {20, 35}}};
  for (size_t i = 0; i < 4; ++i) armor.corners[i] = armor.center + offsets[i] * scale;
  return armor;
}
std::vector<Armor> feed(
  SingleTargetSelector & selector, const std::vector<Armor> & candidates, double stamp)
{
  return selector.select(candidates, stamp, image_size, "camera");
}
void confirm(SingleTargetSelector & selector, const Armor & armor = measured())
{
  EXPECT_TRUE(feed(selector, {armor}, 1.0).empty());
  EXPECT_EQ(feed(selector, {armor}, 1.05).size(), 1U);
}
}  // namespace

TEST(SingleTargetSelector, ChoosesConfidenceInsteadOfLargestAreaFromMultipleCandidates)
{
  SingleTargetSelector selector(confirmationOptions());
  const auto best = measured(200, 200, 0.97f);
  const auto largest = measured(500, 300, 0.88f, 2);
  EXPECT_TRUE(feed(selector, {largest, best}, 1).empty());
  const auto output = feed(selector, {best, largest}, 1.05);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].center, best.center);
}

TEST(SingleTargetSelector, RequiresCountAndElapsedTimeOfConsecutiveMeasurements)
{
  auto options = confirmationOptions();
  options.min_observations = 3;
  SingleTargetSelector selector(options);
  EXPECT_TRUE(feed(selector, {measured()}, 1).empty());
  EXPECT_TRUE(feed(selector, {measured()}, 1.01).empty());
  EXPECT_TRUE(feed(selector, {measured()}, 1.02).empty());
  EXPECT_EQ(feed(selector, {measured()}, 1.05).size(), 1U);
}

TEST(SingleTargetSelector, PrefersExistingLocationOverFarHigherConfidenceBackground)
{
  SingleTargetSelector selector(confirmationOptions());
  confirm(selector);
  const auto old_target = measured(206, 204, 0.86f);
  const auto background = measured(600, 200, 0.99f, 2);
  const auto output = feed(selector, {background, old_target}, 1.10);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].center, old_target.center);
}

TEST(SingleTargetSelector, InvalidCandidatesNeverProduceOutput)
{
  SingleTargetSelector selector(confirmationOptions());
  auto nan_corner = measured();
  nan_corner.corners[0].x = std::numeric_limits<float>::quiet_NaN();
  auto crossed = measured();
  std::swap(crossed.corners[0], crossed.corners[1]);
  auto nan_confidence = measured();
  nan_confidence.confidence = std::numeric_limits<float>::infinity();
  auto negative_confidence = measured();
  negative_confidence.confidence = -1;
  auto impossible_confidence = measured();
  impossible_confidence.confidence = 2;
  auto collapsed = measured();
  collapsed.corners.fill(collapsed.center);
  const std::vector<Armor> invalid{
    nan_corner, crossed, nan_confidence, negative_confidence, impossible_confidence, collapsed};
  EXPECT_TRUE(feed(selector, invalid, 1).empty());
  EXPECT_TRUE(feed(selector, invalid, 1.05).empty());
  EXPECT_TRUE(feed(selector, {}, 1.10).empty());
}

TEST(SingleTargetSelector, BriefLossRetainsLockWithoutPublishingOrRenewingIt)
{
  SingleTargetSelector selector(confirmationOptions());
  confirm(selector);
  const auto background = measured(600, 200, 0.99f);
  EXPECT_TRUE(feed(selector, {background}, 1.10).empty());
  EXPECT_TRUE(feed(selector, {}, 1.20).empty());
  ASSERT_EQ(feed(selector, {measured(205)}, 1.24).size(), 1U);
  EXPECT_TRUE(feed(selector, {background}, 1.30).empty());
  EXPECT_TRUE(feed(selector, {background}, 1.40).empty());
  // Expiry is measured from 1.24, not from either missing frame.
  EXPECT_TRUE(feed(selector, {background}, 1.50).empty());
  const auto output = feed(selector, {background}, 1.55);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].center, background.center);
}

TEST(SingleTargetSelector, AnyTentativeMissRestartsConsecutiveConfirmation)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured()}, 1).empty());
  EXPECT_TRUE(feed(selector, {}, 1.05).empty());
  EXPECT_TRUE(feed(selector, {measured()}, 1.10).empty());
  EXPECT_TRUE(feed(selector, {measured()}, 1.12).empty());
  EXPECT_EQ(feed(selector, {measured()}, 1.15).size(), 1U);
}

TEST(SingleTargetSelector, TentativeLocationChangeOrAmbiguityRestartsConfirmation)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured()}, 1).empty());
  EXPECT_TRUE(feed(selector, {measured(600)}, 1.05).empty());
  EXPECT_TRUE(feed(selector, {measured(598), measured(602)}, 1.10).empty());
  EXPECT_TRUE(feed(selector, {measured(600)}, 1.15).empty());
  EXPECT_EQ(feed(selector, {measured(600)}, 1.20).size(), 1U);
}

TEST(SingleTargetSelector, EqualNearbyAssociationsAreRejectedAndDoNotRenewLock)
{
  SingleTargetSelector selector(confirmationOptions());
  confirm(selector);
  EXPECT_TRUE(feed(selector, {measured(198), measured(202)}, 1.10).empty());
  EXPECT_TRUE(feed(selector, {measured(198), measured(202)}, 1.20).empty());
  EXPECT_TRUE(feed(selector, {measured(198)}, 1.31).empty());
  EXPECT_EQ(feed(selector, {measured(198)}, 1.36).size(), 1U);
}

TEST(SingleTargetSelector, SemanticNumberAndScaleChangesCannotStealLock)
{
  SingleTargetSelector selector(confirmationOptions());
  confirm(selector);
  auto other_number = measured();
  other_number.number = "4";
  EXPECT_TRUE(feed(selector, {other_number, measured(200, 200, 0.99f, 2)}, 1.10).empty());
  EXPECT_EQ(feed(selector, {measured(204)}, 1.15).size(), 1U);
}

TEST(SingleTargetSelector, RejectsSemanticCornerCyclicJumpAndAllowsModestRotation)
{
  SingleTargetSelector selector(confirmationOptions());
  confirm(selector);
  auto relabelled = measured();
  std::rotate(relabelled.corners.begin(), relabelled.corners.begin() + 1, relabelled.corners.end());
  EXPECT_TRUE(feed(selector, {relabelled}, 1.10).empty());
  auto rotated = measured(205);
  const double angle = 15 * CV_PI / 180;
  for (auto & p : rotated.corners) {
    const auto q = p - rotated.center;
    p = rotated.center + cv::Point2f(
                           std::cos(angle) * q.x - std::sin(angle) * q.y,
                           std::sin(angle) * q.x + std::cos(angle) * q.y);
  }
  EXPECT_EQ(feed(selector, {rotated}, 1.15).size(), 1U);
}

TEST(SingleTargetSelector, FreshCoordinatesAndPoseValidityAreCopiedExactly)
{
  SingleTargetSelector selector(confirmationOptions());
  confirm(selector);
  auto fresh = measured(207.25f, 198.75f, 0.913f, 1.08f);
  fresh.corners[0].x += 1.25f;
  fresh.pose_points_valid = true;
  fresh.quarter_turns_ccw = 2;
  fresh.classfication_result = "fresh result";
  const auto output = feed(selector, {fresh}, 1.10);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].corners, fresh.corners);
  EXPECT_EQ(output[0].center, fresh.center);
  EXPECT_FLOAT_EQ(output[0].confidence, fresh.confidence);
  EXPECT_EQ(output[0].pose_points_valid, fresh.pose_points_valid);
  EXPECT_EQ(output[0].quarter_turns_ccw, fresh.quarter_turns_ccw);
  EXPECT_EQ(output[0].classfication_result, fresh.classfication_result);
}

TEST(SingleTargetSelector, CandidateWithoutMeasuredPosePointsCannotConfirmOrRefreshLock)
{
  SingleTargetSelector selector(confirmationOptions());
  auto prediction = measured();
  prediction.pose_points_valid = false;
  EXPECT_TRUE(feed(selector, {prediction}, 1).empty());
  EXPECT_TRUE(feed(selector, {prediction}, 1.05).empty());
  EXPECT_TRUE(feed(selector, {measured()}, 1.10).empty());
  EXPECT_EQ(feed(selector, {measured()}, 1.15).size(), 1U);
  EXPECT_TRUE(feed(selector, {prediction}, 1.20).empty());
  EXPECT_TRUE(feed(selector, {measured()}, 1.41).empty());
}

TEST(SingleTargetSelector, TimestampErrorsResetAndRequireFreshConfirmation)
{
  for (const double bad :
       {0.0, -1.0, 1.05, 1.0, std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity()}) {
    SingleTargetSelector selector(confirmationOptions());
    confirm(selector);
    EXPECT_TRUE(feed(selector, {measured()}, bad).empty());
    EXPECT_TRUE(feed(selector, {measured()}, 2.0).empty());
    EXPECT_EQ(feed(selector, {measured()}, 2.05).size(), 1U);
  }
}

TEST(SingleTargetSelector, NonpositiveInitialStampCannotStartConfirmation)
{
  for (const double bad : {0.0, -1.0}) {
    auto options = confirmationOptions();
    options.lost_timeout = 2;
    SingleTargetSelector selector(options);
    EXPECT_TRUE(feed(selector, {measured()}, bad).empty());
    EXPECT_TRUE(feed(selector, {measured()}, 0.01).empty());
    EXPECT_EQ(feed(selector, {measured()}, 0.06).size(), 1U);
  }
}

TEST(SingleTargetSelector, ImageOrFrameChangeResetsAndStartsFreshConfirmation)
{
  SingleTargetSelector selector(confirmationOptions());
  confirm(selector);
  EXPECT_TRUE(selector.select({measured()}, 1.1, {640, 480}, "camera").empty());
  EXPECT_EQ(selector.select({measured()}, 1.15, {640, 480}, "camera").size(), 1U);
  EXPECT_TRUE(selector.select({measured()}, 1.2, {640, 480}, "other_camera").empty());
  EXPECT_EQ(selector.select({measured()}, 1.25, {640, 480}, "other_camera").size(), 1U);
  EXPECT_TRUE(selector.select({measured()}, 1.3, {0, 480}, "other_camera").empty());
  EXPECT_TRUE(selector.select({measured()}, 1.35, {640, 480}, "other_camera").empty());
}

TEST(SingleTargetSelector, InvalidOptionsAreRejected)
{
  auto options = confirmationOptions();
  options.min_observations = 0;
  EXPECT_THROW(SingleTargetSelector{options}, std::invalid_argument);
  options = {};
  options.max_scale_ratio = 1;
  EXPECT_THROW(SingleTargetSelector{options}, std::invalid_argument);
  options = {};
  options.ambiguity_margin = std::numeric_limits<double>::quiet_NaN();
  EXPECT_THROW(SingleTargetSelector{options}, std::invalid_argument);
}

TEST(SingleTargetSelector, EstablishedMotionAssociatesBeyondPreviousPositionGate)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  // The old gate is about 60px. These measured steps are 72px, but agree
  // with the previously observed 800px/s motion at the image timestamps.
  for (int step = 1; step <= 4; ++step) {
    const auto fresh = measured(240 + 72 * step);
    const auto output = feed(selector, {fresh}, 1.05 + 0.09 * step);
    ASSERT_EQ(output.size(), 1U) << "motion step " << step;
    EXPECT_EQ(output[0].center, fresh.center);
  }
}

TEST(SingleTargetSelector, ShortMissingFramesReconnectToFreshMovingMeasurement)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  EXPECT_TRUE(feed(selector, {}, 1.075).empty());
  EXPECT_TRUE(feed(selector, {}, 1.10).empty());
  const auto fresh = measured(312);
  const auto output = feed(selector, {fresh}, 1.14);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].corners, fresh.corners);
  EXPECT_TRUE(output[0].pose_points_valid);
}

TEST(SingleTargetSelector, ImageTimeIntervalsDeterminePredictionInBothAxes)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200, 200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(230, 230)}, 1.05).size(), 1U);
  for (const double stamp : {1.07, 1.10, 1.19, 1.23}) {
    const float coordinate = 200 + 600 * (stamp - 1.0);
    const auto fresh = measured(coordinate, coordinate);
    const auto output = feed(selector, {fresh}, stamp);
    ASSERT_EQ(output.size(), 1U) << "image stamp " << stamp;
    EXPECT_EQ(output[0].center, fresh.center);
  }
}

TEST(SingleTargetSelector, PredictedLocationWinsOverOldLocationAndFarHighConfidenceBackground)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  const auto fresh = measured(312, 200, 0.86f);
  const auto old_location = measured(240, 200, 0.999f);
  const auto far_background = measured(650, 200, 0.999f);
  const auto output = feed(selector, {far_background, old_location, fresh}, 1.14);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].center, fresh.center);
}

TEST(SingleTargetSelector, MotionPredictionDoesNotRelaxNumberOrSemanticCornerChecks)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  auto other_number = measured(312);
  other_number.number = "4";
  auto relabelled = measured(312);
  std::rotate(relabelled.corners.begin(), relabelled.corners.begin() + 1, relabelled.corners.end());
  EXPECT_TRUE(feed(selector, {other_number, relabelled}, 1.14).empty());
  EXPECT_EQ(feed(selector, {measured(316)}, 1.145).size(), 1U);
}

TEST(SingleTargetSelector, AbruptStopCanReconnectNearLastMeasuredLocation)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  ASSERT_EQ(feed(selector, {measured(280)}, 1.10).size(), 1U);
  for (const double stamp : {1.15, 1.20, 1.25}) {
    const auto output = feed(selector, {measured(280)}, stamp);
    ASSERT_EQ(output.size(), 1U);
    EXPECT_EQ(output[0].center, measured(280).center);
  }
}

TEST(SingleTargetSelector, AbruptReversalUsesBoundedPreviousPositionFallback)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  ASSERT_EQ(feed(selector, {measured(280)}, 1.10).size(), 1U);
  for (int step = 1; step <= 3; ++step) {
    const auto fresh = measured(280 - 40 * step);
    const auto output = feed(selector, {fresh}, 1.10 + 0.05 * step);
    ASSERT_EQ(output.size(), 1U);
    EXPECT_EQ(output[0].center, fresh.center);
  }
}

TEST(SingleTargetSelector, PredictionIsNotExtrapolatedPastHorizon)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  // Still within identity retention, but beyond the 0.10s prediction horizon.
  // An 800px/s line must not authorize a 96px jump after that horizon.
  EXPECT_TRUE(feed(selector, {measured(336)}, 1.17).empty());
}

TEST(SingleTargetSelector, LostTrackDoesNotPublishPredictionsOrExtendItsOwnLifetime)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  for (const double stamp : {1.075, 1.10, 1.14, 1.20, 1.29})
    EXPECT_TRUE(feed(selector, {}, stamp).empty());
  const auto new_target = measured(600);
  EXPECT_TRUE(feed(selector, {new_target}, 1.31).empty());
  const auto confirmed = feed(selector, {new_target}, 1.36);
  ASSERT_EQ(confirmed.size(), 1U);
  EXPECT_EQ(confirmed[0].center, new_target.center);
  const auto output = feed(selector, {measured(600), measured(640, 200, 0.999f)}, 1.41);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].center, new_target.center);
}

TEST(SingleTargetSelector, MovingOutputPreservesFreshCornersAndClassificationExactly)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  auto fresh = measured(312, 201.25f, 0.913f, 1.03f);
  fresh.corners[0].x += 1.25f;
  fresh.quarter_turns_ccw = 1;
  fresh.classfication_result = "measured moving digit";
  const auto output = feed(selector, {fresh}, 1.14);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].center, fresh.center);
  EXPECT_EQ(output[0].corners, fresh.corners);
  EXPECT_FLOAT_EQ(output[0].confidence, fresh.confidence);
  EXPECT_TRUE(output[0].pose_points_valid);
  EXPECT_EQ(output[0].quarter_turns_ccw, fresh.quarter_turns_ccw);
  EXPECT_EQ(output[0].classfication_result, fresh.classfication_result);
}

TEST(SingleTargetSelector, DisablingMotionRestoresPreviousPositionGate)
{
  auto options = confirmationOptions();
  options.motion_enabled = false;
  SingleTargetSelector selector(options);
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  EXPECT_TRUE(feed(selector, {measured(312)}, 1.14).empty());
}

TEST(SingleTargetSelector, InitialFastAppearanceCannotSkipStrictConfirmation)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  EXPECT_TRUE(feed(selector, {measured(312)}, 1.05).empty());
  EXPECT_EQ(feed(selector, {measured(312)}, 1.10).size(), 1U);
}

TEST(SingleTargetSelector, ExplicitResetClearsMotionBeforeNewConfirmation)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  selector.reset();
  EXPECT_TRUE(feed(selector, {measured(500)}, 2.0).empty());
  ASSERT_EQ(feed(selector, {measured(500)}, 2.05).size(), 1U);
  const auto output = feed(selector, {measured(500), measured(540, 200, 0.999f)}, 2.10);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].center, measured(500).center);
}

TEST(SingleTargetSelector, InvalidMotionOptionsAreRejected)
{
  using Member = double SingleTargetOptions::*;
  const std::array<Member, 4> members{
    &SingleTargetOptions::prediction_horizon, &SingleTargetOptions::max_prediction_scale,
    &SingleTargetOptions::measurement_noise_px, &SingleTargetOptions::acceleration_noise};
  for (const auto member : members) {
    for (const double invalid :
         {0.0, -1.0, std::numeric_limits<double>::quiet_NaN(),
          std::numeric_limits<double>::infinity()}) {
      auto options = confirmationOptions();
      options.*member = invalid;
      EXPECT_THROW(SingleTargetSelector{options}, std::invalid_argument);
    }
  }
}

TEST(SingleTargetSelector, HighSpeedLongGapCannotAuthorizeUnboundedPrediction)
{
  auto options = confirmationOptions();
  options.confirm_time = 0.005;
  SingleTargetSelector selector(options);
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.01).size(), 1U);
  // Real observations established 4000px/s. The unbounded 90ms prediction
  // would be x=600, beyond two quad diagonals plus the local matching gate.
  EXPECT_TRUE(feed(selector, {measured(600)}, 1.10).empty());
}

TEST(SingleTargetSelector, AmbiguousPredictedMatchesCannotRefreshLockLifetime)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  EXPECT_TRUE(feed(selector, {measured(310), measured(314)}, 1.14).empty());
  for (const double stamp : {1.20, 1.29})
    EXPECT_TRUE(feed(selector, {measured(238), measured(242)}, stamp).empty());
  // Expiry is still counted from the last accepted measurement at 1.05.
  EXPECT_TRUE(feed(selector, {measured(440)}, 1.31).empty());
  EXPECT_EQ(feed(selector, {measured(440)}, 1.36).size(), 1U);
}

TEST(SingleTargetSelector, TimestampRollbackAndFrameChangeClearEstablishedVelocity)
{
  for (const bool change_frame : {false, true}) {
    SingleTargetSelector selector(confirmationOptions());
    EXPECT_TRUE(feed(selector, {measured(200)}, 1.0).empty());
    ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
    const std::string next_frame = change_frame ? "another_camera" : "camera";
    if (!change_frame) {
      EXPECT_TRUE(feed(selector, {measured(500)}, 1.0).empty());
    }
    EXPECT_TRUE(selector.select({measured(500)}, 1.10, image_size, next_frame).empty());
    ASSERT_EQ(selector.select({measured(500)}, 1.15, image_size, next_frame).size(), 1U);
    const auto output =
      selector.select({measured(500), measured(540, 200, 0.999f)}, 1.20, image_size, next_frame);
    ASSERT_EQ(output.size(), 1U);
    EXPECT_EQ(output[0].center, measured(500).center);
  }
}

TEST(SingleTargetSelector, MissingFrameRecoversFreshMeasurementWithinBoundedRecoveryWindow)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1).empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::CONFIRMING);
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  EXPECT_TRUE(feed(selector, {}, 1.10).empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::NO_CANDIDATES);
  EXPECT_TRUE(selector.diagnostic().lock_retained);
  // At 800px/s the current target is x=360. The recovery center stops at
  // x=320 (100ms horizon), while the retained identity is 150ms old.
  const auto fresh = measured(360);
  const auto output = feed(selector, {fresh}, 1.20);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].corners, fresh.corners);
  EXPECT_TRUE(output[0].pose_points_valid);
  EXPECT_TRUE(selector.diagnostic().resumed);
  EXPECT_TRUE(selector.diagnostic().prediction_used);
  EXPECT_NEAR(selector.diagnostic().age, 0.15, 1e-9);
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::SELECTED);
}

TEST(SingleTargetSelector, RecoveryRejectsMultiplePlausibleCandidatesAndDoesNotExtendLifetime)
{
  SingleTargetSelector selector(confirmationOptions());
  EXPECT_TRUE(feed(selector, {measured(200)}, 1).empty());
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  EXPECT_TRUE(feed(selector, {}, 1.10).empty());
  EXPECT_TRUE(feed(selector, {measured(320), measured(360)}, 1.20).empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::AMBIGUOUS);
  EXPECT_FALSE(selector.diagnostic().resumed);
  EXPECT_TRUE(feed(selector, {measured(416)}, 1.27).empty());
  EXPECT_FALSE(selector.diagnostic().prediction_used);
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::ASSOCIATION_REJECTED);
  EXPECT_TRUE(feed(selector, {measured(440)}, 1.31).empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::CONFIRMING);
  EXPECT_EQ(feed(selector, {measured(440)}, 1.36).size(), 1U);
  EXPECT_FALSE(selector.diagnostic().resumed);
}

TEST(SingleTargetSelector, DiagnosticSeparatesInvalidGeometryAssociationAndAmbiguity)
{
  SingleTargetSelector selector(confirmationOptions());
  confirm(selector);
  auto invalid = measured();
  invalid.pose_points_valid = false;
  EXPECT_TRUE(feed(selector, {invalid}, 1.08).empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::INVALID_CANDIDATES);
  EXPECT_EQ(selector.diagnostic().valid_candidates, 0U);
  EXPECT_TRUE(feed(selector, {measured(600)}, 1.10).empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::ASSOCIATION_REJECTED);
  EXPECT_EQ(selector.diagnostic().association_rejections, 1U);
  EXPECT_TRUE(feed(selector, {measured(198), measured(202)}, 1.12).empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::AMBIGUOUS);
  EXPECT_TRUE(feed(selector, {measured()}, 1.12).empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::INVALID_CONTEXT);
}

TEST(SingleTargetSelector, FrameContextResetIsReportedAndRequiresFreshConfirmation)
{
  SingleTargetSelector selector(confirmationOptions());
  confirm(selector);
  EXPECT_TRUE(selector.select({measured()}, 1.10, image_size, "another_camera").empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::INVALID_CONTEXT);
  EXPECT_FALSE(selector.diagnostic().lock_retained);
  EXPECT_EQ(selector.select({measured()}, 1.15, image_size, "another_camera").size(), 1U);
}

TEST(SingleTargetSelector, RecoveryWindowMustFitBetweenPredictionHorizonAndIdentityTimeout)
{
  for (const double window : {0.0, 0.05, 0.30, std::numeric_limits<double>::quiet_NaN()}) {
    auto options = confirmationOptions();
    options.recovery_timeout = window;
    EXPECT_THROW(SingleTargetSelector{options}, std::invalid_argument);
  }
}

TEST(SingleFrameSelection, SingleTargetReturnsOriginalFirstMeasurement)
{
  SingleTargetSelector selector;
  const auto fresh = measured(200, 230, 0.86f);
  const auto output = feed(selector, {fresh}, 1.0);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].corners, fresh.corners);
  EXPECT_EQ(output[0].center, fresh.center);
  EXPECT_FLOAT_EQ(output[0].confidence, fresh.confidence);
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::SELECTED);
  EXPECT_FALSE(selector.diagnostic().prediction_used);
}

TEST(SingleFrameSelection, MotionAndRecoveryStillUseFreshMeasurements)
{
  SingleTargetSelector selector;
  ASSERT_EQ(feed(selector, {measured(200)}, 1.0).size(), 1U);
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  EXPECT_TRUE(feed(selector, {}, 1.10).empty());
  const auto fresh = measured(360);
  const auto output = feed(selector, {fresh}, 1.20);
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].corners, fresh.corners);
  EXPECT_TRUE(selector.diagnostic().prediction_used);
  EXPECT_TRUE(selector.diagnostic().resumed);
}

TEST(SingleFrameSelection, ExpiredOrResetTargetsReturnWithoutAnotherConfirmation)
{
  SingleTargetSelector selector;
  ASSERT_EQ(feed(selector, {measured(200)}, 1.0).size(), 1U);
  ASSERT_EQ(feed(selector, {measured(240)}, 1.05).size(), 1U);
  EXPECT_TRUE(feed(selector, {}, 1.31).empty());
  ASSERT_EQ(feed(selector, {measured(700)}, 1.32).size(), 1U);
  EXPECT_FALSE(selector.diagnostic().prediction_used);
  EXPECT_FALSE(selector.diagnostic().resumed);
  selector.reset();
  ASSERT_EQ(feed(selector, {measured(300)}, 2.0).size(), 1U);
  const auto changed = measured(310);
  const auto output = selector.select({changed}, 2.01, {640, 480}, "other_camera");
  ASSERT_EQ(output.size(), 1U);
  EXPECT_EQ(output[0].corners, changed.corners);
  EXPECT_FALSE(selector.diagnostic().prediction_used);
}

TEST(SingleFrameSelection, InvalidMeasurementsAndTimestampsStillProduceNothing)
{
  SingleTargetSelector selector;
  auto invalid = measured();
  invalid.pose_points_valid = false;
  EXPECT_TRUE(feed(selector, {invalid}, 1.0).empty());
  ASSERT_EQ(feed(selector, {measured()}, 1.001).size(), 1U);
  EXPECT_TRUE(feed(selector, {measured()}, 1.001).empty());
  EXPECT_EQ(selector.diagnostic().status, SelectionDiagnostic::INVALID_CONTEXT);
  ASSERT_EQ(feed(selector, {measured()}, 1.002).size(), 1U);
  invalid = measured();
  invalid.corners[0].x = std::numeric_limits<float>::quiet_NaN();
  EXPECT_TRUE(feed(selector, {invalid}, 1.003).empty());
}

TEST(SingleFrameSelection, ZeroConfirmationTimeIsValidButInvalidTimesAreRejected)
{
  SingleTargetOptions options;
  options.min_observations = 1;
  options.confirm_time = 0;
  EXPECT_NO_THROW(SingleTargetSelector{options});
  for (const double invalid :
       {-0.01, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
    options.confirm_time = invalid;
    EXPECT_THROW(SingleTargetSelector{options}, std::invalid_argument);
  }
}

TEST(SingleTargetSelector, CameraRotationCompensationRetainsLockDuringFastGimbalSwing)
{
  const std::array<double, 9> k{1000.0, 0.0, 400.0, 0.0, 1000.0, 300.0, 0.0, 0.0, 1.0};
  const std::array<cv::Vec3d, 4> world_quad{{
    {-0.04, 0.07, 2.0},
    {-0.04, -0.07, 2.0},
    {0.04, -0.07, 2.0},
    {0.04, 0.07, 2.0},
  }};
  auto projectAtYaw = [&](double yaw_deg) {
    const double rad = yaw_deg * 3.14159265358979323846 / 180.0;
    const double c = std::cos(rad), s = std::sin(rad);
    const cv::Matx33d r_world_cam(c, 0.0, s, 0.0, 1.0, 0.0, -s, 0.0, c);
    const auto ctx = makeCameraRotationContext(k, r_world_cam);
    Armor armor;
    armor.number = "3";
    armor.confidence = 0.95f;
    armor.pose_points_valid = true;
    cv::Point2f center(0, 0);
    for (size_t i = 0; i < 4; ++i) {
      const cv::Vec3d p_cam = r_world_cam.t() * world_quad[i];
      const cv::Vec3d uvw = ctx.k * (p_cam * (1.0 / p_cam[2]));
      armor.corners[i] = {static_cast<float>(uvw[0]), static_cast<float>(uvw[1])};
      center += armor.corners[i];
    }
    armor.center = center * 0.25f;
    return std::pair<Armor, CameraRotationContext>{armor, ctx};
  };

  SingleTargetSelector compensated;
  SingleTargetSelector uncompensated;
  const auto [f0, ctx0] = projectAtYaw(0.0);
  const auto [f1, ctx1] = projectAtYaw(12.0);  // ~212 px instant shift (exceeds ~60px pixel gate)
  ASSERT_GT(cv::norm(f1.center - f0.center), 200.0);

  ASSERT_EQ(compensated.select({f0}, 1.0, image_size, "camera", ctx0).size(), 1U);
  ASSERT_EQ(uncompensated.select({f0}, 1.0, image_size, "camera").size(), 1U);

  const auto out_comp = compensated.select({f1}, 1.01, image_size, "camera", ctx1);
  ASSERT_EQ(out_comp.size(), 1U);
  EXPECT_EQ(compensated.diagnostic().status, SelectionDiagnostic::SELECTED);
  EXPECT_TRUE(compensated.diagnostic().lock_retained);

  // Without rotation compensation, the same 12-deg gimbal swing drops lock.
  EXPECT_TRUE(uncompensated.select({f1}, 1.01, image_size, "camera").empty());
  EXPECT_EQ(uncompensated.diagnostic().status, SelectionDiagnostic::ASSOCIATION_REJECTED);
}
