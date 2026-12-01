// Copyright (C) FYT Vision Group. All rights reserved.
// Licensed under the Apache License, Version 2.0.

#include <gtest/gtest.h>

#include <Eigen/Dense>
#include <array>
#include <cmath>
#include <limits>
#include <memory>
#include <opencv2/calib3d.hpp>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "armor_detector/armor_pose_estimator.hpp"
#include "armor_detector/types.hpp"

namespace fyt::auto_aim
{
namespace
{

constexpr double DEG_TO_RAD = CV_PI / 180.0;

Eigen::Matrix3d opticalToLevel()
{
  Eigen::Matrix3d rotation;
  rotation << 0, 0, 1, -1, 0, 0, 0, -1, 0;
  return rotation;
}

Eigen::Matrix3d cameraRotation(double yaw_deg = 0, double pitch_deg = 0, double roll_deg = 0)
{
  return (Eigen::AngleAxisd(yaw_deg * DEG_TO_RAD, Eigen::Vector3d::UnitZ()) *
          Eigen::AngleAxisd(pitch_deg * DEG_TO_RAD, Eigen::Vector3d::UnitY()) *
          Eigen::AngleAxisd(roll_deg * DEG_TO_RAD, Eigen::Vector3d::UnitX()))
           .toRotationMatrix() *
         opticalToLevel();
}

sensor_msgs::msg::CameraInfo::SharedPtr makeCamera()
{
  auto camera = std::make_shared<sensor_msgs::msg::CameraInfo>();
  camera->width = 1440;
  camera->height = 1080;
  camera->distortion_model = "plumb_bob";
  camera->k = {2500, 0, 720, 0, 2490, 540, 0, 0, 1};
  // Include radial and tangential distortion, so pinhole-only BA cannot pass.
  camera->d = {0.12, -0.07, 0.003, -0.002, 0.015};
  return camera;
}

cv::Mat toCv(const Eigen::Matrix3d & matrix)
{
  cv::Mat result(3, 3, CV_64F);
  for (int row = 0; row < 3; ++row) {
    for (int col = 0; col < 3; ++col) {
      result.at<double>(row, col) = matrix(row, col);
    }
  }
  return result;
}

// Render the same physical plate model as the detector. The requested yaw is
// relative to the horizontal camera-to-plate ray, not the world's absolute yaw.
Armor renderArmor(
  const sensor_msgs::msg::CameraInfo & camera, const Eigen::Matrix3d & R_world_camera,
  const Eigen::Vector3d & t_camera_armor, double relative_yaw_deg, double pitch_deg = 15,
  const std::string & number = "3",
  const std::vector<cv::Point3f> & points = TargetGeometry{}.objectPoints<cv::Point3f>())
{
  const Eigen::Vector3d ray_world = R_world_camera * t_camera_armor;
  const double world_yaw = std::atan2(ray_world.y(), ray_world.x()) + relative_yaw_deg * DEG_TO_RAD;
  const Eigen::Matrix3d R_world_armor =
    (Eigen::AngleAxisd(world_yaw, Eigen::Vector3d::UnitZ()) *
     Eigen::AngleAxisd(pitch_deg * DEG_TO_RAD, Eigen::Vector3d::UnitY()))
      .toRotationMatrix();
  const Eigen::Matrix3d R_camera_armor = R_world_camera.transpose() * R_world_armor;
  cv::Mat rvec;
  cv::Rodrigues(toCv(R_camera_armor), rvec);
  const cv::Mat tvec =
    (cv::Mat_<double>(3, 1) << t_camera_armor.x(), t_camera_armor.y(), t_camera_armor.z());
  const cv::Mat K(3, 3, CV_64F, const_cast<double *>(camera.k.data()));
  const cv::Mat distortion(
    1, static_cast<int>(camera.d.size()), CV_64F, const_cast<double *>(camera.d.data()));
  std::vector<cv::Point2f> projected;
  cv::projectPoints(points, rvec, tvec, K, distortion, projected);

  Armor armor;
  armor.type = ArmorType::SMALL;
  armor.number = number;
  armor.confidence = 0.99f;
  // These are independently projected, current synthetic physical landmarks.
  armor.pose_points_valid = true;
  std::copy(projected.begin(), projected.end(), armor.corners.begin());
  armor.center = (projected[0] + projected[1] + projected[2] + projected[3]) * 0.25f;
  return armor;
}

TEST(ArmorPoseEstimatorTest, RejectsUnverifiedEnvelopeAndCoastingPrediction)
{
  const auto camera = makeCamera();
  const auto rotation = cameraRotation();
  auto armor = renderArmor(*camera, rotation, {0.2, 0.1, 3.0}, 25.0);
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(false);
  armor.pose_points_valid = false;
  EXPECT_TRUE(estimator.extractArmorPoses({armor}, rotation, Eigen::Vector3d::Zero(), 1.0).empty());
  armor.pose_points_valid = true;
  EXPECT_EQ(
    estimator.extractArmorPoses({armor}, rotation, Eigen::Vector3d::Zero(), 1.1).size(), 1U);
}

void expectFinitePose(const rm_interfaces::msg::Armor & armor)
{
  const auto & p = armor.pose.position;
  const auto & q = armor.pose.orientation;
  EXPECT_TRUE(std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z));
  EXPECT_TRUE(std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z) && std::isfinite(q.w));
  EXPECT_NEAR(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w, 1, 1e-6);
  EXPECT_GT(p.z, 0);
}

