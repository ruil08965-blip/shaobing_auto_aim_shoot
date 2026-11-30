// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include <gtest/gtest.h>
#include <tf2/LinearMath/Quaternion.h>

#include <cmath>
#include <filesystem>
#include <limits>

#include "armor_solver/armor_tracker.hpp"
#include "rm_utils/logger/log.hpp"

namespace fyt::auto_aim
{
namespace
{
std::unique_ptr<RobotStateEKF> makeFilter(std::function<double()> dt)
{
  return std::make_unique<RobotStateEKF>(
    Predict{0.01}, Measure{}, [dt]() { return processNoise(dt(), 1, 2, 3, 4, 5, 6); },
    [](const auto &) { return (Eigen::Matrix4d::Identity() * 0.01).eval(); },
    Eigen::Matrix<double, X_N, X_N>::Identity());
}
std::unique_ptr<Tracker> makeTracker()
{
  auto tracker = std::make_unique<Tracker>(0.5, 1.0);
  tracker->tracking_thres = 0;
  tracker->lost_time_thres = 0.12;
  auto * ptr = tracker.get();
  tracker->ekf = makeFilter([ptr]() { return ptr->prediction_dt(); });
  return tracker;
}
Tracker::Armors::SharedPtr frame(double stamp, bool visible = true, double x = 3)
{
  auto msg = std::make_shared<Tracker::Armors>();
  msg->header.frame_id = "odom";
  const auto ns = static_cast<int64_t>(std::llround(stamp * 1e9));
  msg->header.stamp.sec = ns / 1000000000;
  msg->header.stamp.nanosec = ns % 1000000000;
  if (visible) {
    Tracker::Armor armor;
    armor.type = "small";
    armor.number = "3";
    armor.pose.position.x = x;
    armor.pose.position.y = 0.2;
    armor.pose.position.z = 0.3;
    armor.pose.orientation.w = 1;
    msg->armors.push_back(armor);
  }
  return msg;
}
void establish(Tracker & tracker)
{
  tracker.init(frame(1));
  tracker.update(frame(1.01));
  ASSERT_EQ(tracker.tracker_state, Tracker::TRACKING);
}
}  // namespace

TEST(TrackingRecovery, ConsecutivePredictionsAccumulateCovariance)
{
  auto filter = makeFilter([] { return 0.01; });
  Eigen::Matrix<double, X_N, 1> state = Eigen::Matrix<double, X_N, 1>::Zero();
  state(1) = 1;
  state(8) = 0.26;
  filter->reset(state);
  filter->predict();
  const auto first = filter->covariance();
  filter->predict();
  const auto second = filter->covariance();
  EXPECT_GT(second(0, 0), first(0, 0));
  EXPECT_GT(second(1, 1), first(1, 1));
  EXPECT_NEAR(second(0, 1), 2 * 0.01 + 2.0e-6, 1e-8);
}

TEST(TrackingRecovery, NewTargetResetsCovarianceButStateCorrectionPreservesIt)
{
  auto filter = makeFilter([] { return 0.01; });
  auto state = Eigen::Matrix<double, X_N, 1>::Zero().eval();
  state(8) = 0.26;
  filter->reset(state);
  for (int i = 0; i < 6; ++i) {
    filter->predict();
    filter->update(Eigen::Vector4d(-0.26, 0, 0, 0));
  }
  const auto posterior = filter->covariance();
  EXPECT_LT(posterior(0, 0), 1);
  state(0) = 5;
  filter->setState(state);
  EXPECT_TRUE(filter->covariance().isApprox(posterior));
  filter->reset(state);
  EXPECT_TRUE(filter->covariance().isIdentity());
  EXPECT_TRUE(filter->predict().isApprox(state));
}

TEST(TrackingRecovery, ProcessNoiseUsesIndependentAxisCoefficients)
{
  const auto q = processNoise(0.2, 1, 2, 7, 11, 5, 6);
  EXPECT_NEAR(q(4, 4), 0.0028, 1e-12);
  EXPECT_NEAR(q(4, 5), 0.028, 1e-12);
  EXPECT_NEAR(q(6, 7), 0.044, 1e-12);
  EXPECT_NEAR(q(7, 7), 0.44, 1e-12);
  EXPECT_TRUE(q.isApprox(q.transpose()));
}

TEST(TrackingRecovery, ShortMissingFramesResumeWithoutInitialConfirmation)
{
  auto tracker = makeTracker();
  establish(*tracker);
  tracker->update(frame(1.03, false));
  ASSERT_EQ(tracker->tracker_state, Tracker::TEMP_LOST);
  EXPECT_TRUE(tracker->diagnostic.prediction_only);
  EXPECT_FALSE(tracker->diagnostic.measurement_matched);
  tracker->update(frame(1.08, false));
  tracker->update(frame(1.10, true, 3.04));
  EXPECT_EQ(tracker->tracker_state, Tracker::TRACKING);
  EXPECT_TRUE(tracker->diagnostic.measurement_matched);
  EXPECT_TRUE(tracker->diagnostic.resumed);
}

TEST(TrackingRecovery, TimeoutDependsOnElapsedTimeRatherThanFrameCount)
{
  for (const auto & stamps :
       {std::vector<double>{1.02, 1.04, 1.08, 1.14}, std::vector<double>{1.10, 1.14}}) {
    auto tracker = makeTracker();
    establish(*tracker);
    for (const double stamp : stamps) tracker->update(frame(stamp, false));
    EXPECT_EQ(tracker->tracker_state, Tracker::LOST);
    EXPECT_EQ(tracker->diagnostic.reason, rm_interfaces::msg::TrackerDiagnostics::TIMEOUT);
  }
}

TEST(TrackingRecovery, LateMeasurementStartsFreshConfirmationAndClearsVelocity)
{
  auto tracker = makeTracker();
  establish(*tracker);
  tracker->target_state(1) = 10;
  tracker->ekf->setState(tracker->target_state);
  tracker->update(frame(1.15, true, 4));
  EXPECT_EQ(tracker->tracker_state, Tracker::DETECTING);
  EXPECT_EQ(tracker->diagnostic.reason, rm_interfaces::msg::TrackerDiagnostics::TIMEOUT);
  EXPECT_DOUBLE_EQ(tracker->target_state(1), 0);
  EXPECT_TRUE(tracker->ekf->covariance().isIdentity());
  EXPECT_FALSE(tracker->diagnostic.resumed);
}

TEST(TrackingRecovery, InvalidTimestampsClearTrackingAndLongGapReinitializes)
{
  for (const double stamp : {1.01, 1.0, 0.0}) {
    auto tracker = makeTracker();
    establish(*tracker);
    tracker->update(frame(stamp));
    EXPECT_EQ(tracker->tracker_state, Tracker::LOST);
    EXPECT_EQ(tracker->diagnostic.reason, rm_interfaces::msg::TrackerDiagnostics::INVALID_TIME);
    EXPECT_FALSE(tracker->diagnostic.measurement_matched);
  }
  auto tracker = makeTracker();
  establish(*tracker);
  tracker->lost_time_thres = 1;
  tracker->update(frame(1.4));
  EXPECT_EQ(tracker->tracker_state, Tracker::DETECTING);
  EXPECT_EQ(tracker->diagnostic.reason, rm_interfaces::msg::TrackerDiagnostics::GAP_RESET);
  EXPECT_TRUE(tracker->ekf->covariance().isIdentity());
}

TEST(TrackingRecovery, InvalidMeasurementsDoNotPoisonFilterOrRefreshTrack)
{
  auto tracker = makeTracker();
  establish(*tracker);
  auto msg = frame(1.03);
  msg->armors[0].pose.position.x = std::numeric_limits<double>::quiet_NaN();
  tracker->update(msg);
  EXPECT_EQ(tracker->tracker_state, Tracker::TEMP_LOST);
  EXPECT_FALSE(tracker->diagnostic.measurement_matched);
  EXPECT_TRUE(tracker->target_state.allFinite());
  tracker->update(frame(1.04));
  EXPECT_TRUE(tracker->diagnostic.resumed);
  EXPECT_TRUE(tracker->ekf->covariance().allFinite());
}

TEST(TrackingRecovery, ArmorJumpCorrectionIsNotReportedAsPurePrediction)
{
  logger::LoggerPool::registerLogger(
    "armor_solver", (std::filesystem::temp_directory_path() / "tracking_recovery_test").string(),
    logger::LogLevel::ERROR);
  auto tracker = makeTracker();
  establish(*tracker);
  auto msg = frame(1.03);
  msg->armors[0].pose.orientation.z = std::sin(0.6);
  msg->armors[0].pose.orientation.w = std::cos(0.6);
  tracker->update(msg);
  EXPECT_EQ(tracker->diagnostic.reason, rm_interfaces::msg::TrackerDiagnostics::ARMOR_JUMP);
  EXPECT_FALSE(tracker->diagnostic.measurement_matched);
  EXPECT_FALSE(tracker->diagnostic.prediction_only);
}

TEST(TrackingRecovery, PhysicalVelocityClampPreventsRunawayExtrapolation)
{
  auto tracker = makeTracker();
  establish(*tracker);
  tracker->target_state(1) = 40.0;
  tracker->target_state(3) = -35.0;
  tracker->target_state(5) = 20.0;
  tracker->target_state(7) = 80.0;
  tracker->ekf->setState(tracker->target_state);
  tracker->update(frame(1.02, false));
  EXPECT_LE(std::abs(tracker->target_state(1)), tracker->max_linear_velocity + 1e-9);
  EXPECT_LE(std::abs(tracker->target_state(3)), tracker->max_linear_velocity + 1e-9);
  EXPECT_LE(std::abs(tracker->target_state(5)), tracker->max_z_velocity + 1e-9);
  EXPECT_LE(std::abs(tracker->target_state(7)), tracker->max_angular_velocity + 1e-9);
}

TEST(TrackingRecovery, SteepPitchRollAndInvertedNormalNeverPushRobotCenterTowardOrigin)
{
  auto tracker = makeTracker();
  // 1. Steep pitch (+75 deg) + roll (+40 deg) + yaw (+12 deg): normal projection col(0) extracts
  //    exact +12 deg yaw without Euler roll/pitch coupling, keeping xc > xa.
  auto msg1 = frame(1.0);
  msg1->armors[0].pose.position.x = 1.2;
  msg1->armors[0].pose.position.y = 0.0;
  msg1->armors[0].pose.position.z = 0.8;
  tf2::Quaternion q_steep;
  q_steep.setRPY(40.0 * M_PI / 180.0, 75.0 * M_PI / 180.0, 12.0 * M_PI / 180.0);
  msg1->armors[0].pose.orientation.x = q_steep.x();
  msg1->armors[0].pose.orientation.y = q_steep.y();
  msg1->armors[0].pose.orientation.z = q_steep.z();
  msg1->armors[0].pose.orientation.w = q_steep.w();
  tracker->init(msg1);
  EXPECT_NEAR(tracker->target_state(6), 12.0 * M_PI / 180.0, 1e-4);
  EXPECT_GT(tracker->target_state(0), 1.2);

  // 2. Pathological 180-deg inverted normal at x=+1.2m (facing away from origin): outward guard
  //    flips normal back away from origin so xc stays > 1.2m instead of pushing toward gimbal!
  auto msg_inv = frame(2.0);
  msg_inv->armors[0].pose.position.x = 1.2;
  msg_inv->armors[0].pose.position.y = 0.0;
  tf2::Quaternion q_inv;
  q_inv.setRPY(0.0, 0.0, M_PI);
  msg_inv->armors[0].pose.orientation.x = q_inv.x();
  msg_inv->armors[0].pose.orientation.y = q_inv.y();
  msg_inv->armors[0].pose.orientation.z = q_inv.z();
  msg_inv->armors[0].pose.orientation.w = q_inv.w();
  tracker->init(msg_inv);
  EXPECT_GT(tracker->target_state(0), 1.2);
}
}  // namespace fyt::auto_aim
