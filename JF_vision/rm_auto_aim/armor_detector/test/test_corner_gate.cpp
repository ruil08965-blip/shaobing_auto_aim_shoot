// Copyright 2026. Licensed under the Apache License, Version 2.0.
//
// 阶段1回归：角点质量门（单帧合法性、按轨时序异常、关联歧义、策略纯函数）。
// 只测试识别链输出之后的评估模块；不涉及检测/分类/PnP 内部逻辑。

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "armor_detector/corner_gate.hpp"

using namespace fyt::auto_aim;
namespace
{
const cv::Size kSize(2000, 1000);

Armor makeArmor(
  float cx, float cy, float half_width = 40.0f, float half_height = 80.0f,
  const std::string & number = "3")
{
  Armor armor;
  armor.number = number;
  armor.confidence = 0.95f;
  armor.pose_points_valid = true;
  armor.center = {cx, cy};
  armor.corners = {
    {{cx - half_width, cy + half_height},
     {cx - half_width, cy - half_height},
     {cx + half_width, cy - half_height},
     {cx + half_width, cy + half_height}}};
  return armor;
}

Armor rotatedAndShifted(Armor armor, double degrees, float shift_x, float shift_y)
{
  const double radians = degrees * 3.14159265358979323846 / 180.0;
  const double cosine = std::cos(radians), sine = std::sin(radians);
  for (auto & corner : armor.corners) {
    const float x = corner.x - armor.center.x;
    const float y = corner.y - armor.center.y;
    corner = {
      static_cast<float>(armor.center.x + shift_x + cosine * x - sine * y),
      static_cast<float>(armor.center.y + shift_y + sine * x + cosine * y)};
  }
  armor.center.x += shift_x;
  armor.center.y += shift_y;
  return armor;
}

std::vector<CornerGateResult> feed(
  CornerGate & gate, const std::vector<Armor> & armors, double stamp)
{
  auto results = gate.evaluate(armors, stamp, kSize, "camera");
  gate.commit(armors, results, stamp);
  return results;
}

CornerGate makeGate()
{
  CornerGateOptions options;
  options.suspect_policy = "skip";
  return CornerGate{options};
}
}  // namespace

TEST(CornerGate, FirstObservationIsValidWithoutHistory)
{
  auto gate = makeGate();
  const auto results = gate.evaluate({makeArmor(500, 300)}, 1.0, kSize, "camera");
  ASSERT_EQ(results.size(), 1U);
  EXPECT_EQ(results.front().status, CornerGateStatus::VALID);
  EXPECT_FALSE(results.front().history_used);
  EXPECT_NE(results.front().reason_bits & CornerGateReason::NO_HISTORY, 0U);
  EXPECT_EQ(gate.diagnostic().valid, 1U);
  EXPECT_EQ(gate.diagnostic().no_history, 1U);
}

TEST(CornerGate, StaticSequenceStaysValidWithHistory)
{
  auto gate = makeGate();
  feed(gate, {makeArmor(500, 300)}, 1.0);
  const auto results = feed(gate, {makeArmor(500, 300)}, 1.03);
  ASSERT_EQ(results.size(), 1U);
  EXPECT_EQ(results.front().status, CornerGateStatus::VALID);
  EXPECT_TRUE(results.front().history_used);
  EXPECT_EQ(results.front().reason_bits, 0U);
  EXPECT_NEAR(results.front().track_age, 0.03, 1e-9);
}

TEST(CornerGate, SingleCornerSpikeBecomesSuspectAndDoesNotUpdateHistory)
{
  auto gate = makeGate();
  feed(gate, {makeArmor(500, 300)}, 1.0);
  feed(gate, {makeArmor(500, 300)}, 1.06);

  Armor spike = makeArmor(500, 300);
  spike.corners[2].x += 35.0f;
  spike.corners[2].y += 12.0f;
  const auto results = gate.evaluate({spike}, 1.09, kSize, "camera");
  ASSERT_EQ(results.size(), 1U);
  EXPECT_EQ(results.front().status, CornerGateStatus::SUSPECT);
  // 单角尖峰可能由边长跳变或单角离群触发，二者都判 SUSPECT。
  EXPECT_NE(
    results.front().reason_bits &
      (CornerGateReason::SINGLE_CORNER_OUTLIER | CornerGateReason::EDGE_JUMP),
    0U);

  // 尖峰帧不写入历史：恢复后的正常观测仍与 1.06 的历史比较并通过。
  const auto restored = feed(gate, {makeArmor(500, 300)}, 1.12);
  ASSERT_EQ(restored.size(), 1U);
  EXPECT_EQ(restored.front().status, CornerGateStatus::VALID);
}