Armor perturbLandmarks(const Armor & armor, std::mt19937 & generator, double sigma)
{
  std::normal_distribution<float> noise(0, static_cast<float>(sigma));
  auto point = [&](const cv::Point2f & p) {
    return cv::Point2f(p.x + noise(generator), p.y + noise(generator));
  };
  Armor perturbed = armor;
  for (size_t i = 0; i < armor.corners.size(); ++i) perturbed.corners[i] = point(armor.corners[i]);
  perturbed.center =
    (perturbed.corners[0] + perturbed.corners[1] + perturbed.corners[2] + perturbed.corners[3]) *
    0.25f;
  return perturbed;
}

TEST(ArmorPoseEstimatorTest, DistortedSmallArmorDistinguishesBothThirtyDegreeSigns)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation();
  const Eigen::Vector3d position(0.7, -0.25, 3);
  for (const double yaw : {-30.0, 30.0}) {
    SCOPED_TRACE(yaw);
    ArmorPoseEstimator estimator(camera);
    estimator.enableBA(true);
    const auto armor = renderArmor(*camera, R, position, yaw);
    const auto result = estimator.extractArmorPoses({armor}, R);
    ASSERT_EQ(result.size(), 1U);
    ASSERT_EQ(estimator.orientations().size(), 1U);
    const auto & orientation = estimator.orientations().front();
    EXPECT_EQ(orientation.direction, yaw > 0 ? ArmorDirection::LEFT : ArmorDirection::RIGHT);
    EXPECT_NEAR(orientation.relative_yaw_deg, yaw, 1.0);
    EXPECT_LT(orientation.reprojection_error_px, 0.05);
    EXPECT_GT(orientation.confidence, 0);
    EXPECT_LE(orientation.confidence, 1);
    EXPECT_TRUE(orientation.refined);
    EXPECT_FALSE(orientation.used_history);
    EXPECT_NEAR(result[0].pose.position.x, position.x(), 0.02);
    EXPECT_NEAR(result[0].pose.position.y, position.y(), 0.02);
    EXPECT_NEAR(result[0].pose.position.z, position.z(), 0.02);
    expectFinitePose(result[0]);
  }
}

TEST(ArmorPoseEstimatorTest, CameraRollYawAndOffAxisTargetPreserveRelativeDirection)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation(47, -7, 14);
  for (const double yaw : {-30.0, 30.0}) {
    SCOPED_TRACE(yaw);
    ArmorPoseEstimator estimator(camera);
    estimator.enableBA(true);
    const auto armor = renderArmor(*camera, R, Eigen::Vector3d(-0.6, 0.2, 3), yaw);
    const auto result = estimator.extractArmorPoses({armor}, R);
    ASSERT_EQ(result.size(), 1U);
    ASSERT_EQ(estimator.orientations().size(), 1U);
    const auto & orientation = estimator.orientations().front();
    EXPECT_NEAR(orientation.relative_yaw_deg, yaw, 1.0);
    EXPECT_EQ(orientation.direction, yaw > 0 ? ArmorDirection::LEFT : ArmorDirection::RIGHT);
    expectFinitePose(result[0]);
  }
}

TEST(ArmorPoseEstimatorTest, OutpostUsesItsOppositeMountingPitch)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation(20, 3, -8);
  for (const double yaw : {-30.0, 30.0}) {
    ArmorPoseEstimator estimator(camera);
    estimator.enableBA(true);
    PoseEstimatorOptions profile;
    profile.model_number_ids = {"outpost"};
    estimator.setOptions(profile);
    const auto armor =
      renderArmor(*camera, R, Eigen::Vector3d(0.25, 0.1, 2.5), yaw, -15, "outpost");
    const auto result = estimator.extractArmorPoses({armor}, R);
    ASSERT_EQ(result.size(), 1U);
    ASSERT_EQ(estimator.orientations().size(), 1U);
    EXPECT_NEAR(estimator.orientations()[0].relative_yaw_deg, yaw, 1.0);
    EXPECT_EQ(
      estimator.orientations()[0].direction,
      yaw > 0 ? ArmorDirection::LEFT : ArmorDirection::RIGHT);
  }
}

TEST(ArmorPoseEstimatorTest, FaceOnArmorIsFrontRatherThanForcedLeftOrRight)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation();
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(true);
  const auto armor = renderArmor(*camera, R, Eigen::Vector3d(0, 0, 2), 0);
  const auto result = estimator.extractArmorPoses({armor}, R);
  ASSERT_EQ(result.size(), 1U);
  ASSERT_EQ(estimator.orientations().size(), 1U);
  EXPECT_EQ(estimator.orientations()[0].direction, ArmorDirection::FRONT);
  EXPECT_NEAR(estimator.orientations()[0].relative_yaw_deg, 0, 1.0);
}

