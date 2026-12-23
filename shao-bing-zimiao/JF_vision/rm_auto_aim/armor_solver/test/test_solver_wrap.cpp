// Copyright 2026. Licensed under the Apache License, Version 2.0.

#include <gtest/gtest.h>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2_ros/buffer.h>

#include <cmath>
#include <filesystem>
#include <geometry_msgs/msg/transform_stamped.hpp>
#include <memory>
#include <rclcpp/rclcpp.hpp>

#include "armor_solver/armor_solver.hpp"
#include "armor_solver/low_pass_filter.hpp"
#include "rm_utils/logger/log.hpp"

namespace fyt::auto_aim
{
namespace
{
constexpr double kDegToRad = M_PI / 180.0;

std::shared_ptr<tf2_ros::Buffer> makeGimbalBuffer(
  const rclcpp::Clock::SharedPtr & clock, double yaw_deg, double pitch_deg = 0.0)
{
  auto buffer = std::make_shared<tf2_ros::Buffer>(clock);
  geometry_msgs::msg::TransformStamped tf;
  tf.header.frame_id = "odom";
  tf.child_frame_id = "aim_link";
  tf2::Quaternion q;
  // Solver negates TF pitch: rpy_[1] = -rpy_[1]
  q.setRPY(0.0, -pitch_deg * kDegToRad, yaw_deg * kDegToRad);
  tf.transform.rotation.x = q.x();
  tf.transform.rotation.y = q.y();
  tf.transform.rotation.z = q.z();
  tf.transform.rotation.w = q.w();
  buffer->setTransform(tf, "test", true);
  return buffer;
}

rm_interfaces::msg::Target makeStaticTarget(
  const rclcpp::Time & stamp, double azimuth_deg, double distance = 3.0)
{
  rm_interfaces::msg::Target target;
  target.header.stamp = stamp;
  target.header.frame_id = "odom";
  target.tracking = true;
  target.id = "3";
  target.armors_num = 4;
  // Place single armor directly along azimuth_deg at distance by setting r = 0.
  target.position.x = distance * std::cos(azimuth_deg * kDegToRad);
  target.position.y = distance * std::sin(azimuth_deg * kDegToRad);
  target.position.z = 0.0;
  target.yaw = azimuth_deg * kDegToRad;
  target.radius_1 = 0.0;
  target.radius_2 = 0.0;
  return target;
}

TEST(LowPassFilterWrapTest, SmoothlyCrosses180BoundaryWithoutSwingingThroughZero)
{
  LowPassFilter filter(0.2f, 179.0f, 0.0f);
  filter.update(-179.0f, 0.0f);
  // Shortest delta from 179 to -179 is +2 deg -> 179 + 0.2*2 = 179.4 deg.
  EXPECT_NEAR(filter.getFilteredYaw(), 179.4f, 1e-3f);

  for (int i = 0; i < 30; ++i) {
    filter.update(-179.0f, 0.0f);
    EXPECT_GT(std::abs(filter.getFilteredYaw()), 178.0f) << "step " << i;
  }
  EXPECT_NEAR(filter.getFilteredYaw(), -179.0f, 0.05f);
}

TEST(LowPassFilterWrapTest, InterruptedResetsImmediatelyToWrappedAngle)
{
  LowPassFilter filter(0.1f, 10.0f, 5.0f);
  filter.setInterrupted(true);
  filter.update(190.0f, -3.0f);
  EXPECT_NEAR(filter.getFilteredYaw(), -170.0f, 1e-3f);
  EXPECT_NEAR(filter.getFilteredPitch(), -3.0f, 1e-3f);
}

TEST(LowPassFilterWrapTest, DtAwareScalingPreservesPhysicalTimeConstantAcrossRates)
{
  // One 4ms step at 250Hz must equal two 2ms steps and four 1ms steps on a step input,
  // guaranteeing identical smoothing regardless of variable camera/timer cadence.
  LowPassFilter ref_250hz(0.35f, 0.0f, 0.0f);
  ref_250hz.update(20.0f, -10.0f, 0.004);

  LowPassFilter fast_500hz(0.35f, 0.0f, 0.0f);
  fast_500hz.update(20.0f, -10.0f, 0.002);
  fast_500hz.update(20.0f, -10.0f, 0.002);

  LowPassFilter burst_1000hz(0.35f, 0.0f, 0.0f);
  for (int i = 0; i < 4; ++i) burst_1000hz.update(20.0f, -10.0f, 0.001);

  EXPECT_NEAR(fast_500hz.getFilteredYaw(), ref_250hz.getFilteredYaw(), 1e-3f);
  EXPECT_NEAR(fast_500hz.getFilteredPitch(), ref_250hz.getFilteredPitch(), 1e-3f);
  EXPECT_NEAR(burst_1000hz.getFilteredYaw(), ref_250hz.getFilteredYaw(), 1e-3f);
  EXPECT_NEAR(burst_1000hz.getFilteredPitch(), ref_250hz.getFilteredPitch(), 1e-3f);
}

TEST(SolverWrapTest, YawDiffFireAdviceAndFilteringStayContinuousAcross180)
{
  logger::LoggerPool::registerLogger(
    "armor_solver", (std::filesystem::temp_directory_path() / "solver_wrap_test").string(),
    logger::LogLevel::ERROR);
  rclcpp::NodeOptions options;
  options.parameter_overrides({
    rclcpp::Parameter("solver.gravity", 0.0),
    rclcpp::Parameter("solver.shooting_range_width", 0.16),
    rclcpp::Parameter("solver.shooting_range_height", 0.16),
    rclcpp::Parameter("filter.alpha", 0.1),
  });
  auto node = std::make_shared<rclcpp::Node>("test_solver_wrap_node", options);
  Solver solver(node);
  const auto now = node->now();
  // Gimbal at +179.5 deg, target at -179.5 deg -> true shortest error is +1.0 deg.
  auto buffer = makeGimbalBuffer(node->get_clock(), 179.5, 0.0);
  const auto target = makeStaticTarget(now, -179.5, 3.0);

  solver.set_interrupted();
  const auto first = solver.solve(target, now, buffer);
  EXPECT_NEAR(first.yaw, -179.5, 0.05);
  EXPECT_NEAR(first.yaw_diff, 1.0, 0.05);
  EXPECT_TRUE(first.fire_advice);

  // Target steps across boundary to +178.5 deg (true step = -2.0 deg from -179.5).
  // With alpha=0.1, filtered yaw moves by -0.2 deg to -179.7 deg;
  // yaw_diff from +179.5 deg to -179.7 deg should be +0.8 deg (filtered & wrapped).
  const auto shifted = makeStaticTarget(now, 178.5, 3.0);
  const auto second = solver.solve(shifted, now, buffer);
  EXPECT_NEAR(second.yaw, -179.7, 0.05);
  EXPECT_NEAR(second.yaw_diff, 0.8, 0.05);
}

TEST(SolverSafetyTest, SelectBestArmorHandlesAnglesBeyond90WithoutFoldingOrOutOfBounds)
{
  rclcpp::NodeOptions options;
  options.parameter_overrides({
    rclcpp::Parameter("solver.gravity", 0.0),
    rclcpp::Parameter("solver.side_angle", 20.0),
    rclcpp::Parameter("solver.min_switching_v_yaw", 1.0),
  });
  auto node = std::make_shared<rclcpp::Node>("test_select_best_armor_node", options);
  Solver solver(node);
  const Eigen::Vector3d center(3.0, 0.0, 0.0);  // alpha = 0 deg
  const std::vector<Eigen::Vector3d> dummy(4, center);

  // Armor 0 is at beta = -150 deg (rear of robot); armor 2 at -150 + 180 = +30 deg faces camera!
  // Old -asin(-sin(150)) folded to +30 deg and wrongly selected armor 0 (back armor).
  EXPECT_EQ(solver.selectBestArmor(dummy, center, -150.0 * kDegToRad, 0.0, 4), 2);
  // Armor 0 straight on the back (beta = 180 deg) -> must select armor 2 facing camera.
  EXPECT_EQ(solver.selectBestArmor(dummy, center, M_PI, 0.0, 4), 2);
  // Sweep full [-180, 180] with positive and negative spin: index must ALWAYS stay in [0, 3].
  for (int deg = -180; deg <= 180; deg += 5) {
    for (double v_yaw : {-5.0, 0.0, 5.0}) {
      const int idx = solver.selectBestArmor(dummy, center, deg * kDegToRad, v_yaw, 4);
      EXPECT_GE(idx, 0);
      EXPECT_LT(idx, 4);
    }
  }
}

TEST(SolverSafetyTest, TrackingCenterRequiresOnTargetAndSlewRateBlocks180WhipAndAllowsWidePitch)
{
  rclcpp::NodeOptions options;
  options.parameter_overrides({
    rclcpp::Parameter("solver.gravity", 0.0),
    rclcpp::Parameter("solver.max_tracking_v_yaw", 2.0),
    rclcpp::Parameter("solver.max_yaw_rate_deg_s", 540.0),
    rclcpp::Parameter("solver.max_pitch_rate_deg_s", 360.0),
    rclcpp::Parameter("filter.alpha", 1.0),
  });
  auto node = std::make_shared<rclcpp::Node>("test_solver_safety_node", options);
  Solver solver(node);
  const auto t0 = node->now();
  // Gimbal aimed at 0 deg; spinning target sits 30 deg off-axis -> must NOT blindly fire in center mode.
  auto buffer = makeGimbalBuffer(node->get_clock(), 0.0, 0.0);
  auto target = makeStaticTarget(t0, 30.0, 3.0);
  target.v_yaw = 5.0;  // Exceeds max_tracking_v_yaw (2.0)
  solver.set_interrupted();
  rm_interfaces::msg::GimbalCmd cmd;
  for (int i = 0; i < 8; ++i) {
    cmd = solver.solve(target, t0 + rclcpp::Duration::from_seconds(i * 0.004), buffer);
  }
  EXPECT_EQ(solver.state, Solver::TRACKING_CENTER);
  EXPECT_FALSE(cmd.fire_advice);

  // Sudden 75-deg forward-hemisphere glitch (+30 -> -45 deg) 4ms later must be rate-limited
  // (<= 540 * 0.004 = 2.16 deg), never jump 75 deg in one tick!
  auto forward_glitch = makeStaticTarget(t0 + rclcpp::Duration::from_seconds(0.032), -45.0, 3.0);
  forward_glitch.v_yaw = 5.0;
  const auto guarded =
    solver.solve(forward_glitch, t0 + rclcpp::Duration::from_seconds(0.032), buffer);
  const double step_deg =
    std::abs(LowPassFilter::wrapDegrees(static_cast<float>(guarded.yaw - cmd.yaw)));
  EXPECT_LE(step_deg, 2.3);

  // Rear-hemisphere 180-deg glitch (-140 deg relative to 0-deg gimbal) must be outright rejected!
  auto rear_glitch = makeStaticTarget(t0 + rclcpp::Duration::from_seconds(0.036), -140.0, 3.0);
  rear_glitch.v_yaw = 5.0;
  EXPECT_THROW(
    solver.solve(rear_glitch, t0 + rclcpp::Duration::from_seconds(0.036), buffer),
    std::runtime_error);

  // Legitimate steep +55 deg pitch (well beyond 45 deg!) must NOT be artificially clamped.
  solver.set_interrupted();
  auto high_target = makeStaticTarget(t0, 0.0, 3.0);
  high_target.position.x = 3.0 * std::cos(55.0 * kDegToRad);
  high_target.position.y = 0.0;
  high_target.position.z = 3.0 * std::sin(55.0 * kDegToRad);
  const auto steep_cmd = solver.solve(high_target, t0, buffer);
  EXPECT_NEAR(steep_cmd.pitch, 55.0, 0.2);

  // Near-origin crossing (< 0.25m) must throw safely instead of flipping 180 deg.
  auto origin_target = makeStaticTarget(t0, 0.0, 0.1);
  EXPECT_THROW(solver.solve(origin_target, t0, buffer), std::runtime_error);
}

TEST(SolverSafetyTest, ZenithCrossingFirstFrameAcquireAndGimbalLockNeverFlip180)
{
  rclcpp::NodeOptions options;
  options.parameter_overrides({
    rclcpp::Parameter("solver.gravity", 0.0),
    rclcpp::Parameter("filter.alpha", 0.35),
  });
  auto node = std::make_shared<rclcpp::Node>("test_zenith_and_acquire_node", options);
  Solver solver(node);
  const auto t0 = node->now();
  auto buffer = makeGimbalBuffer(node->get_clock(), 0.0, 0.0);

  // 1. Zenith crossing: 3D distance = 0.854m >= 0.25m and |pitch| = 84.6 deg < 85 deg,
  //    but horizontal XY crossed (0, 0) to x = -0.08m (would flip atan2 to 180 deg!).
  solver.set_interrupted();
  auto zenith_crossed = makeStaticTarget(t0, 0.0, 1.0);
  zenith_crossed.position.x = -0.08;
  zenith_crossed.position.y = 0.0;
  zenith_crossed.position.z = 0.85;
  EXPECT_THROW(solver.solve(zenith_crossed, t0, buffer), std::runtime_error);

  // 2. First frame after set_interrupted(): normal FOV target (+22 deg) snaps immediately (0 lag).
  solver.set_interrupted();
  const auto normal_acq = solver.solve(makeStaticTarget(t0, 22.0, 2.5), t0, buffer);
  EXPECT_NEAR(normal_acq.yaw, 22.0, 0.05);

  // 3. First frame after set_interrupted(): any angle within 90 deg (+80 deg) acquires directly
  //    with zero artificial clipping; custom max_acquire_yaw_step_deg still bounds if configured;
  //    and rear-hemisphere (+175 deg > 90 deg) is rejected even on frame 1!
  solver.set_interrupted();
  const auto wide_acq = solver.solve(makeStaticTarget(t0, 80.0, 2.5), t0, buffer);
  EXPECT_NEAR(wide_acq.yaw, 80.0, 0.05);

  ASSERT_TRUE(
    node->set_parameter(rclcpp::Parameter("solver.max_acquire_yaw_step_deg", 60.0)).successful);
  solver.set_interrupted();
  const auto clamped_acq = solver.solve(makeStaticTarget(t0, 80.0, 2.5), t0, buffer);
  EXPECT_NEAR(clamped_acq.yaw, 60.0, 0.05);
  ASSERT_TRUE(
    node->set_parameter(rclcpp::Parameter("solver.max_acquire_yaw_step_deg", 90.0)).successful);

  solver.set_interrupted();
  EXPECT_THROW(solver.solve(makeStaticTarget(t0, 175.0, 2.5), t0, buffer), std::runtime_error);

  // 4. Gimbal TF near/beyond 90-deg pitch lock (95 deg -> Euler yaw would wrap by 180 deg) throws.
  auto lock_buffer = makeGimbalBuffer(node->get_clock(), 10.0, 88.0);
  solver.set_interrupted();
  EXPECT_THROW(solver.solve(makeStaticTarget(t0, 10.0, 2.5), t0, lock_buffer), std::runtime_error);
}

TEST(SolverSafetyTest, YawLimitClampsSpinningOvershootAndSuppressesFireAtBoundary)
{
  rclcpp::NodeOptions options;
  options.parameter_overrides({
    rclcpp::Parameter("solver.gravity", 0.0),
    rclcpp::Parameter("solver.yaw_limit_enabled", true),
    rclcpp::Parameter("solver.min_yaw_deg", -45.0),
    rclcpp::Parameter("solver.max_yaw_deg", 45.0),
    rclcpp::Parameter("filter.alpha", 1.0),
  });
  auto node = std::make_shared<rclcpp::Node>("test_solver_yaw_limit_node", options);
  Solver solver(node);
  const auto t0 = node->now();
  auto buffer_zero = makeGimbalBuffer(node->get_clock(), 0.0, 0.0);

  // Within [-45, +45]: normal tracking without artificial clipping.
  solver.set_interrupted();
  const auto inside_cmd = solver.solve(makeStaticTarget(t0, 32.0, 3.0), t0, buffer_zero);
  EXPECT_NEAR(inside_cmd.yaw, 32.0, 0.05);
  EXPECT_NEAR(inside_cmd.yaw_diff, 32.0, 0.05);

  // Target flies past +45 deg (+70 deg while gimbal is at +30 deg): clamp to +45, suppress fire.
  auto buffer_pos = makeGimbalBuffer(node->get_clock(), 30.0, 0.0);
  solver.set_interrupted();
  const auto pos_clamped = solver.solve(makeStaticTarget(t0, 70.0, 3.0), t0, buffer_pos);
  EXPECT_NEAR(pos_clamped.yaw, 45.0, 0.05);
  EXPECT_NEAR(pos_clamped.yaw_diff, 15.0, 0.05);
  EXPECT_FALSE(pos_clamped.fire_advice);

  // Target flies past -45 deg (-75 deg while gimbal is at -30 deg): clamp to -45, suppress fire.
  auto buffer_neg = makeGimbalBuffer(node->get_clock(), -30.0, 0.0);
  solver.set_interrupted();
  const auto neg_clamped = solver.solve(makeStaticTarget(t0, -75.0, 3.0), t0, buffer_neg);
  EXPECT_NEAR(neg_clamped.yaw, -45.0, 0.05);
  EXPECT_NEAR(neg_clamped.yaw_diff, -15.0, 0.05);
  EXPECT_FALSE(neg_clamped.fire_advice);

  // Dynamic parameter validation rejects inverted bounds min_yaw_deg >= max_yaw_deg.
  EXPECT_FALSE(node->set_parameter(rclcpp::Parameter("solver.min_yaw_deg", 60.0)).successful);
  EXPECT_TRUE(node->set_parameter(rclcpp::Parameter("solver.yaw_limit_enabled", false)).successful);
  solver.set_interrupted();
  const auto unlimited = solver.solve(makeStaticTarget(t0, 70.0, 3.0), t0, buffer_pos);
  EXPECT_NEAR(unlimited.yaw, 70.0, 0.05);
}

TEST(SolverFireControlTest, FireAdviceEvaluatedAfterManualAngleOffset)
{
  rclcpp::NodeOptions options;
  options.parameter_overrides({
    rclcpp::Parameter("solver.gravity", 0.0),
    rclcpp::Parameter("solver.shooting_range_width", 0.32),
    rclcpp::Parameter("solver.shooting_range_height", 0.32),
    rclcpp::Parameter("filter.alpha", 1.0),
    rclcpp::Parameter(
      "solver.angle_offset", std::vector<std::string>{"0.0 10.0 -2.0 2.0 5.0 -4.0"}),
  });
  auto node = std::make_shared<rclcpp::Node>("test_fire_after_offset_node", options);
  Solver solver(node);
  const auto t0 = node->now();
  const auto target = makeStaticTarget(t0, 0.0, 3.0);

  // Un-offset direction (0, 0) is (4 deg, 5 deg) off from compensated aim (-4 deg, +5 deg).
  solver.set_interrupted();
  auto unaligned_buf = makeGimbalBuffer(node->get_clock(), 0.0, 0.0);
  const auto unaligned_cmd = solver.solve(target, t0, unaligned_buf);
  EXPECT_NEAR(unaligned_cmd.yaw, -4.0, 0.05);
  EXPECT_NEAR(unaligned_cmd.pitch, 5.0, 0.05);
  EXPECT_FALSE(unaligned_cmd.fire_advice);

  // Once gimbal tracks to the compensated angle (-4 deg, +5 deg), fire_advice must turn true.
  solver.set_interrupted();
  auto aligned_buf = makeGimbalBuffer(node->get_clock(), -4.0, 5.0);
  const auto aligned_cmd = solver.solve(target, t0, aligned_buf);
  EXPECT_TRUE(aligned_cmd.fire_advice);
}

TEST(SolverFireControlTest, FireAdviceRespectsObliqueArmorAngleAndKeepsTracking)
{
  rclcpp::NodeOptions options;
  options.parameter_overrides({
    rclcpp::Parameter("solver.gravity", 0.0),
    rclcpp::Parameter("solver.shooting_range_width", 0.32),
    rclcpp::Parameter("solver.shooting_range_height", 0.32),
    rclcpp::Parameter("solver.max_fire_armor_angle_deg", 60.0),
    rclcpp::Parameter("filter.alpha", 1.0),
  });
  auto node = std::make_shared<rclcpp::Node>("test_fire_oblique_angle_node", options);
  Solver solver(node);
  const auto t0 = node->now();

  rm_interfaces::msg::Target rotating_board;
  rotating_board.header.stamp = t0;
  rotating_board.header.frame_id = "odom";
  rotating_board.tracking = true;
  rotating_board.id = "3";
  rotating_board.armors_num = 1;
  rotating_board.position.x = 3.0;
  rotating_board.position.y = 0.0;
  rotating_board.position.z = 0.0;
  rotating_board.radius_1 = 0.26;
  rotating_board.radius_2 = 0.26;

  // 1. Board rotated +50 deg (oblique ~54.0 deg <= 60 deg): fires when gimbal aims at armor.
  rotating_board.yaw = 50.0 * kDegToRad;
  const double ax_50 = 3.0 - 0.26 * std::cos(rotating_board.yaw);
  const double ay_50 = -0.26 * std::sin(rotating_board.yaw);
  const double aim_yaw_50_deg = std::atan2(ay_50, ax_50) / kDegToRad;
  solver.set_interrupted();
  const auto cmd_50 =
    solver.solve(rotating_board, t0, makeGimbalBuffer(node->get_clock(), aim_yaw_50_deg, 0.0));
  EXPECT_GT(cmd_50.distance, 2.5);
  EXPECT_TRUE(cmd_50.fire_advice);

  // 2. Board rotates past threshold to +60 deg (oblique ~64.5 deg > 60 deg):
  //    gimbal still tracks (distance > 0), but fire_advice immediately drops to false.
  rotating_board.yaw = 60.0 * kDegToRad;
  const double ax_60 = 3.0 - 0.26 * std::cos(rotating_board.yaw);
  const double ay_60 = -0.26 * std::sin(rotating_board.yaw);
  const double aim_yaw_60_deg = std::atan2(ay_60, ax_60) / kDegToRad;
  const auto cmd_60 = solver.solve(
    rotating_board, t0 + rclcpp::Duration::from_seconds(0.004),
    makeGimbalBuffer(node->get_clock(), aim_yaw_60_deg, 0.0));
  EXPECT_GT(cmd_60.distance, 2.5);
  EXPECT_FALSE(cmd_60.fire_advice);
}

TEST(SolverFireControlTest, FireAdviceHysteresisStrictEntrySmoothHoldAndReset)
{
  rclcpp::NodeOptions options;
  options.parameter_overrides({
    rclcpp::Parameter("solver.gravity", 0.0),
    rclcpp::Parameter("solver.shooting_range_width", 0.32),
    rclcpp::Parameter("solver.shooting_range_height", 0.32),
    rclcpp::Parameter("solver.fire_hysteresis_scale", 1.25),
    rclcpp::Parameter("filter.alpha", 1.0),
  });
  auto node = std::make_shared<rclcpp::Node>("test_fire_hysteresis_node", options);
  Solver solver(node);
  const auto t0 = node->now();
  auto buf = makeGimbalBuffer(node->get_clock(), 0.0, 0.0);

  // At 3.0m, 0.32m width -> entry half-angle = 3.052 deg, 1.25x hold half-angle = 3.814 deg.
  solver.set_interrupted();
  EXPECT_FALSE(solver.solve(makeStaticTarget(t0, 3.4, 3.0), t0, buf).fire_advice);
  EXPECT_TRUE(solver.solve(makeStaticTarget(t0, 2.5, 3.0), t0, buf).fire_advice);
  EXPECT_TRUE(solver.solve(makeStaticTarget(t0, 3.5, 3.0), t0, buf).fire_advice);
  EXPECT_FALSE(solver.solve(makeStaticTarget(t0, 4.1, 3.0), t0, buf).fire_advice);

  // After resetFireAdvice() (e.g., TEMP_LOST), strict 1.0x entry is enforced again.
  EXPECT_TRUE(solver.solve(makeStaticTarget(t0, 2.5, 3.0), t0, buf).fire_advice);
  solver.resetFireAdvice();
  EXPECT_FALSE(solver.solve(makeStaticTarget(t0, 3.4, 3.0), t0, buf).fire_advice);

  // Dynamic parameter validation rejects invalid width/hysteresis.
  EXPECT_FALSE(
    node->set_parameter(rclcpp::Parameter("solver.shooting_range_width", 0.0)).successful);
  EXPECT_FALSE(
    node->set_parameter(rclcpp::Parameter("solver.fire_hysteresis_scale", 0.8)).successful);
}

TEST(SolverFireControlTest, FireAdviceSuppressedDuringSlewRateClamp)
{
  rclcpp::NodeOptions options;
  options.parameter_overrides({
    rclcpp::Parameter("solver.gravity", 0.0),
    rclcpp::Parameter("solver.shooting_range_width", 0.32),
    rclcpp::Parameter("solver.shooting_range_height", 0.32),
    rclcpp::Parameter("solver.max_yaw_rate_deg_s", 540.0),
    rclcpp::Parameter("filter.alpha", 1.0),
  });
  auto node = std::make_shared<rclcpp::Node>("test_fire_slew_clamp_node", options);
  Solver solver(node);
  const auto t0 = node->now();
  auto buf = makeGimbalBuffer(node->get_clock(), -35.0, 0.0);

  solver.set_interrupted();
  (void)solver.solve(makeStaticTarget(t0, 0.0, 3.0), t0, buf);
  // Step target to -35 deg 4ms later -> rate-clamped to ~-2.16 deg -> must suppress fire_advice.
  const auto clamped = solver.solve(
    makeStaticTarget(t0 + rclcpp::Duration::from_seconds(0.004), -35.0, 3.0),
    t0 + rclcpp::Duration::from_seconds(0.004), buf);
  EXPECT_FALSE(clamped.fire_advice);
}

}  // namespace
}  // namespace fyt::auto_aim

int main(int argc, char ** argv)
{
  testing::InitGoogleTest(&argc, argv);
  rclcpp::init(argc, argv);
  const int result = RUN_ALL_TESTS();
  rclcpp::shutdown();
  return result;
}