TEST(CornerGate, TrapezoidPerspectiveChangeIsNotRejected)
{
  auto gate = makeGate();
  feed(gate, {makeArmor(500, 300)}, 1.0);
  Armor trapezoid = makeArmor(500, 300);
  trapezoid.corners = {{{460, 380}, {470, 230}, {530, 230}, {540, 380}}};
  const auto results = gate.evaluate({trapezoid}, 1.03, kSize, "camera");
  ASSERT_EQ(results.size(), 1U);
  EXPECT_EQ(results.front().status, CornerGateStatus::VALID);
  EXPECT_EQ(
    results.front().reason_bits & (CornerGateReason::SINGLE_CORNER_OUTLIER |
                                   CornerGateReason::EDGE_JUMP | CornerGateReason::AREA_JUMP),
    0U);
}

TEST(CornerGate, FastRigidMotionIsNotRejected)
{
  auto gate = makeGate();
  feed(gate, {makeArmor(500, 300)}, 1.0);
  const auto moved = rotatedAndShifted(makeArmor(500, 300), 10.0, 60.0f, -30.0f);
  const auto results = gate.evaluate({moved}, 1.03, kSize, "camera");
  ASSERT_EQ(results.size(), 1U);
  EXPECT_EQ(results.front().status, CornerGateStatus::VALID);
  EXPECT_TRUE(results.front().history_used);
}

TEST(CornerGate, FarCenterJumpStartsNewTrackWithoutRejection)
{
  auto gate = makeGate();
  feed(gate, {makeArmor(500, 300)}, 1.0);
  // 中心远跳超出关联门：按新轨处理而不是判 INVALID，避免误拒真实快速运动；
  // 下游三维 EKF 还有自己的位置门限。
  const auto results = gate.evaluate({makeArmor(1200, 300)}, 1.03, kSize, "camera");
  ASSERT_EQ(results.size(), 1U);
  EXPECT_EQ(results.front().status, CornerGateStatus::VALID);
  EXPECT_FALSE(results.front().history_used);
  EXPECT_NE(results.front().reason_bits & CornerGateReason::NO_HISTORY, 0U);
}

TEST(CornerGate, MalformedQuadsAreInvalid)
{
  auto gate = makeGate();
  Armor not_finite = makeArmor(500, 300);
  not_finite.corners[1].x = std::numeric_limits<float>::quiet_NaN();
  auto result = gate.evaluate({not_finite}, 1.0, kSize, "camera").front();
  EXPECT_EQ(result.status, CornerGateStatus::INVALID);
  EXPECT_NE(result.reason_bits & CornerGateReason::NOT_FINITE, 0U);

  Armor bow_tie = makeArmor(500, 300);
  std::swap(bow_tie.corners[1], bow_tie.corners[2]);
  result = gate.evaluate({bow_tie}, 1.1, kSize, "camera").front();
  EXPECT_EQ(result.status, CornerGateStatus::INVALID);
  EXPECT_NE(result.reason_bits & CornerGateReason::NON_CONVEX, 0U);

  Armor tiny = makeArmor(500, 300, 1.0f, 1.0f);
  result = gate.evaluate({tiny}, 1.2, kSize, "camera").front();
  EXPECT_EQ(result.status, CornerGateStatus::INVALID);
  EXPECT_NE(result.reason_bits & CornerGateReason::DEGENERATE, 0U);
}

TEST(CornerGate, TimestampRollbackResetsHistory)
{
  auto gate = makeGate();
  feed(gate, {makeArmor(500, 300)}, 2.0);
  const auto reset = gate.evaluate({makeArmor(500, 300)}, 1.5, kSize, "camera");
  ASSERT_EQ(reset.size(), 1U);
  EXPECT_EQ(reset.front().status, CornerGateStatus::VALID);
  EXPECT_FALSE(reset.front().history_used);
  EXPECT_GE(gate.diagnostic().reset_count, 1U);
  feed(gate, {makeArmor(500, 300)}, 1.53);
  const auto resumed = feed(gate, {makeArmor(500, 300)}, 1.56);
  EXPECT_TRUE(resumed.front().history_used);
}

TEST(CornerGate, AmbiguousAssociationDoesNotUpdateOrReject)
{
  auto gate = makeGate();
  feed(gate, {makeArmor(400, 300), makeArmor(450, 300)}, 1.0);
  const auto results = gate.evaluate({makeArmor(425, 300)}, 1.03, kSize, "camera");
  ASSERT_EQ(results.size(), 1U);
  EXPECT_EQ(results.front().status, CornerGateStatus::VALID);
  EXPECT_TRUE(results.front().ambiguous);
  EXPECT_FALSE(results.front().history_used);
  EXPECT_NE(results.front().reason_bits & CornerGateReason::AMBIGUOUS_MATCH, 0U);
}