TEST(ArmorPoseEstimatorTest, DisplaySignCanBeCalibratedWithoutChangingPublishedPose)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation();
  const auto armor = renderArmor(*camera, R, Eigen::Vector3d(0.1, 0, 2), 30);
  ArmorPoseEstimator normal(camera);
  normal.enableBA(true);
  const auto normal_pose = normal.extractArmorPoses({armor}, R);
  ArmorPoseEstimator reversed(camera);
  reversed.enableBA(true);
  PoseEstimatorOptions options;
  options.yaw_display_sign = -1;
  reversed.setOptions(options);
  const auto reversed_pose = reversed.extractArmorPoses({armor}, R);
  ASSERT_EQ(normal_pose.size(), 1U);
  ASSERT_EQ(reversed_pose.size(), 1U);
  ASSERT_EQ(normal.orientations().size(), 1U);
  ASSERT_EQ(reversed.orientations().size(), 1U);
  EXPECT_EQ(normal.orientations()[0].direction, ArmorDirection::LEFT);
  EXPECT_EQ(reversed.orientations()[0].direction, ArmorDirection::RIGHT);
  EXPECT_NEAR(
    reversed.orientations()[0].relative_yaw_deg, -normal.orientations()[0].relative_yaw_deg, 1e-5);
  const auto & a = normal_pose[0].pose.orientation;
  const auto & b = reversed_pose[0].pose.orientation;
  EXPECT_NEAR(std::abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w), 1, 1e-6);
}

TEST(ArmorPoseEstimatorTest, SmallDistantPlateReportsUnknown)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation();
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(true);
  const auto armor = renderArmor(*camera, R, Eigen::Vector3d(0, 0, 50), 30);
  const auto result = estimator.extractArmorPoses({armor}, R);
  ASSERT_EQ(result.size(), 1U);
  ASSERT_EQ(estimator.orientations().size(), 1U);
  EXPECT_EQ(estimator.orientations()[0].direction, ArmorDirection::UNKNOWN);
}

TEST(ArmorPoseEstimatorTest, UnconstrainedPlanarAmbiguityIsNotGivenFalseCertainty)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation();
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(true);
  PoseEstimatorOptions options;
  options.armor_pitch_deg = 0;
  estimator.setOptions(options);
  const auto armor = renderArmor(*camera, R, Eigen::Vector3d(0, 0, 8), 30, 0);
  const auto result = estimator.extractArmorPoses({armor}, R);
  ASSERT_EQ(result.size(), 1U);
  ASSERT_EQ(estimator.orientations().size(), 1U);
  EXPECT_EQ(estimator.orientations()[0].direction, ArmorDirection::UNKNOWN);
  EXPECT_FALSE(estimator.orientations()[0].used_history);
}

TEST(ArmorPoseEstimatorTest, InvalidLandmarksAreSkippedAndSourceIndicesRemainCorrect)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation();
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(true);
  const auto good = renderArmor(*camera, R, Eigen::Vector3d(0, 0, 2), 30);
  auto invalid = good;
  invalid.corners[1].x = std::numeric_limits<float>::quiet_NaN();
  const auto result = estimator.extractArmorPoses({invalid, good}, R);
  ASSERT_EQ(result.size(), 1U);
  ASSERT_EQ(estimator.orientations().size(), 1U);
  EXPECT_EQ(estimator.orientations()[0].source_index, 1U);
  expectFinitePose(result[0]);

  auto degenerate = good;
  degenerate.corners[1] = degenerate.corners[0];
  EXPECT_TRUE(estimator.extractArmorPoses({degenerate}, R).empty());
  EXPECT_TRUE(estimator.orientations().empty());
  EXPECT_TRUE(estimator.extractArmorPoses({}, R).empty());
  EXPECT_TRUE(estimator.orientations().empty());
}

TEST(ArmorPoseEstimatorTest, SameNumberPlatesRemainSeparateWhenInputOrderChanges)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation();
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(true);
  const auto left = renderArmor(*camera, R, Eigen::Vector3d(-0.55, 0, 3), 30);
  const auto right = renderArmor(*camera, R, Eigen::Vector3d(0.55, 0, 3), -30);
  ASSERT_EQ(estimator.extractArmorPoses({left, right}, R, Eigen::Vector3d::Zero(), 1).size(), 2U);
  const auto result = estimator.extractArmorPoses({right, left}, R, Eigen::Vector3d::Zero(), 1.03);
  ASSERT_EQ(result.size(), 2U);
  ASSERT_EQ(estimator.orientations().size(), 2U);
  EXPECT_EQ(estimator.orientations()[0].direction, ArmorDirection::RIGHT);
  EXPECT_EQ(estimator.orientations()[1].direction, ArmorDirection::LEFT);
  EXPECT_NEAR(estimator.orientations()[0].relative_yaw_deg, -30, 1.0);
  EXPECT_NEAR(estimator.orientations()[1].relative_yaw_deg, 30, 1.0);
}

