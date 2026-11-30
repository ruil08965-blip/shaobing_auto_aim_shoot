// Copyright 2026. Licensed under the Apache License, Version 2.0.
//
// 阶段1回归：PnP 位姿连续性门（dt 归一化的位置/yaw 步长、±180 环绕、超时重置）。
// 只测试识别链之外的位姿过滤模块；不改变 PnP 本身。

#include <gtest/gtest.h>

#include <Eigen/Geometry>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

#include "armor_detector/pose_continuity.hpp"

using namespace fyt::auto_aim;
namespace
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kDegToRad = kPi / 180.0;

Eigen::Matrix3d opticalToLevel()
{
  Eigen::Matrix3d rotation;
  rotation << 0, 0, 1, -1, 0, 0, 0, -1, 0;
  return rotation;
}

Eigen::Matrix3d cameraRotation(double yaw_deg = 0.0, double pitch_deg = 0.0, double roll_deg = 0.0)
{
  return (Eigen::AngleAxisd(yaw_deg * kDegToRad, Eigen::Vector3d::UnitZ()) *
          Eigen::AngleAxisd(pitch_deg * kDegToRad, Eigen::Vector3d::UnitY()) *
          Eigen::AngleAxisd(roll_deg * kDegToRad, Eigen::Vector3d::UnitX()))
           .toRotationMatrix() *
         opticalToLevel();
}

rm_interfaces::msg::Armor makeCameraPoseFromWorld(
  const std::string & number, const Eigen::Vector3d & p_world, double world_yaw_deg,
  double pitch_deg, const Eigen::Matrix3d & R_world_camera,
  const Eigen::Vector3d & t_world_camera = Eigen::Vector3d::Zero())
{
  const Eigen::Matrix3d R_world_armor =
    (Eigen::AngleAxisd(world_yaw_deg * kDegToRad, Eigen::Vector3d::UnitZ()) *
     Eigen::AngleAxisd(pitch_deg * kDegToRad, Eigen::Vector3d::UnitY()))
      .toRotationMatrix();
  const Eigen::Matrix3d R_cam_armor = R_world_camera.transpose() * R_world_armor;
  const Eigen::Vector3d p_cam = R_world_camera.transpose() * (p_world - t_world_camera);
  const Eigen::Quaterniond q(R_cam_armor);
  rm_interfaces::msg::Armor armor;
  armor.number = number;
  armor.type = "small";
  armor.pose.position.x = p_cam.x();
  armor.pose.position.y = p_cam.y();
  armor.pose.position.z = p_cam.z();
  armor.pose.orientation.x = q.x();
  armor.pose.orientation.y = q.y();
  armor.pose.orientation.z = q.z();
  armor.pose.orientation.w = q.w();
  return armor;
}

rm_interfaces::msg::Armor makePose(
  const std::string & number, double x, double y, double z, double yaw)
{
  rm_interfaces::msg::Armor armor;
  armor.number = number;
  armor.type = "small";
  armor.pose.position.x = x;
  armor.pose.position.y = y;
  armor.pose.position.z = z;
  armor.pose.orientation.x = 0.0;
  armor.pose.orientation.y = 0.0;
  armor.pose.orientation.z = std::sin(yaw / 2.0);
  armor.pose.orientation.w = std::cos(yaw / 2.0);
  return armor;
}
}  // namespace

TEST(PoseContinuity, FirstPoseAcceptedAndSmoothSequenceKeepsTracking)
{
  PoseContinuityGate gate;
  auto keep = gate.filter({makePose("3", 3.0, 0.2, 0.3, 0.0)}, 1.0);
  ASSERT_EQ(keep.size(), 1U);
  EXPECT_TRUE(keep.front());
  EXPECT_EQ(gate.diagnostic().no_history, 1U);

  for (int frame = 1; frame <= 5; ++frame) {
    keep =
      gate.filter({makePose("3", 3.0 + 0.02 * frame, 0.2, 0.3, 0.02 * frame)}, 1.0 + 0.02 * frame);
    ASSERT_EQ(keep.size(), 1U);
    EXPECT_TRUE(keep.front()) << "frame " << frame;
    EXPECT_EQ(gate.diagnostic().accepted, 1U);
  }
}

TEST(PoseContinuity, LargePositionStepIsRejected)
{
  PoseContinuityGate gate;
  gate.filter({makePose("3", 3.0, 0.2, 0.3, 0.0)}, 1.0);
  const auto keep = gate.filter({makePose("3", 4.5, 0.2, 0.3, 0.0)}, 1.02);
  ASSERT_EQ(keep.size(), 1U);
  EXPECT_FALSE(keep.front());
  EXPECT_EQ(gate.diagnostic().rejected, 1U);
}