TEST(CornerGate, SuspectPolicySelectsPoseInputs)
{
  std::vector<CornerGateResult> results(3);
  results[0].status = CornerGateStatus::VALID;
  results[1].status = CornerGateStatus::SUSPECT;
  results[2].status = CornerGateStatus::INVALID;
  EXPECT_EQ(CornerGate::poseInputIndices(results, "skip"), std::vector<size_t>{0});
  EXPECT_EQ(CornerGate::poseInputIndices(results, "pass"), (std::vector<size_t>{0, 1}));
}

TEST(CornerGate, RejectsInvalidOptions)
{
  CornerGateOptions options;
  options.suspect_policy = "unknown";
  EXPECT_THROW(options.validate(), std::invalid_argument);
  options = CornerGateOptions{};
  options.max_edge_change_ratio = 0.0;
  EXPECT_THROW(options.validate(), std::invalid_argument);
}

TEST(CornerGate, SafetyValveForcesPassAfterConsecutiveRejections)
{
  CornerGateOptions options;
  options.max_consecutive_rejections = 2;
  CornerGate gate(options);
  feed(gate, {makeArmor(500, 300)}, 1.0);

  Armor spike = makeArmor(500, 300);
  spike.corners[2].x += 35.0f;
  spike.corners[2].y += 12.0f;
  // 前两帧按阈值拒绝。
  EXPECT_EQ(feed(gate, {spike}, 1.03).front().status, CornerGateStatus::SUSPECT);
  EXPECT_EQ(feed(gate, {spike}, 1.06).front().status, CornerGateStatus::SUSPECT);
  // 第三帧触发安全阀：强制放行并重建历史，避免连续掉帧。
  const auto forced = feed(gate, {spike}, 1.09);
  ASSERT_EQ(forced.size(), 1U);
  EXPECT_EQ(forced.front().status, CornerGateStatus::VALID);
  EXPECT_TRUE(forced.front().forced_pass);
  EXPECT_NE(forced.front().reason_bits & CornerGateReason::FORCED_PASS, 0U);
  // 重建历史后相同几何继续 VALID，且不再触发安全阀。
  const auto continued = feed(gate, {spike}, 1.12);
  ASSERT_EQ(continued.size(), 1U);
  EXPECT_EQ(continued.front().status, CornerGateStatus::VALID);
  EXPECT_FALSE(continued.front().forced_pass);
  EXPECT_EQ(continued.front().reason_bits & CornerGateReason::FORCED_PASS, 0U);
}

TEST(CornerGate, ZeroConsecutiveRejectionsPassesTemporalAnomalies)
{
  CornerGateOptions options;
  options.max_consecutive_rejections = 0;
  CornerGate gate(options);
  feed(gate, {makeArmor(500, 300)}, 1.0);

  Armor spike = makeArmor(500, 300);
  spike.corners[2].x += 35.0f;
  spike.corners[2].y += 12.0f;
  const auto results = feed(gate, {spike}, 1.03);
  ASSERT_EQ(results.size(), 1U);
  EXPECT_EQ(results.front().status, CornerGateStatus::VALID);
  EXPECT_TRUE(results.front().forced_pass);
  EXPECT_NE(results.front().reason_bits & CornerGateReason::FORCED_PASS, 0U);
}

TEST(CornerGate, SafetyValveNeverPassesSingleFrameInvalidGeometry)
{
  CornerGateOptions options;
  options.max_consecutive_rejections = 0;
  CornerGate gate(options);
  Armor broken = makeArmor(500, 300);
  broken.corners[1].x = std::numeric_limits<float>::quiet_NaN();
  for (int frame = 0; frame < 3; ++frame) {
    const auto results = gate.evaluate({broken}, 1.0 + 0.03 * frame, kSize, "camera");
    ASSERT_EQ(results.size(), 1U);
    EXPECT_EQ(results.front().status, CornerGateStatus::INVALID);
    EXPECT_FALSE(results.front().forced_pass);
  }
}