TEST(ArmorPoseEstimatorTest, ExpiredHistoryDoesNotOverrideNewGeometry)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation();
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(true);
  const auto first = renderArmor(*camera, R, Eigen::Vector3d(0, 0, 3), 30);
  ASSERT_EQ(estimator.extractArmorPoses({first}, R, Eigen::Vector3d::Zero(), 1).size(), 1U);
  const auto fresh = renderArmor(*camera, R, Eigen::Vector3d(0, 0, 3), -30);
  ASSERT_EQ(estimator.extractArmorPoses({fresh}, R, Eigen::Vector3d::Zero(), 2).size(), 1U);
  ASSERT_EQ(estimator.orientations().size(), 1U);
  EXPECT_FALSE(estimator.orientations()[0].used_history);
  EXPECT_EQ(estimator.orientations()[0].direction, ArmorDirection::RIGHT);
}

TEST(ArmorPoseEstimatorTest, InvalidIntrinsicsAndDistortionAreRejected)
{
  EXPECT_THROW(ArmorPoseEstimator(nullptr), std::invalid_argument);
  auto zero = makeCamera();
  zero->k.fill(0);
  EXPECT_THROW(ArmorPoseEstimator invalid(zero), std::invalid_argument);
  auto nan = makeCamera();
  nan->k[2] = std::numeric_limits<double>::quiet_NaN();
  EXPECT_THROW(ArmorPoseEstimator invalid(nan), std::invalid_argument);
  auto unsupported = makeCamera();
  unsupported->distortion_model = "equidistant";
  EXPECT_THROW(ArmorPoseEstimator invalid(unsupported), std::invalid_argument);
  auto wrong_count = makeCamera();
  wrong_count->d.resize(3);
  EXPECT_THROW(ArmorPoseEstimator invalid(wrong_count), std::invalid_argument);
  auto bad_distortion = makeCamera();
  bad_distortion->d[0] = std::numeric_limits<double>::infinity();
  EXPECT_THROW(ArmorPoseEstimator invalid(bad_distortion), std::invalid_argument);
}

TEST(ArmorPoseEstimatorTest, EmptyDistortionCoefficientsAreSupported)
{
  auto camera = makeCamera();
  camera->d.clear();
  const auto R = cameraRotation(10, -4, 5);
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(true);
  const auto armor = renderArmor(*camera, R, Eigen::Vector3d(0.2, -0.1, 2), -30);
  const auto result = estimator.extractArmorPoses({armor}, R);
  ASSERT_EQ(result.size(), 1U);
  ASSERT_EQ(estimator.orientations().size(), 1U);
  EXPECT_EQ(estimator.orientations()[0].direction, ArmorDirection::RIGHT);
  EXPECT_NEAR(estimator.orientations()[0].relative_yaw_deg, -30, 1.0);
  expectFinitePose(result[0]);
}

TEST(ArmorPoseEstimatorTest, InvalidOptionsAreRejectedBeforeEstimation)
{
  ArmorPoseEstimator estimator(makeCamera());
  PoseEstimatorOptions options;
  options.pixel_noise_std = 0;
  EXPECT_THROW(estimator.setOptions(options), std::invalid_argument);
  options = PoseEstimatorOptions{};
  options.max_yaw_std_deg = std::numeric_limits<double>::quiet_NaN();
  EXPECT_THROW(estimator.setOptions(options), std::invalid_argument);
  options = PoseEstimatorOptions{};
  options.armor_pitch_deg = 90;
  EXPECT_THROW(estimator.setOptions(options), std::invalid_argument);
  options = PoseEstimatorOptions{};
  options.history_max_error_increase_px = -1;
  EXPECT_THROW(estimator.setOptions(options), std::invalid_argument);
  options = PoseEstimatorOptions{};
  options.yaw_display_sign = 0;
  EXPECT_THROW(estimator.setOptions(options), std::invalid_argument);
  options = PoseEstimatorOptions{};
  options.refinement_iterations = 0;
  EXPECT_THROW(estimator.setOptions(options), std::invalid_argument);
}

