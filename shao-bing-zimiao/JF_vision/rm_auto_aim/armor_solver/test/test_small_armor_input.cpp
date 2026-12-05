// Licensed under the Apache License, Version 2.0.

#include <gtest/gtest.h>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2_ros/transform_broadcaster.h>

#include <chrono>
#include <cmath>
#include <filesystem>
#include <functional>
#include <thread>

#include "armor_solver/armor_solver_node.hpp"
#include "rm_interfaces/msg/gimbal_cmd.hpp"

namespace fyt::auto_aim
{
namespace
{
using namespace std::chrono_literals;

class SmallArmorInputTest : public ::testing::Test
{
protected:
  static void SetUpTestSuite()
  {
    // Keep test logging local instead of creating files in the user's log directory.
    logger::LoggerPool::registerLogger(
      "armor_solver", (std::filesystem::temp_directory_path() / "small_armor_test").string(),
      logger::LogLevel::ERROR);
  }

  void SetUp() override
  {
    rclcpp::init(0, nullptr);
    executor_ = std::make_unique<rclcpp::executors::SingleThreadedExecutor>();
    rclcpp::NodeOptions options;
    options.use_intra_process_comms(true);
    options.arguments({"--ros-args", "-r", "__ns:=/small_armor_test"});
    options.parameter_overrides(
      {rclcpp::Parameter("debug", false), rclcpp::Parameter("tracker.tracking_thres", 0),
       rclcpp::Parameter("tracker.lost_time_thres", 0.03)});
    solver_ = std::make_shared<ArmorSolverNode>(options);
    client_ = std::make_shared<rclcpp::Node>("test_client", options);
    executor_->add_node(solver_);
    executor_->add_node(client_);
    publisher_ = client_->create_publisher<rm_interfaces::msg::Armors>(
      "armor_detector/armors", rclcpp::SensorDataQoS());
    subscription_ = client_->create_subscription<rm_interfaces::msg::Target>(
      "armor_solver/target", rclcpp::SensorDataQoS(),
      [this](rm_interfaces::msg::Target::ConstSharedPtr msg) { targets_.push_back(*msg); });
    ASSERT_TRUE(waitFor([&] {
      return publisher_->get_subscription_count() > 0 && subscription_->get_publisher_count() > 0;
    }));
    // Only test the input/tracker path; no hardware or gimbal TF is required.
    auto mode_client = client_->create_client<rm_interfaces::srv::SetMode>("armor_solver/set_mode");
    ASSERT_TRUE(mode_client->wait_for_service(3s));
    auto request = std::make_shared<rm_interfaces::srv::SetMode::Request>();
    request->mode = 2;
    auto future = mode_client->async_send_request(request);
    ASSERT_TRUE(waitFor([&] { return future.wait_for(0s) == std::future_status::ready; }));
    ASSERT_TRUE(future.get()->success);
  }

  void TearDown() override
  {
    executor_->remove_node(client_);
    executor_->remove_node(solver_);
    // The existing heartbeat thread exits when the ROS context shuts down.
    rclcpp::shutdown();
    subscription_.reset();
    publisher_.reset();
    client_.reset();
    solver_.reset();
    executor_.reset();
  }

  bool waitFor(const std::function<bool()> & condition)
  {
    const auto deadline = std::chrono::steady_clock::now() + 3s;
    while (std::chrono::steady_clock::now() < deadline) {
      executor_->spin_some();
      if (condition()) return true;
      std::this_thread::sleep_for(1ms);
    }
    return false;
  }

  rm_interfaces::msg::Armor armor(const std::string & type, const std::string & number)
  {
    rm_interfaces::msg::Armor result;
    result.type = type;
    result.number = number;
    result.pose.position.x = 3;
    result.pose.position.y = 0.2;
    result.pose.position.z = 0.3;
    result.pose.orientation.w = 1;
    result.distance_to_image_center = 20;
    return result;
  }