namespace
{
cv::Matx33d rotationY(double rad)
{
  const double c = std::cos(rad), s = std::sin(rad);
  return {c, 0.0, s, 0.0, 1.0, 0.0, -s, 0.0, c};
}

Armor projectWorldQuad(
  const std::array<cv::Vec3d, 4> & world_corners, const CameraRotationContext & ctx)
{
  Armor armor;
  armor.number = "3";
  armor.confidence = 0.95f;
  armor.pose_points_valid = true;
  cv::Point2f center(0, 0);
  for (size_t i = 0; i < 4; ++i) {
    const cv::Vec3d p_cam = ctx.r_world_cam.t() * world_corners[i];
    const cv::Vec3d uvw = ctx.k * (p_cam * (1.0 / p_cam[2]));
    armor.corners[i] = {static_cast<float>(uvw[0]), static_cast<float>(uvw[1])};
    center += armor.corners[i];
  }
  armor.center = center * 0.25f;
  return armor;
}
}  // namespace

TEST(CornerGate, BorderToleranceAllowsSmallVirtualCornerOverhang)
{
  Armor near_edge = makeArmor(38.0f, 300.0f, 40.0f, 80.0f);  // left corners at x = -2.0
  CornerGate strict_gate;
  const auto strict = strict_gate.evaluate({near_edge}, 1.0, kSize, "camera");
  ASSERT_EQ(strict.size(), 1U);
  EXPECT_EQ(strict.front().status, CornerGateStatus::INVALID);
  EXPECT_NE(strict.front().reason_bits & CornerGateReason::OUT_OF_IMAGE, 0U);

  CornerGateOptions tolerant_options;
  tolerant_options.border_tolerance_px = 4.0;
  CornerGate tolerant_gate(tolerant_options);
  const auto ok = tolerant_gate.evaluate({near_edge}, 1.0, kSize, "camera");
  ASSERT_EQ(ok.size(), 1U);
  EXPECT_EQ(ok.front().status, CornerGateStatus::VALID);

  Armor way_out = makeArmor(30.0f, 300.0f, 40.0f, 80.0f);  // left corners at x = -10.0
  const auto bad = tolerant_gate.evaluate({way_out}, 1.03, kSize, "camera");
  ASSERT_EQ(bad.size(), 1U);
  EXPECT_EQ(bad.front().status, CornerGateStatus::INVALID);
}

TEST(CornerGate, CameraRotationCompensationMatchesStaticTargetAcrossFastGimbalYaw)
{
  const std::array<double, 9> k{1000.0, 0.0, 720.0, 0.0, 1000.0, 540.0, 0.0, 0.0, 1.0};
  const std::array<cv::Vec3d, 4> world_quad{{
    {-0.08, 0.16, 2.0},
    {-0.08, -0.16, 2.0},
    {0.08, -0.16, 2.0},
    {0.08, 0.16, 2.0},
  }};
  const auto ctx0 = makeCameraRotationContext(k, rotationY(0.0));
  const auto ctx1 = makeCameraRotationContext(k, rotationY(15.0 * CV_PI / 180.0));
  const Armor frame0 = projectWorldQuad(world_quad, ctx0);
  const Armor frame1 = projectWorldQuad(world_quad, ctx1);
  // 15 deg yaw shifts the stationary target ~268 px across the image.
  ASSERT_GT(cv::norm(frame1.center - frame0.center), 250.0);

  auto gate = makeGate();
  const auto r0 = gate.evaluate({frame0}, 1.0, kSize, "camera", ctx0);
  gate.commit({frame0}, r0, 1.0);
  const auto r1 = gate.evaluate({frame1}, 1.01, kSize, "camera", ctx1);
  gate.commit({frame1}, r1, 1.01);
  ASSERT_EQ(r1.size(), 1U);
  EXPECT_EQ(r1.front().status, CornerGateStatus::VALID);
  EXPECT_TRUE(r1.front().history_used);
  EXPECT_LT(r1.front().center_error, 1.0);
  EXPECT_LT(r1.front().edge_change_ratio, 0.01);
}

TEST(CornerGate, CameraRotationOver75DegDoesNotFlipOrFalseMatch)
{
  const std::array<double, 9> k{1000.0, 0.0, 720.0, 0.0, 1000.0, 540.0, 0.0, 0.0, 1.0};
  const auto ctx0 = makeCameraRotationContext(k, rotationY(0.0));
  const auto ctx_flip = makeCameraRotationContext(k, rotationY(CV_PI));  // 180 deg spin
  auto gate = makeGate();
  const Armor a = makeArmor(720, 540);
  const auto r0 = gate.evaluate({a}, 1.0, kSize, "camera", ctx0);
  gate.commit({a}, r0, 1.0);
  const auto r1 = gate.evaluate({a}, 1.01, kSize, "camera", ctx_flip);
  ASSERT_EQ(r1.size(), 1U);
  EXPECT_EQ(r1.front().status, CornerGateStatus::VALID);
  EXPECT_FALSE(r1.front().history_used);
  EXPECT_NE(r1.front().reason_bits & CornerGateReason::NO_HISTORY, 0U);
}