TEST(ArmorPoseEstimatorTest, DisablingRefinementUsesRollAndHistoryWithoutClaimingRefined)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation();
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(false);
  // Pitched plate: the IPPE mirror has excessive world roll, so roll preference resolves it.
  const auto armor = renderArmor(*camera, R, Eigen::Vector3d(0.2, 0.1, 3), 30);
  const auto result = estimator.extractArmorPoses({armor}, R, Eigen::Vector3d::Zero(), 1.0);
  ASSERT_EQ(result.size(), 1U);
  ASSERT_EQ(estimator.orientations().size(), 1U);
  expectFinitePose(result[0]);
  EXPECT_FALSE(estimator.orientations()[0].refined);
  EXPECT_EQ(estimator.orientations()[0].direction, ArmorDirection::LEFT);
  EXPECT_NEAR(estimator.orientations()[0].relative_yaw_deg, 30.0, 2.0);
  EXPECT_GT(estimator.orientations()[0].confidence, 0);

  // Truly ambiguous planar case (on-axis, zero pitch, distant): remains UNKNOWN without BA.
  ArmorPoseEstimator ambiguous_estimator(camera);
  ambiguous_estimator.enableBA(false);
  PoseEstimatorOptions options;
  options.armor_pitch_deg = 0;
  ambiguous_estimator.setOptions(options);
  const auto flat = renderArmor(*camera, R, Eigen::Vector3d(0, 0, 8), 30, 0);
  const auto flat_result = ambiguous_estimator.extractArmorPoses({flat}, R);
  ASSERT_EQ(flat_result.size(), 1U);
  EXPECT_EQ(ambiguous_estimator.orientations()[0].direction, ArmorDirection::UNKNOWN);
}

TEST(ArmorPoseEstimatorTest, NoBaHistoryDisambiguatesSubsequentAmbiguousFrame)
{
  auto camera = makeCamera();
  camera->d.clear();
  const auto R = cameraRotation();
  const Eigen::Vector3d position(0.2, 0.1, 3);
  const auto clear = renderArmor(*camera, R, position, 30, 15);
  const auto left = renderArmor(*camera, R, position, 30, 0);
  const auto right = renderArmor(*camera, R, position, -30, 0);
  Armor ambiguous = left;
  for (size_t i = 0; i < ambiguous.corners.size(); ++i)
    ambiguous.corners[i] = (left.corners[i] + right.corners[i]) * 0.5f;
  ambiguous.center =
    (ambiguous.corners[0] + ambiguous.corners[1] + ambiguous.corners[2] + ambiguous.corners[3]) *
    0.25f;

  PoseEstimatorOptions options;
  options.max_yaw_std_deg = 90;
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(false);
  estimator.setOptions(options);
  ASSERT_EQ(estimator.extractArmorPoses({clear}, R, Eigen::Vector3d::Zero(), 1.0).size(), 1U);
  ASSERT_EQ(estimator.orientations()[0].direction, ArmorDirection::LEFT);
  EXPECT_FALSE(estimator.orientations()[0].used_history);

  ASSERT_EQ(estimator.extractArmorPoses({ambiguous}, R, Eigen::Vector3d::Zero(), 1.05).size(), 1U);
  EXPECT_TRUE(estimator.orientations()[0].used_history);
  EXPECT_EQ(estimator.orientations()[0].direction, ArmorDirection::LEFT);
  EXPECT_LE(estimator.orientations()[0].confidence, 0.6);

  // History expires after history_timeout without self-renewal.
  ASSERT_EQ(estimator.extractArmorPoses({ambiguous}, R, Eigen::Vector3d::Zero(), 1.25).size(), 1U);
  EXPECT_FALSE(estimator.orientations()[0].used_history);
  EXPECT_EQ(estimator.orientations()[0].direction, ArmorDirection::UNKNOWN);
}

TEST(ArmorPoseEstimatorTest, OneRefinedCandidateDoesNotImplyResolvedDirection)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation();
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(true);
  PoseEstimatorOptions options;
  // The off-axis IPPE mirror has nonzero world roll. A strict roll gate permits
  // only the true seed to refine, so no fair two-hypothesis comparison remains.
  options.max_roll_deg = 0.01;
  estimator.setOptions(options);
  const auto armor = renderArmor(*camera, R, Eigen::Vector3d(0.7, -0.25, 3), 30);
  const auto result = estimator.extractArmorPoses({armor}, R);
  ASSERT_EQ(result.size(), 1U);
  ASSERT_EQ(estimator.orientations().size(), 1U);
  expectFinitePose(result[0]);
  EXPECT_TRUE(estimator.orientations()[0].refined);
  EXPECT_EQ(estimator.orientations()[0].direction, ArmorDirection::UNKNOWN);
  EXPECT_DOUBLE_EQ(estimator.orientations()[0].confidence, 0);
  EXPECT_FALSE(estimator.orientations()[0].used_history);
}

TEST(ArmorPoseEstimatorTest, MildEndpointNoiseDoesNotProduceOppositeConfidentDirection)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation(25, -5, 9);
  std::mt19937 generator(20261031);
  for (const double yaw : {-30.0, 30.0}) {
    const auto original = renderArmor(*camera, R, Eigen::Vector3d(0.35, -0.15, 3), yaw);
    int recognized = 0;
    for (int sample = 0; sample < 12; ++sample) {
      SCOPED_TRACE(::testing::Message() << "yaw=" << yaw << ", sample=" << sample);
      ArmorPoseEstimator estimator(camera);
      estimator.enableBA(true);
      const auto noisy = perturbLandmarks(original, generator, 0.15);
      const auto result = estimator.extractArmorPoses({noisy}, R);
      ASSERT_EQ(result.size(), 1U);
      ASSERT_EQ(estimator.orientations().size(), 1U);
      const auto & orientation = estimator.orientations()[0];
      expectFinitePose(result[0]);
      if (orientation.direction != ArmorDirection::UNKNOWN) {
        ++recognized;
        EXPECT_EQ(orientation.direction, yaw > 0 ? ArmorDirection::LEFT : ArmorDirection::RIGHT);
        EXPECT_NEAR(orientation.relative_yaw_deg, yaw, 8.0);
      }
    }
    // Avoid a vacuous pass where every noisy, still well-resolved plate is UNKNOWN.
    EXPECT_GE(recognized, 9);
  }
}