  bool send(const std::vector<rm_interfaces::msg::Armor> & armors)
  {
    rm_interfaces::msg::Armors msg;
    msg.header.frame_id = "odom";  // Identity transform: no external TF publisher.
    stamp_ns_ += 10000000;
    msg.header.stamp = rclcpp::Time(stamp_ns_);
    msg.armors = armors;
    const auto count = targets_.size();
    publisher_->publish(msg);
    return waitFor([&] { return targets_.size() > count; });
  }

  std::unique_ptr<rclcpp::executors::SingleThreadedExecutor> executor_;
  std::shared_ptr<ArmorSolverNode> solver_;
  rclcpp::Node::SharedPtr client_;
  rclcpp::Publisher<rm_interfaces::msg::Armors>::SharedPtr publisher_;
  rclcpp::Subscription<rm_interfaces::msg::Target>::SharedPtr subscription_;
  std::vector<rm_interfaces::msg::Target> targets_;
  int64_t stamp_ns_ = 1000000000;
};

TEST_F(SmallArmorInputTest, RejectsUnsupportedTypesAndPreservesHeightFilter)
{
  for (const auto & type : {"large", "invalid", "", "unknown"}) {
    for (int i = 0; i < 3; ++i) {
      ASSERT_TRUE(send({armor(type, "3")}));
      EXPECT_FALSE(targets_.back().tracking);
    }
  }
  auto high = armor("small", "1");
  high.pose.position.z = 3;
  for (int i = 0; i < 3; ++i) {
    ASSERT_TRUE(send({high}));
    EXPECT_FALSE(targets_.back().tracking);
  }
}

TEST_F(SmallArmorInputTest, MixedInputTracksSmallOneAndFilteredFramesReachLost)
{
  const auto small = armor("small", "1");
  auto unsupported = armor("large", "3");
  unsupported.distance_to_image_center = 0;  // Would win initialization without filtering.
  for (int i = 0; i < 3; ++i) ASSERT_TRUE(send({unsupported, small}));
  ASSERT_TRUE(targets_.back().tracking);
  EXPECT_EQ(targets_.back().id, "1");
  EXPECT_EQ(targets_.back().armors_num, 4);

  // Same ID must not let an unsupported type refresh an existing track.
  unsupported.number = "1";
  ASSERT_TRUE(send({unsupported}));
  EXPECT_TRUE(targets_.back().tracking);  // Normal temporary-loss grace period.
  for (int i = 0; i < 6; ++i) ASSERT_TRUE(send({unsupported}));
  EXPECT_FALSE(targets_.back().tracking);
  EXPECT_EQ(rclcpp::Time(targets_.back().header.stamp).nanoseconds(), stamp_ns_);

  for (int i = 0; i < 3; ++i) ASSERT_TRUE(send({small}));
  EXPECT_TRUE(targets_.back().tracking);
  EXPECT_EQ(targets_.back().id, "1");
  EXPECT_EQ(targets_.back().armors_num, 4);
}

TEST_F(SmallArmorInputTest, PreservesNormalFourAndOutpostThreeModels)
{
  for (const auto & number : {"3", "4", "5", "7", "outpost"}) {
    for (int i = 0; i < 3; ++i) ASSERT_TRUE(send({armor("small", number)}));
    ASSERT_TRUE(targets_.back().tracking);
    EXPECT_EQ(targets_.back().id, number);
    EXPECT_EQ(targets_.back().armors_num, std::string(number) == "outpost" ? 3 : 4);
    for (int i = 0; i < 7; ++i) ASSERT_TRUE(send({}));
    EXPECT_FALSE(targets_.back().tracking);
  }
}

TEST_F(SmallArmorInputTest, NearZeroAxisFloorVarianceAndDistanceFilterKeepVelocityStable)
{
  // Target directly on y = 0, z = 0 with realistic 1cm alternating PnP jitter:
  // floor variance r_pos_min prevents R -> 1e-9 velocity explosion.
  for (int i = 0; i < 10; ++i) {
    auto a = armor("small", "3");
    a.pose.position.x = 2.5;
    a.pose.position.y = (i % 2 == 0) ? 0.005 : -0.005;
    a.pose.position.z = (i % 2 == 0) ? 0.005 : -0.005;
    ASSERT_TRUE(send({a}));
  }
  ASSERT_TRUE(targets_.back().tracking);
  EXPECT_LT(std::abs(targets_.back().velocity.y), 1.5);
  EXPECT_LT(std::abs(targets_.back().velocity.z), 1.5);

  // Clear track then confirm distance filter rejects > max_armor_distance (10m) and < 0.25m.
  for (int i = 0; i < 7; ++i) ASSERT_TRUE(send({}));
  ASSERT_FALSE(targets_.back().tracking);

  auto too_far = armor("small", "3");
  too_far.pose.position.x = 12.0;
  for (int i = 0; i < 3; ++i) {
    ASSERT_TRUE(send({too_far}));
    EXPECT_FALSE(targets_.back().tracking);
  }

  auto too_close = armor("small", "3");
  too_close.pose.position.x = 0.1;
  too_close.pose.position.y = 0.0;
  too_close.pose.position.z = 0.0;
  for (int i = 0; i < 3; ++i) {
    ASSERT_TRUE(send({too_close}));
    EXPECT_FALSE(targets_.back().tracking);
  }
}

TEST_F(SmallArmorInputTest, HoldsGimbalAttitudeOnLostAndSuppressesFireDuringTempLost)
{
  // Re-enable AUTO_AIM_RED (SetUp set mode=2 SMALL_RUNE_RED to silence timerCallback).
  auto mode_client = client_->create_client<rm_interfaces::srv::SetMode>("armor_solver/set_mode");
  ASSERT_TRUE(mode_client->wait_for_service(3s));
  auto mode_req = std::make_shared<rm_interfaces::srv::SetMode::Request>();
  mode_req->mode = 0;  // VisionMode::AUTO_AIM_RED -> enable_ = true
  auto mode_future = mode_client->async_send_request(mode_req);
  ASSERT_TRUE(waitFor([&] { return mode_future.wait_for(0s) == std::future_status::ready; }));
  ASSERT_TRUE(mode_future.get()->success);

  std::vector<rm_interfaces::msg::GimbalCmd> cmds;
  auto cmd_sub = client_->create_subscription<rm_interfaces::msg::GimbalCmd>(
    "armor_solver/cmd_gimbal", rclcpp::SensorDataQoS(),
    [&](rm_interfaces::msg::GimbalCmd::ConstSharedPtr msg) { cmds.push_back(*msg); });
  ASSERT_TRUE(waitFor([&] { return cmd_sub->get_publisher_count() > 0; }));
  tf2_ros::TransformBroadcaster broadcaster(client_);
  auto publishGimbalTf = [&](double yaw_deg, double pitch_deg) {
    geometry_msgs::msg::TransformStamped tf;
    tf.header.stamp = client_->now();
    tf.header.frame_id = "odom";
    tf.child_frame_id = "aim_link";
    tf2::Quaternion q;
    q.setRPY(0.0, -pitch_deg * M_PI / 180.0, yaw_deg * M_PI / 180.0);
    tf.transform.rotation.x = q.x();
    tf.transform.rotation.y = q.y();
    tf.transform.rotation.z = q.z();
    tf.transform.rotation.w = q.w();
    broadcaster.sendTransform(tf);
  };

  // Publish gimbal pose at yaw=+35 deg, pitch=+12 deg and wait for a lost/idle GimbalCmd.
  for (int i = 0; i < 5; ++i) publishGimbalTf(35.0, 12.0);
  // Trigger solver_ creation via empty armors message, then wait for timerCallback.
  ASSERT_TRUE(send({}));
  // Wait for TF listener inside solver_ to receive odom -> aim_link before checking hold angle.
  ASSERT_TRUE(waitFor([&] {
    publishGimbalTf(35.0, 12.0);
    return !cmds.empty() && std::abs(cmds.back().yaw - 35.0) < 1.0;
  }));
  EXPECT_LT(cmds.back().distance, 0.0);
  EXPECT_FALSE(cmds.back().fire_advice);
  // Must hold current gimbal yaw/pitch (+35/+12 deg), NOT snap back to 0 deg!
  EXPECT_NEAR(cmds.back().yaw, 35.0, 0.5);
  EXPECT_NEAR(cmds.back().pitch, 12.0, 0.5);

  // Even if gimbal TF pitches past 90 deg (e.g. +95 deg, where Euler getRPY would flip yaw by 180
  // deg to -145 deg!), hold mode MUST preserve the last valid yaw (+35 deg)!
  cmds.clear();
  ASSERT_TRUE(waitFor([&] {
    publishGimbalTf(35.0, 95.0);
    return cmds.size() >= 3;
  }));
  EXPECT_NEAR(cmds.back().yaw, 35.0, 0.5);
  EXPECT_FALSE(cmds.back().fire_advice);

  // Establish tracking on a target straight ahead of the gimbal (+35 deg yaw, 0 pitch),
  // then drop detection to enter TEMP_LOST: fire_advice MUST be forced false!
  auto aimed = armor("small", "3");
  aimed.pose.position.x = 3.0 * std::cos(35.0 * M_PI / 180.0);
  aimed.pose.position.y = 3.0 * std::sin(35.0 * M_PI / 180.0);
  aimed.pose.position.z = 0.0;
  for (int i = 0; i < 3; ++i) {
    publishGimbalTf(35.0, 0.0);
    ASSERT_TRUE(send({aimed}));
  }
  ASSERT_TRUE(targets_.back().tracking);
  // One missed frame -> TEMP_LOST (still tracking=true during 0.03s grace window).
  ASSERT_TRUE(send({}));
  ASSERT_TRUE(targets_.back().tracking);
  cmds.clear();
  ASSERT_TRUE(waitFor([&] {
    publishGimbalTf(35.0, 0.0);
    return !cmds.empty();
  }));
  EXPECT_FALSE(cmds.back().fire_advice);

  // Enable instant brake on TEMP_LOST and verify full-360 (+90 deg) tracking still works
  // while missing a frame immediately stops extrapolating (distance < 0, holds +90 deg).
  ASSERT_TRUE(
    solver_->set_parameter(rclcpp::Parameter("tracker.hold_on_temp_lost", true)).successful);
  // Advance message stamp past lost_time_thres (0.03s) and clear old track with an empty frame.
  stamp_ns_ += 100000000;
  ASSERT_TRUE(send({}));
  ASSERT_FALSE(targets_.back().tracking);

  auto side_target = armor("small", "3");
  tf2::Quaternion q_side;
  q_side.setRPY(0.0, 0.0, M_PI / 2.0);
  side_target.pose.orientation.x = q_side.x();
  side_target.pose.orientation.y = q_side.y();
  side_target.pose.orientation.z = q_side.z();
  side_target.pose.orientation.w = q_side.w();
  for (int i = 0; i < 4; ++i) {
    // Move slightly sideways at ~1.5 m/s so EKF builds non-zero velocity before disappearing.
    side_target.pose.position.x = -0.015 * i;
    side_target.pose.position.y = 3.0;
    side_target.pose.position.z = 0.0;
    publishGimbalTf(90.0, 0.0);
    ASSERT_TRUE(send({side_target}));
  }
  ASSERT_TRUE(targets_.back().tracking);
  cmds.clear();
  ASSERT_TRUE(waitFor([&] {
    publishGimbalTf(90.0, 0.0);
    return !cmds.empty() && cmds.back().distance > 0.0;
  }));
  EXPECT_NEAR(cmds.back().yaw, 90.0, 5.0);

  // Drop detection -> TEMP_LOST must brake immediately (distance < 0, no overshoot past 90 deg).
  ASSERT_TRUE(send({}));
  ASSERT_TRUE(targets_.back().tracking);
  cmds.clear();
  ASSERT_TRUE(waitFor([&] {
    publishGimbalTf(90.0, 0.0);
    return !cmds.empty();
  }));
  EXPECT_LT(cmds.back().distance, 0.0);
  EXPECT_FALSE(cmds.back().fire_advice);
  EXPECT_NEAR(cmds.back().yaw, 90.0, 0.5);

  // Target reappears immediately -> resumes tracking at +90 deg without losing lock.
  publishGimbalTf(90.0, 0.0);
  ASSERT_TRUE(send({side_target}));
  cmds.clear();
  ASSERT_TRUE(waitFor([&] {
    publishGimbalTf(90.0, 0.0);
    return !cmds.empty() && cmds.back().distance > 0.0;
  }));
  EXPECT_NEAR(cmds.back().yaw, 90.0, 5.0);
}

TEST_F(SmallArmorInputTest, ImmediateSolvePublishesOnFrameArrivalWithoutDoubleBurstAndFallsBack)
{
  auto mode_client = client_->create_client<rm_interfaces::srv::SetMode>("armor_solver/set_mode");
  ASSERT_TRUE(mode_client->wait_for_service(3s));
  auto mode_req = std::make_shared<rm_interfaces::srv::SetMode::Request>();
  mode_req->mode = 0;
  auto mode_future = mode_client->async_send_request(mode_req);
  ASSERT_TRUE(waitFor([&] { return mode_future.wait_for(0s) == std::future_status::ready; }));
  ASSERT_TRUE(mode_future.get()->success);

  std::vector<rm_interfaces::msg::GimbalCmd> cmds;
  auto cmd_sub = client_->create_subscription<rm_interfaces::msg::GimbalCmd>(
    "armor_solver/cmd_gimbal", rclcpp::SensorDataQoS(),
    [&](rm_interfaces::msg::GimbalCmd::ConstSharedPtr msg) { cmds.push_back(*msg); });
  ASSERT_TRUE(waitFor([&] { return cmd_sub->get_publisher_count() > 0; }));
  tf2_ros::TransformBroadcaster broadcaster(client_);
  auto publishGimbalTf = [&](double yaw_deg, double pitch_deg) {
    geometry_msgs::msg::TransformStamped tf;
    tf.header.stamp = client_->now();
    tf.header.frame_id = "odom";
    tf.child_frame_id = "aim_link";
    tf2::Quaternion q;
    q.setRPY(0.0, -pitch_deg * M_PI / 180.0, yaw_deg * M_PI / 180.0);
    tf.transform.rotation.x = q.x();
    tf.transform.rotation.y = q.y();
    tf.transform.rotation.z = q.z();
    tf.transform.rotation.w = q.w();
    broadcaster.sendTransform(tf);
  };

  auto target_armor = armor("small", "3");
  target_armor.pose.position.x = 3.0;
  target_armor.pose.position.y = 0.0;
  target_armor.pose.position.z = 0.0;
  for (int i = 0; i < 4; ++i) {
    publishGimbalTf(0.0, 0.0);
    ASSERT_TRUE(send({target_armor}));
  }
  ASSERT_TRUE(targets_.back().tracking);

  // Send 5 frames at ~215Hz (4.6ms spacing): each armorsCallback must publish immediately
  // without timer double-bursting (total published cmds should be ~1 per frame, not 2x).
  cmds.clear();
  for (int i = 0; i < 5; ++i) {
    publishGimbalTf(0.0, 0.0);
    ASSERT_TRUE(send({target_armor}));
    std::this_thread::sleep_for(4ms);
  }
  EXPECT_GE(cmds.size(), 5U);
  EXPECT_LE(cmds.size(), 7U) << "215Hz 流式输入不应被 4ms 定时器触发贴脸双连发";
  EXPECT_GT(cmds.back().distance, 0.0);

  // Stop sending frames: 4ms timer must seamlessly take over after the 6ms holdoff
  // and eventually transition to hold (distance < 0) past lost_time_thres (30ms).
  cmds.clear();
  ASSERT_TRUE(waitFor([&] {
    publishGimbalTf(0.0, 0.0);
    return !cmds.empty() && cmds.back().distance < 0.0;
  }));
  EXPECT_FALSE(cmds.back().fire_advice);

  // Dynamic parameter toggle back to pure timer mode must succeed cleanly.
  EXPECT_TRUE(
    solver_->set_parameter(rclcpp::Parameter("solver.immediate_solve_on_measurement", false))
      .successful);
}
}  // namespace
}  // namespace fyt::auto_aim