TEST(PoseContinuity, YawFlipIsRejectedButFastSpinWithinBoundIsAccepted)
{
  PoseContinuityGate gate;
  gate.filter({makePose("3", 3.0, 0.2, 0.3, 0.0)}, 1.0);
  // 180 度跳变超过 (90 + 720*0.02) 度允许值，判为跳解。
  EXPECT_FALSE(gate.filter({makePose("3", 3.0, 0.2, 0.3, kPi)}, 1.02).front());

  PoseContinuityGate spinning;
  spinning.filter({makePose("3", 3.0, 0.2, 0.3, 0.0)}, 1.0);
  // 80 度自旋在允许范围内，不应被拒。
  EXPECT_TRUE(spinning.filter({makePose("3", 3.0, 0.2, 0.3, 80.0 * kPi / 180.0)}, 1.02).front());
}

TEST(PoseContinuity, AngleWrapDoesNotCountAsFullTurn)
{
  PoseContinuityGate gate;
  gate.filter({makePose("3", 3.0, 0.2, 0.3, 179.0 * kPi / 180.0)}, 1.0);
  const auto keep = gate.filter({makePose("3", 3.0, 0.2, 0.3, -179.0 * kPi / 180.0)}, 1.02);
  ASSERT_EQ(keep.size(), 1U);
  EXPECT_TRUE(keep.front());
}

TEST(PoseContinuity, StaleGapStartsNewReferenceWithoutRejection)
{
  PoseContinuityGate gate;
  gate.filter({makePose("3", 3.0, 0.2, 0.3, 0.0)}, 1.0);
  const auto keep = gate.filter({makePose("3", 6.0, 0.2, 0.3, 0.0)}, 1.5);
  ASSERT_EQ(keep.size(), 1U);
  EXPECT_TRUE(keep.front());
  EXPECT_EQ(gate.diagnostic().rejected, 0U);
  EXPECT_EQ(gate.diagnostic().no_history, 1U);
}

TEST(PoseContinuity, NonFinitePoseIsRejected)
{
  PoseContinuityGate gate;
  gate.filter({makePose("3", 3.0, 0.2, 0.3, 0.0)}, 1.0);
  auto broken = makePose("3", 3.01, 0.2, 0.3, 0.0);
  broken.pose.orientation.x = std::numeric_limits<double>::quiet_NaN();
  const auto keep = gate.filter({broken}, 1.02);
  ASSERT_EQ(keep.size(), 1U);
  EXPECT_FALSE(keep.front());
  EXPECT_EQ(gate.diagnostic().rejected, 1U);
}

TEST(PoseContinuity, RejectedMeasurementDoesNotBecomeHistory)
{
  PoseContinuityGate gate;
  gate.filter({makePose("3", 3.0, 0.2, 0.3, 0.0)}, 1.0);
  EXPECT_FALSE(gate.filter({makePose("3", 4.5, 0.2, 0.3, 0.0)}, 1.02).front());
  // 下一帧回到正常位置：仍与 1.0 的参考比较并通过，说明被拒测量未污染历史。
  const auto keep = gate.filter({makePose("3", 3.01, 0.2, 0.3, 0.0)}, 1.04);
  ASSERT_EQ(keep.size(), 1U);
  EXPECT_TRUE(keep.front());
}

TEST(PoseContinuity, FaceOnOpticalFrameSmallJitterIsAccepted)
{
  const Eigen::Matrix3d R_wc = cameraRotation(0.0, 0.0, 0.0);
  const Eigen::Vector3d p_world(3.0, 0.0, 0.0);
  for (const double pitch_deg : {0.0, 15.0}) {
    PoseContinuityGate gate;
    const double yaws[] = {-0.5, 0.5, -0.5, 0.5, 0.0};
    for (int i = 0; i < 5; ++i) {
      const auto pose = makeCameraPoseFromWorld("3", p_world, yaws[i], pitch_deg, R_wc);
      const auto keep = gate.filter({pose}, 1.0 + 0.02 * i, R_wc, Eigen::Vector3d::Zero());
      ASSERT_EQ(keep.size(), 1U);
      EXPECT_TRUE(keep.front()) << "pitch=" << pitch_deg << " step=" << i;
    }
    EXPECT_EQ(gate.diagnostic().rejected, 0U);
  }
}