TEST(ArmorPoseEstimatorTest, AmbiguousHistoryAssistanceExpiresWithoutSelfRenewal)
{
  auto camera = makeCamera();
  camera->d.clear();
  const auto R = cameraRotation();
  const Eigen::Vector3d position(0, 0, 3);
  const auto left = renderArmor(*camera, R, position, 30, 0);
  const auto right = renderArmor(*camera, R, position, -30, 0);
  Armor ambiguous = left;
  auto midpoint = [](const cv::Point2f & a, const cv::Point2f & b) { return (a + b) * 0.5f; };
  for (size_t i = 0; i < ambiguous.corners.size(); ++i)
    ambiguous.corners[i] = midpoint(left.corners[i], right.corners[i]);
  ambiguous.center =
    (ambiguous.corners[0] + ambiguous.corners[1] + ambiguous.corners[2] + ambiguous.corners[3]) *
    0.25f;

  PoseEstimatorOptions options;
  options.armor_pitch_deg = 0;
  // Isolate the discrete hypothesis/history decision from local angular variance.
  // This test does not assert that a zero-pitch plate is generally observable.
  options.max_yaw_std_deg = 90;
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(true);
  estimator.setOptions(options);
  ASSERT_EQ(estimator.extractArmorPoses({left}, R, Eigen::Vector3d::Zero(), 1).size(), 1U);
  ASSERT_EQ(estimator.orientations().size(), 1U);
  ASSERT_EQ(estimator.orientations()[0].direction, ArmorDirection::LEFT);
  EXPECT_FALSE(estimator.orientations()[0].used_history);

  ASSERT_EQ(estimator.extractArmorPoses({ambiguous}, R, Eigen::Vector3d::Zero(), 1.05).size(), 1U);
  ASSERT_EQ(estimator.orientations().size(), 1U);
  EXPECT_TRUE(estimator.orientations()[0].used_history);
  EXPECT_EQ(estimator.orientations()[0].direction, ArmorDirection::LEFT);
  EXPECT_LE(estimator.orientations()[0].confidence, 0.6);
  for (const double stamp : {1.10, 1.15}) {
    ASSERT_EQ(
      estimator.extractArmorPoses({ambiguous}, R, Eigen::Vector3d::Zero(), stamp).size(), 1U);
    EXPECT_TRUE(estimator.orientations()[0].used_history);
  }
  // Consecutive detections are < timeout apart, but the last independently
  // reliable geometric observation is now older than history_timeout.
  ASSERT_EQ(estimator.extractArmorPoses({ambiguous}, R, Eigen::Vector3d::Zero(), 1.21).size(), 1U);
  ASSERT_EQ(estimator.orientations().size(), 1U);
  EXPECT_FALSE(estimator.orientations()[0].used_history);
  EXPECT_EQ(estimator.orientations()[0].direction, ArmorDirection::UNKNOWN);
}

TEST(ArmorPoseEstimatorTest, UnconfiguredNumberRequiresExplicitGeometryProfile)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation();
  const Eigen::Vector3d position(0.2, 0.1, 3);
  for (bool use_ba : {false, true}) {
    ArmorPoseEstimator estimator(camera);
    estimator.enableBA(use_ba);
    auto armor = renderArmor(*camera, R, position, 30, 15, "2");
    EXPECT_TRUE(estimator.extractArmorPoses({armor}, R).empty());
    PoseEstimatorOptions profile;
    profile.model_number_ids = {"2"};
    estimator.setOptions(profile);
    const auto result = estimator.extractArmorPoses({armor}, R);
    ASSERT_EQ(result.size(), 1U);
    EXPECT_EQ(result[0].number, "2");
    EXPECT_EQ(result[0].type, "small");
    EXPECT_NEAR(result[0].pose.position.z, position.z(), 0.02);
    expectFinitePose(result[0]);
    armor.type = ArmorType::INVALID;
    EXPECT_TRUE(estimator.extractArmorPoses({armor}, R).empty());
  }
}

