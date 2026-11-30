// Copyright 2026. Licensed under the Apache License 2.0.
//
// 阶段2回归：解算侧 NIS 创新门控与 ArmorJump 加固。
// 覆盖：EKF 门控数值行为、默认关闭保持原路径、异常测量不写入状态、
// 门控关闭后可恢复、换板跳变的位置/角度守卫，以及可选关闭守卫的对照。

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <functional>
#include <limits>
#include <memory>

#include "armor_solver/armor_tracker.hpp"
#include "rm_utils/logger/log.hpp"

namespace fyt::auto_aim
{
namespace
{
void ensureLogger()
{
  static bool registered = false;
  if (registered) return;
  logger::LoggerPool::registerLogger(
    "armor_solver", (std::filesystem::temp_directory_path() / "nis_gate_test").string(),
    logger::LogLevel::ERROR);
  registered = true;
}

std::unique_ptr<RobotStateEKF> makeFilter(std::function<double()> dt)
{
  return std::make_unique<RobotStateEKF>(
    Predict{0.01}, Measure{}, [dt]() { return processNoise(dt(), 1, 2, 3, 4, 5, 6); },
    [](const auto &) { return (Eigen::Matrix4d::Identity() * 0.01).eval(); },
    Eigen::Matrix<double, X_N, X_N>::Identity());
}

std::unique_ptr<Tracker> makeTracker(bool nis_gate, double nis_threshold = 13.28)
{
  ensureLogger();
  auto tracker = std::make_unique<Tracker>(0.5, 1.0);
  tracker->tracking_thres = 0;
  tracker->lost_time_thres = 0.12;
  tracker->nis_gate_enabled = nis_gate;
  tracker->nis_threshold = nis_threshold;
  auto * ptr = tracker.get();
  tracker->ekf = makeFilter([ptr]() { return ptr->prediction_dt(); });
  return tracker;
}

Tracker::Armors::SharedPtr frame(
  double stamp, bool visible = true, double x = 3.0, double yaw = 0.0)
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
    armor.pose.orientation.z = std::sin(yaw / 2.0);
    armor.pose.orientation.w = std::cos(yaw / 2.0);
    msg->armors.push_back(armor);
  }
  return msg;
}

void establish(Tracker & tracker)
{
  tracker.init(frame(1.0));
  tracker.update(frame(1.01));
  ASSERT_EQ(tracker.tracker_state, Tracker::TRACKING);
}
}  // namespace

TEST(NisGate, EkfGatedUpdateRejectsLargeInnovation)
{
  auto filter = makeFilter([] { return 0.01; });
  Eigen::Matrix<double, X_N, 1> state = Eigen::Matrix<double, X_N, 1>::Zero();
  state(8) = 0.26;
  filter->reset(state);
  const auto predicted = filter->predict();

  // 测量相对预测偏离约 5 m，NIS 应远超 4 维 99% 阈值，且不写入状态。
  const Eigen::Vector4d outlier(5.0, 5.0, 5.0, 1.0);
  const auto rejected = filter->updateGated(outlier, 13.28);
  EXPECT_FALSE(rejected.accepted);
  EXPECT_TRUE(std::isfinite(rejected.nis));
  EXPECT_GT(rejected.nis, 13.28);
  EXPECT_TRUE(filter->posterior().isApprox(predicted));

  // 同一测量在足够大的阈值下应被接受，状态有限且与预测不同。
  const auto accepted = filter->updateGated(outlier, 1e9);
  EXPECT_TRUE(accepted.accepted);
  EXPECT_TRUE(accepted.state.allFinite());
  EXPECT_GT((accepted.state - predicted).norm(), 0.0);
}

TEST(NisGate, EkfGatedUpdateAcceptsSmallInnovationAndRejectsBadThreshold)
{
  auto filter = makeFilter([] { return 0.01; });
  Eigen::Matrix<double, X_N, 1> state = Eigen::Matrix<double, X_N, 1>::Zero();
  state(8) = 0.26;
  filter->reset(state);
  filter->predict();

  // 预测测量为 [-0.26, 0, 0, 0]，加 0.01 的小偏差应通过 13.28 阈值。
  const Eigen::Vector4d inlier(-0.25, 0.01, 0.01, 0.01);
  const auto accepted = filter->updateGated(inlier, 13.28);
  EXPECT_TRUE(accepted.accepted);
  EXPECT_GE(accepted.nis, 0.0);
  EXPECT_LT(accepted.nis, 13.28);

  // 非法阈值不更新任何状态。
  const auto invalid = filter->updateGated(inlier, 0.0);
  EXPECT_FALSE(invalid.accepted);
  EXPECT_DOUBLE_EQ(invalid.nis, -1.0);
}