TEST(PoseContinuity, StaticWorldTargetUnderFastGimbalRotationIsAccepted)
{
  PoseContinuityGate gate;
  const Eigen::Vector3d p_world(3.0, 0.0, 0.2);
  // 云台以 1000 deg/s 快速转动，相机系下位置单帧平移约 1m，但世界系下目标静止。
  for (int i = 0; i < 5; ++i) {
    const Eigen::Matrix3d R_wc = cameraRotation(-40.0 + 20.0 * i, 0.0, 0.0);
    const auto pose = makeCameraPoseFromWorld("3", p_world, 0.0, 15.0, R_wc);
    const auto keep = gate.filter({pose}, 1.0 + 0.02 * i, R_wc, Eigen::Vector3d::Zero());
    ASSERT_EQ(keep.size(), 1U);
    EXPECT_TRUE(keep.front()) << "frame=" << i;
  }
  EXPECT_EQ(gate.diagnostic().rejected, 0U);
}

TEST(PoseContinuity, WorldFrameFlipAndJumpInOpticalFrameAreRejected)
{
  const Eigen::Matrix3d R_wc = cameraRotation(15.0, -5.0, 0.0);
  const Eigen::Vector3d p_world(3.0, 0.2, 0.1);
  PoseContinuityGate gate;
  ASSERT_TRUE(
    gate.filter({makeCameraPoseFromWorld("3", p_world, 10.0, 15.0, R_wc)}, 1.0, R_wc).front());
  // 世界系 180 度翻转必须被拒。
  EXPECT_FALSE(
    gate.filter({makeCameraPoseFromWorld("3", p_world, -170.0, 15.0, R_wc)}, 1.02, R_wc).front());
  // 世界系 1.5m 跳变必须被拒。
  EXPECT_FALSE(
    gate
      .filter(
        {makeCameraPoseFromWorld("3", p_world + Eigen::Vector3d(1.5, 0.0, 0.0), 10.0, 15.0, R_wc)},
        1.04, R_wc)
      .front());
}

TEST(PoseContinuity, ConsistencySafetyValveRecoversFromPoisonedFirstFrameAndBlocksRandomGarbage)
{
  PoseContinuityOptions options;
  options.max_consecutive_rejections = 3;
  PoseContinuityGate gate(options);

  // Frame 0: poisoned outlier accepted as initial reference (no history).
  ASSERT_TRUE(gate.filter({makePose("3", 4.5, 0.2, 0.3, 0.0)}, 1.00).front());

  // Frames 1..3: real target steadily at x=3.0m rejected while building consistent pending evidence.
  for (int i = 1; i <= 3; ++i) {
    EXPECT_FALSE(gate.filter({makePose("3", 3.0, 0.2, 0.3, 0.0)}, 1.00 + 0.01 * i).front());
  }
  // Frame 4 (40ms, far earlier than 200ms timeout): 4th consistent pose re-baselines cleanly.
  EXPECT_TRUE(gate.filter({makePose("3", 3.0, 0.2, 0.3, 0.0)}, 1.04).front());
  EXPECT_TRUE(gate.filter({makePose("3", 3.01, 0.2, 0.3, 0.0)}, 1.05).front());

  // Random jumping garbage is mutually inconsistent and must NEVER trigger the safety valve.
  const double garbage_x[] = {5.5, 1.0, 7.0, 0.5, 6.2};
  for (int i = 0; i < 5; ++i) {
    EXPECT_FALSE(gate.filter({makePose("3", garbage_x[i], 0.2, 0.3, 0.0)}, 1.06 + 0.01 * i).front())
      << "garbage step " << i;
  }
}

TEST(PoseContinuity, MultiTargetOneToOneMatchingPreventsHistoryCollision)
{
  PoseContinuityGate gate;
  const auto left = makePose("3", 3.0, -0.8, 0.2, 0.0);
  const auto right = makePose("3", 3.0, 0.8, 0.2, 0.2);
  auto keep0 = gate.filter({left, right}, 1.00);
  ASSERT_EQ(keep0.size(), 2U);
  EXPECT_TRUE(keep0[0]);
  EXPECT_TRUE(keep0[1]);

  // Swap order on subsequent frames: 1-to-1 matching keeps both tracks distinct and accepted.
  auto keep1 = gate.filter(
    {makePose("3", 3.01, 0.81, 0.2, 0.21), makePose("3", 3.01, -0.79, 0.2, 0.01)}, 1.02);
  ASSERT_EQ(keep1.size(), 2U);
  EXPECT_TRUE(keep1[0]);
  EXPECT_TRUE(keep1[1]);
  EXPECT_EQ(gate.diagnostic().rejected, 0U);
}