TEST(ArmorPoseEstimatorTest, MixedLedDigitsUseTheirOwnWidthAndBoardCenterWithAndWithoutBA)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation(12, -8, 3);
  // Independently derived from 160mm board, 37.9/70mm side margins and 8mm
  // top/bottom. Deliberately do not generate this fixture with production geometry.
  const std::vector<cv::Point3f> one_points{
    {0, 0.0421f, -0.072f}, {0, 0.0421f, 0.072f}, {0, -0.0100f, 0.072f}, {0, -0.0100f, -0.072f}};
  const Eigen::Vector3d one_position(-0.4, 0.1, 2.7), three_position(0.5, -0.2, 3.3);
  const auto one = renderArmor(*camera, R, one_position, -32, 15, "1", one_points);
  const auto three = renderArmor(*camera, R, three_position, 28);
  // 7: 160mm board, left/right 30/38mm, top/bottom 8mm. Origin stays at board centre.
  const std::vector<cv::Point3f> seven_points{
    {0, 0.050f, -0.072f}, {0, 0.050f, 0.072f}, {0, -0.042f, 0.072f}, {0, -0.042f, -0.072f}};
  const Eigen::Vector3d seven_position(0.1, -0.3, 3.0);
  const auto seven = renderArmor(*camera, R, seven_position, 20, 15, "7", seven_points);
  for (const bool ba : {false, true}) {
    SCOPED_TRACE(ba);
    ArmorPoseEstimator estimator(camera);
    estimator.enableBA(ba);
    for (const bool reverse : {false, true, false}) {
      const auto poses = estimator.extractArmorPoses(
        reverse ? std::vector<Armor>{seven, three, one} : std::vector<Armor>{one, three, seven}, R);
      ASSERT_EQ(poses.size(), 3U);
      for (const auto & pose : poses) {
        const auto & expected = pose.number == "1"
                                  ? one_position
                                  : (pose.number == "7" ? seven_position : three_position);
        EXPECT_NEAR(pose.pose.position.x, expected.x(), 0.002);
        EXPECT_NEAR(pose.pose.position.y, expected.y(), 0.002);
        EXPECT_NEAR(pose.pose.position.z, expected.z(), 0.005);
        expectFinitePose(pose);
      }
    }
  }
}

TEST(ArmorPoseEstimatorTest, ValidIntrinsicsStillRequireCalibrationDimensions)
{
  auto camera = makeCamera();
  camera->width = 0;
  EXPECT_THROW(ArmorPoseEstimator estimator(camera), std::invalid_argument);
}

TEST(ArmorPoseEstimatorTest, ReprojectionLimitAlsoRejectsUnrefinedPose)
{
  auto camera = makeCamera();
  const auto rotation = cameraRotation();
  auto armor = renderArmor(*camera, rotation, Eigen::Vector3d(0.2, 0.1, 3), 30);
  armor.corners[0].x += 2;
  ASSERT_TRUE(cv::isContourConvex(armor.landmarks()));
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(false);
  PoseEstimatorOptions options;
  options.max_reprojection_error_px = 0.05;
  estimator.setOptions(options);
  EXPECT_TRUE(estimator.extractArmorPoses({armor}, rotation).empty());
}

TEST(ArmorPoseEstimatorTest, RejectsUpsideDownAndOutOfRangePoses)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation();
  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(false);
  PoseEstimatorOptions options;
  options.min_distance_m = 0.25;
  options.max_distance_m = 12.0;
  options.max_valid_roll_deg = 60.0;
  options.max_valid_pitch_deg = 65.0;
  estimator.setOptions(options);

  // Valid target inside range and upright.
  const auto good = renderArmor(*camera, R, Eigen::Vector3d(0.1, 0.0, 3.0), 20, 0);
  ASSERT_EQ(estimator.extractArmorPoses({good}, R, Eigen::Vector3d::Zero(), 1.0).size(), 1U);

  // Upside-down 180-deg rotated corners must be rejected by world-roll guard.
  Armor upside_down = good;
  for (int i = 0; i < 4; ++i) upside_down.corners[i] = good.corners[(i + 2) % 4];
  EXPECT_TRUE(estimator.extractArmorPoses({upside_down}, R, Eigen::Vector3d::Zero(), 1.02).empty());

  // Out-of-range targets (too close or too far) must be rejected.
  const auto too_close = renderArmor(*camera, R, Eigen::Vector3d(0.0, 0.0, 0.15), 10, 0);
  const auto too_far = renderArmor(*camera, R, Eigen::Vector3d(0.0, 0.0, 18.0), 10, 0);
  EXPECT_TRUE(estimator.extractArmorPoses({too_close}, R, Eigen::Vector3d::Zero(), 1.04).empty());
  EXPECT_TRUE(estimator.extractArmorPoses({too_far}, R, Eigen::Vector3d::Zero(), 1.06).empty());
}