TEST(NisGate, DisabledGateKeepsLegacyTrackingPath)
{
  auto tracker = makeTracker(false);
  establish(*tracker);
  EXPECT_FALSE(tracker->nis_gate_enabled);
  tracker->update(frame(1.02, true, 3.01));
  EXPECT_TRUE(tracker->diagnostic.measurement_matched);
  EXPECT_EQ(tracker->diagnostic.reason, rm_interfaces::msg::TrackerDiagnostics::MATCHED);
  EXPECT_DOUBLE_EQ(tracker->diagnostic.nis, -1.0);
  EXPECT_EQ(tracker->tracker_state, Tracker::TRACKING);
}

TEST(NisGate, RejectedMeasurementDoesNotPoisonStateAndCanRecover)
{
  auto tracker = makeTracker(true, 1e-9);
  establish(*tracker);
  tracker->update(frame(1.02, true, 3.01));
  EXPECT_FALSE(tracker->diagnostic.measurement_matched);
  EXPECT_EQ(tracker->diagnostic.reason, rm_interfaces::msg::TrackerDiagnostics::INNOVATION_GATE);
  EXPECT_EQ(tracker->tracker_state, Tracker::TEMP_LOST);
  EXPECT_GE(tracker->diagnostic.nis, 0.0);
  EXPECT_TRUE(tracker->target_state.allFinite());
  // 速度状态未被异常测量污染（预测不改变速度，初始为 0）。
  EXPECT_LT(std::abs(tracker->target_state(1)), 1e-9);

  // 关闭门控后，正常观测应恢复跟踪（走既有 TEMP_LOST 恢复路径）。
  tracker->nis_gate_enabled = false;
  tracker->update(frame(1.04, true, 3.02));
  EXPECT_TRUE(tracker->diagnostic.measurement_matched);
  EXPECT_EQ(tracker->tracker_state, Tracker::TRACKING);
}

TEST(NisGate, ArmorJumpGuardRejectsFarPositionJump)
{
  auto tracker = makeTracker(false);
  establish(*tracker);
  tracker->armor_jump_guard = true;

  // 位置残差 0.9m 超门限、同时 yaw 跳变：不得直写状态，应按位置门拒绝。
  tracker->update(frame(1.02, true, 3.9, 1.2));
  EXPECT_EQ(tracker->diagnostic.reason, rm_interfaces::msg::TrackerDiagnostics::POSITION_GATE);
  EXPECT_EQ(tracker->tracker_state, Tracker::TEMP_LOST);
  EXPECT_LT(std::abs(tracker->target_state(6)), 0.01);
}

TEST(NisGate, ArmorJumpGuardAllowsPlausiblePlateSwitch)
{
  auto tracker = makeTracker(false);
  establish(*tracker);
  tracker->armor_jump_guard = true;

  // 同一位置附近、yaw 跳变 1.2rad：正常换板，保留原有 ARMOR_JUMP 语义。
  tracker->update(frame(1.02, true, 3.0, 1.2));
  EXPECT_EQ(tracker->diagnostic.reason, rm_interfaces::msg::TrackerDiagnostics::ARMOR_JUMP);
}

TEST(NisGate, ArmorJumpGuardCanBeDisabledForComparison)
{
  auto tracker = makeTracker(false);
  establish(*tracker);
  tracker->armor_jump_guard = false;

  // 关闭守卫时恢复旧的跳变处理，用于 A/B 对照与回滚验证。
  tracker->update(frame(1.02, true, 3.9, 1.2));
  EXPECT_EQ(tracker->diagnostic.reason, rm_interfaces::msg::TrackerDiagnostics::ARMOR_JUMP);
}
}  // namespace fyt::auto_aim