TEST(ArmorPoseEstimatorTest, AmbiguousZeroPitchNoBaKeepsContinuousBranchWithoutFalseCertainty)
{
  auto camera = makeCamera();
  camera->d.clear();
  const auto R = cameraRotation();
  const Eigen::Vector3d position(0.0, 0.0, 3.5);
  const auto plus_plate = renderArmor(*camera, R, position, 32, 0);
  const auto minus_plate = renderArmor(*camera, R, position, -32, 0);
  // Blend symmetrically so the two IPPE mirror solutions (±32 deg) have near-identical RMS.
  Armor base = plus_plate;
  for (size_t i = 0; i < 4; ++i)
    base.corners[i] = 0.5f * (plus_plate.corners[i] + minus_plate.corners[i]);
  base.center = 0.25f * (base.corners[0] + base.corners[1] + base.corners[2] + base.corners[3]);

  ArmorPoseEstimator estimator(camera);
  estimator.enableBA(false);
  PoseEstimatorOptions options;
  options.armor_pitch_deg = 0.0;
  estimator.setOptions(options);

  // Seed initial frame slightly favoring +32, then alternate tiny ±0.03 px bias toward -32 / +32.
  double prev_yaw = 0.0;
  bool has_prev = false;
  for (int frame = 0; frame < 12; ++frame) {
    Armor sample = base;
    const float w = (frame == 0 || frame % 2 == 0) ? 0.52f : 0.48f;
    for (size_t i = 0; i < 4; ++i)
      sample.corners[i] = w * plus_plate.corners[i] + (1.0f - w) * minus_plate.corners[i];
    sample.center =
      0.25f * (sample.corners[0] + sample.corners[1] + sample.corners[2] + sample.corners[3]);
    const auto poses =
      estimator.extractArmorPoses({sample}, R, Eigen::Vector3d::Zero(), 1.0 + 0.01 * frame);
    ASSERT_EQ(poses.size(), 1U);
    ASSERT_EQ(estimator.orientations().size(), 1U);
    const auto & q = poses[0].pose.orientation;
    const Eigen::Quaterniond quat(q.w, q.x, q.y, q.z);
    const Eigen::Vector3d world_normal = R * quat.toRotationMatrix().col(0);
    const double world_yaw = std::atan2(world_normal.y(), world_normal.x());
    if (has_prev) {
      const double diff =
        std::abs(std::atan2(std::sin(world_yaw - prev_yaw), std::cos(world_yaw - prev_yaw)));
      EXPECT_LT(diff * 180.0 / CV_PI, 15.0) << "frame=" << frame;
    }
    prev_yaw = world_yaw;
    has_prev = true;
    EXPECT_EQ(estimator.orientations()[0].direction, ArmorDirection::UNKNOWN);
  }
}

TEST(ArmorPoseEstimatorTest, ScaleAwareReprojectionAllowsCloseObliqueAndSteepPitch)
{
  const auto camera = makeCamera();
  const auto R = cameraRotation();
  // Close-range oblique plate projected then wrapped in an axis-aligned rectangle (rms ~ 5 px).
  const auto raw_oblique = renderArmor(*camera, R, Eigen::Vector3d(0.0, 0.0, 1.0), 45, 0);
  float xmin = raw_oblique.corners[0].x, xmax = xmin;
  float ymin = raw_oblique.corners[0].y, ymax = ymin;
  for (const auto & p : raw_oblique.corners) {
    xmin = std::min(xmin, p.x);
    xmax = std::max(xmax, p.x);
    ymin = std::min(ymin, p.y);
    ymax = std::max(ymax, p.y);
  }
  Armor rect_oblique = raw_oblique;
  rect_oblique.corners = {{{xmin, ymax}, {xmin, ymin}, {xmax, ymin}, {xmax, ymax}}};
  rect_oblique.center = {0.5f * (xmin + xmax), 0.5f * (ymin + ymax)};

  ArmorPoseEstimator strict(camera);
  strict.enableBA(false);
  PoseEstimatorOptions strict_opt;
  strict_opt.max_reprojection_error_px = 3.0;
  strict_opt.max_reprojection_error_ratio = 0.0;
  strict.setOptions(strict_opt);
  EXPECT_TRUE(strict.extractArmorPoses({rect_oblique}, R).empty());

  ArmorPoseEstimator adaptive(camera);
  adaptive.enableBA(false);
  PoseEstimatorOptions adaptive_opt;
  adaptive_opt.max_reprojection_error_px = 4.0;
  adaptive_opt.max_reprojection_error_ratio = 0.04;
  adaptive_opt.max_valid_roll_deg = 78.0;
  adaptive_opt.max_valid_pitch_deg = 82.0;
  adaptive.setOptions(adaptive_opt);
  const auto oblique_poses = adaptive.extractArmorPoses({rect_oblique}, R);
  ASSERT_EQ(oblique_poses.size(), 1U);
  EXPECT_NEAR(oblique_poses[0].pose.position.z, 1.0, 0.08);

  // Steep pitch (72 deg) is accepted under max_valid_pitch_deg=82, while 180-deg flip is rejected.
  const auto steep = renderArmor(*camera, R, Eigen::Vector3d(0.0, 0.0, 2.0), 0, 72);
  ASSERT_EQ(adaptive.extractArmorPoses({steep}, R).size(), 1U);
  Armor upside_down = steep;
  for (int i = 0; i < 4; ++i) upside_down.corners[i] = steep.corners[(i + 2) % 4];
  EXPECT_TRUE(adaptive.extractArmorPoses({upside_down}, R).empty());
}

}  // namespace
}  // namespace fyt::auto_aim
