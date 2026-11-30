// Copyright (C) FYT Vision Group. All rights reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "armor_detector/armor_pose_estimator.hpp"

#include <Eigen/Eigenvalues>
#include <Eigen/Geometry>
#include <algorithm>
#include <cmath>
#include <limits>
#include <opencv2/calib3d.hpp>
#include <stdexcept>

namespace fyt::auto_aim
{
namespace
{
constexpr double RAD_TO_DEG = 180.0 / CV_PI;
double wrap(double angle) { return std::atan2(std::sin(angle), std::cos(angle)); }
double heading(const Eigen::Vector3d & v) { return std::atan2(v.y(), v.x()); }
Eigen::Matrix3d eigenRotation(const cv::Mat & rvec)
{
  cv::Mat matrix;
  cv::Rodrigues(rvec, matrix);
  Eigen::Matrix3d result;
  for (int row = 0; row < 3; ++row)
    for (int col = 0; col < 3; ++col) result(row, col) = matrix.at<double>(row, col);
  return result;
}
Eigen::Vector3d eigenTranslation(const cv::Mat & tvec)
{
  return {tvec.at<double>(0), tvec.at<double>(1), tvec.at<double>(2)};
}
}  // namespace

const char * armorDirectionName(ArmorDirection direction)
{
  switch (direction) {
    case ArmorDirection::FRONT:
      return "FRONT";
    case ArmorDirection::LEFT:
      return "LEFT";
    case ArmorDirection::RIGHT:
      return "RIGHT";
    default:
      return "UNKNOWN";
  }
}

ArmorPoseEstimator::ArmorPoseEstimator(
  sensor_msgs::msg::CameraInfo::SharedPtr info, const TargetGeometry & geometry)
: geometry_(geometry)
{
  geometry_.validate();
  if (
    !info || info->width == 0 || info->height == 0 ||
    !std::all_of(info->k.begin(), info->k.end(), [](double x) { return std::isfinite(x); }) ||
    info->k[0] <= 0 || info->k[4] <= 0)
    throw std::invalid_argument("Invalid camera intrinsics for armor pose estimation");
  const auto size = info->d.size();
  if (
    (size != 0 && size != 4 && size != 5 && size != 8 && size != 12 && size != 14) ||
    !std::all_of(info->d.begin(), info->d.end(), [](double x) { return std::isfinite(x); }) ||
    (!info->distortion_model.empty() && info->distortion_model != "plumb_bob" &&
     info->distortion_model != "rational_polynomial"))
    throw std::invalid_argument("Unsupported or invalid camera distortion model");
  camera_matrix_ = cv::Mat(3, 3, CV_64F, info->k.data()).clone();
  distortion_ = cv::Mat(info->d).clone();
  fx_ = info->k[0];
  fy_ = info->k[4];
  cx_ = info->k[2];
  cy_ = info->k[5];
  dist_.fill(0.0);
  if (size <= dist_.size() && std::abs(info->k[1]) < 1e-9 && std::abs(info->k[3]) < 1e-9) {
    for (size_t i = 0; i < size; ++i) dist_[i] = info->d[i];
    use_fast_projection_ = true;
  }
  pnp_solver_ = std::make_unique<PnPSolver>(info->k, info->d);
  pnp_solver_->setObjectPoints("small", geometry_.objectPoints<cv::Point3f>());
  ba_solver_ = std::make_unique<BaSolver>(info->k, info->d);
  setOptions(options_);
}

void ArmorPoseEstimator::setOptions(const PoseEstimatorOptions & options)
{
  const double positive[] = {options.max_roll_deg,         options.max_valid_roll_deg,
                             options.max_valid_pitch_deg,  options.max_reprojection_error_px,
                             options.pixel_noise_std,      options.max_yaw_std_deg,
                             options.min_error_gap_px,     options.front_threshold_deg,
                             options.min_edge_length_px,   options.history_timeout,
                             options.association_distance, options.history_max_yaw_delta_deg};
  for (double value : positive)
    if (!std::isfinite(value) || value <= 0)
      throw std::invalid_argument("Pose thresholds must be positive");
  if (
    options.max_valid_roll_deg > 180.0 || options.max_valid_pitch_deg >= 89.0 ||
    !std::isfinite(options.max_reprojection_error_ratio) ||
    options.max_reprojection_error_ratio < 0.0 || options.max_reprojection_error_ratio > 0.25 ||
    !std::isfinite(options.min_distance_m) || options.min_distance_m < 0.0 ||
    !std::isfinite(options.max_distance_m) || options.max_distance_m < 0.0 ||
    (options.min_distance_m > 0.0 && options.max_distance_m > 0.0 &&
     options.min_distance_m >= options.max_distance_m) ||
    !std::isfinite(options.armor_pitch_deg) || !std::isfinite(options.outpost_pitch_deg) ||
    std::abs(options.armor_pitch_deg) >= 80 || std::abs(options.outpost_pitch_deg) >= 80 ||
    !std::isfinite(options.min_relative_error_gap) || options.min_relative_error_gap < 0 ||
    !std::isfinite(options.history_max_error_increase_px) ||
    options.history_max_error_increase_px < 0 || std::abs(options.yaw_display_sign) != 1.0 ||
    options.refinement_iterations < 1 || options.refinement_iterations > 100)
    throw std::invalid_argument("Invalid armor pose options");
  for (const auto & [number, geometry] : options.number_geometries) {
    if (number.empty()) throw std::invalid_argument("A geometry override needs a number ID");
    geometry.validate();
  }
  for (const auto & [number, geometry] : options.number_geometries)
    pnp_solver_->setObjectPoints("digit/" + number, geometry.objectPoints<cv::Point3f>());
  options_ = options;
  history_.clear();
  last_stamp_ = 0;
}

cv::Point2d ArmorPoseEstimator::projectCameraPoint(
  const Eigen::Vector3d & point_camera) const noexcept
{
  const double inv_z = 1.0 / point_camera.z();
  const double x = point_camera.x() * inv_z;
  const double y = point_camera.y() * inv_z;
  const double r2 = x * x + y * y;
  const double r4 = r2 * r2;
  const double r6 = r4 * r2;
  const double k_num = 1.0 + dist_[0] * r2 + dist_[1] * r4 + dist_[4] * r6;
  const double k_den = 1.0 + dist_[5] * r2 + dist_[6] * r4 + dist_[7] * r6;
  const double radial = k_num / k_den;
  const double two_xy = 2.0 * x * y;
  const double xd = x * radial + dist_[2] * two_xy + dist_[3] * (r2 + 2.0 * x * x);
  const double yd = y * radial + dist_[2] * (r2 + 2.0 * y * y) + dist_[3] * two_xy;
  return {fx_ * xd + cx_, fy_ * yd + cy_};
}

std::vector<cv::Point2d> ArmorPoseEstimator::project(
  const Eigen::Matrix3d & rotation, const Eigen::Vector3d & translation,
  const TargetGeometry & geometry) const
{
  if (use_fast_projection_) {
    const auto points = geometry.objectPoints<Eigen::Vector3d>();
    std::vector<cv::Point2d> projected;
    projected.reserve(points.size());
    for (const auto & point : points) {
      projected.push_back(projectCameraPoint(rotation * point + translation));
    }
    return projected;
  }
  const auto points = geometry.objectPoints<cv::Point3d>();
  cv::Mat R(3, 3, CV_64F), rvec;
  for (int row = 0; row < 3; ++row)
    for (int col = 0; col < 3; ++col) R.at<double>(row, col) = rotation(row, col);
  cv::Rodrigues(R, rvec);
  std::vector<cv::Point2d> projected;
  cv::projectPoints(
    points, rvec, cv::Vec3d(translation.x(), translation.y(), translation.z()), camera_matrix_,
    distortion_, projected);
  return projected;
}

bool ArmorPoseEstimator::validCandidate(
  const Candidate & candidate, const Eigen::Matrix3d & R_world_camera,
  const TargetGeometry & geometry) const
{
  if (
    !candidate.rotation.allFinite() || !candidate.translation.allFinite() ||
    candidate.translation.z() <= 1e-4 || candidate.rotation.col(0).dot(candidate.translation) <= 0)
    return false;
  const double distance = candidate.translation.norm();
  if (!std::isfinite(distance)) return false;
  if (options_.min_distance_m > 0.0 && distance < options_.min_distance_m) return false;
  if (options_.max_distance_m > 0.0 && distance > options_.max_distance_m) return false;
  const Eigen::Matrix3d world_rotation = R_world_camera * candidate.rotation;
  const double world_roll_deg =
    std::abs(std::atan2(world_rotation(2, 1), world_rotation(2, 2))) * RAD_TO_DEG;
  const double world_pitch_deg =
    std::abs(std::asin(std::clamp(-world_rotation(2, 0), -1.0, 1.0))) * RAD_TO_DEG;
  if (
    !std::isfinite(world_roll_deg) || !std::isfinite(world_pitch_deg) ||
    world_roll_deg > options_.max_valid_roll_deg || world_pitch_deg > options_.max_valid_pitch_deg)
    return false;
  for (const auto & point : geometry.objectPoints<Eigen::Vector3d>())
    if ((candidate.rotation * point + candidate.translation).z() <= 1e-4) return false;
  return true;
}

double ArmorPoseEstimator::reprojectionRms(
  const Armor & armor, const Candidate & candidate, const TargetGeometry & geometry) const
{
  const auto projected = project(candidate.rotation, candidate.translation, geometry);
  const auto measured = armor.landmarks();
  double error = 0, total_weight = 0;
  for (size_t i = 0; i < measured.size(); ++i) {
    const double weight = 1.0;
    const double dx = measured[i].x - projected[i].x;
    const double dy = measured[i].y - projected[i].y;
    error += weight * (dx * dx + dy * dy);
    total_weight += weight;
  }
  return std::sqrt(error / total_weight);
}

double ArmorPoseEstimator::yawUncertainty(
  const Armor & armor, const Candidate & candidate, const Eigen::Matrix3d & R_world_camera,
  const TargetGeometry & geometry) const
{
  // Marginalize translation, rather than treating it as known. Only the four
  // corners enter this information estimate.
  Eigen::Matrix<double, 8, 4> jacobian;
  const double pitch =
    (armor.number == "outpost" ? options_.outpost_pitch_deg : options_.armor_pitch_deg) /
    RAD_TO_DEG;
  const Eigen::Matrix3d world_candidate = R_world_camera * candidate.rotation;
  const Eigen::Matrix3d base_rotation =
    use_ba_ ? (R_world_camera.transpose() *
               Eigen::AngleAxisd(candidate.world_yaw, Eigen::Vector3d::UnitZ()).toRotationMatrix() *
               Eigen::AngleAxisd(pitch, Eigen::Vector3d::UnitY()).toRotationMatrix())
            : candidate.rotation;
  for (int col = 0; col < 4; ++col) {
    const double step = 1e-4;
    std::vector<cv::Point2d> samples[2];
    for (int side = 0; side < 2; ++side) {
      const double delta = side == 0 ? -step : step;
      Eigen::Vector3d t = candidate.translation;
      Eigen::Matrix3d R = base_rotation;
      if (col == 0) {
        if (use_ba_) {
          R = R_world_camera.transpose() *
              Eigen::AngleAxisd(candidate.world_yaw + delta, Eigen::Vector3d::UnitZ())
                .toRotationMatrix() *
              Eigen::AngleAxisd(pitch, Eigen::Vector3d::UnitY()).toRotationMatrix();
        } else {
          R = R_world_camera.transpose() *
              Eigen::AngleAxisd(delta, Eigen::Vector3d::UnitZ()).toRotationMatrix() *
              world_candidate;
        }
      } else {
        t(col - 1) += delta;
      }
      samples[side] = project(R, t, geometry);
    }
    const int indices[4] = {0, 1, 2, 3};
    for (int point = 0; point < 4; ++point) {
      const auto diff = samples[1][indices[point]] - samples[0][indices[point]];
      jacobian(2 * point, col) = diff.x / (2 * step);
      jacobian(2 * point + 1, col) = diff.y / (2 * step);
    }
  }
  const Eigen::Matrix4d information = jacobian.transpose() * jacobian;
  if (!information.allFinite()) return 180.0;
  Eigen::SelfAdjointEigenSolver<Eigen::Matrix4d> eigen(information);
  if (
    eigen.info() != Eigen::Success || !information.allFinite() ||
    eigen.eigenvalues().minCoeff() < 1e-10)
    return 180.0;
  const Eigen::Matrix4d covariance = eigen.eigenvectors() *
                                     eigen.eigenvalues().cwiseInverse().asDiagonal() *
                                     eigen.eigenvectors().transpose();
  return std::min(
    180.0, std::sqrt(std::max(0.0, covariance(0, 0))) * options_.pixel_noise_std * RAD_TO_DEG);
}

std::vector<rm_interfaces::msg::Armor> ArmorPoseEstimator::extractArmorPoses(
  const std::vector<Armor> & armors, const Eigen::Matrix3d & R_world_camera,
  const Eigen::Vector3d & t_world_camera, double stamp_seconds)
{
  orientations_.clear();
  std::vector<rm_interfaces::msg::Armor> output;
  if (
    !R_world_camera.allFinite() || !t_world_camera.allFinite() ||
    (R_world_camera.transpose() * R_world_camera - Eigen::Matrix3d::Identity()).norm() > 1e-3 ||
    R_world_camera.determinant() < 0.99)
    return output;
  const bool timed = std::isfinite(stamp_seconds) && stamp_seconds > 0;
  if (!timed || stamp_seconds <= last_stamp_) history_.clear();
  history_.erase(
    std::remove_if(
      history_.begin(), history_.end(),
      [&](const History & h) { return stamp_seconds - h.stamp > options_.history_timeout; }),
    history_.end());
  last_stamp_ = timed ? stamp_seconds : 0;

  struct Detection
  {
    size_t source;
    std::vector<Candidate> candidates;
    double max_rms = 0.0;
    bool fully_compared = true;
  };
  std::vector<Detection> detections;
  for (size_t index = 0; index < armors.size(); ++index) {
    const auto & armor = armors[index];
    if (
      !armor.pose_points_valid || armor.type != ArmorType::SMALL ||
      std::find(options_.model_number_ids.begin(), options_.model_number_ids.end(), armor.number) ==
        options_.model_number_ids.end())
      continue;
    const auto model = options_.number_geometries.find(armor.number);
    const auto & geometry = model == options_.number_geometries.end() ? geometry_ : model->second;
    const auto model_key =
      model == options_.number_geometries.end() ? "small" : "digit/" + armor.number;
    const auto landmarks = armor.landmarks();
    if (
      !std::all_of(
        landmarks.begin(), landmarks.end(),
        [](const cv::Point2f & p) { return std::isfinite(p.x) && std::isfinite(p.y); }) ||
      !std::isfinite(armor.center.x) || !std::isfinite(armor.center.y) ||
      cv::norm(armor.corners[0] - armor.corners[1]) < 0.5 ||
      cv::norm(armor.corners[2] - armor.corners[3]) < 0.5 ||
      cv::norm(armor.corners[1] - armor.corners[2]) < 0.5 || !cv::isContourConvex(landmarks) ||
      std::abs(cv::contourArea(landmarks)) < 1.0)
      continue;
    try {
      std::vector<cv::Mat> rvecs, tvecs;
      if (!pnp_solver_->solvePnPGeneric(landmarks, rvecs, tvecs, model_key)) continue;
      const double box_diagonal = std::max(
        cv::norm(armor.corners[0] - armor.corners[2]),
        cv::norm(armor.corners[1] - armor.corners[3]));
      const double effective_max_rms = std::max(
        options_.max_reprojection_error_px, options_.max_reprojection_error_ratio * box_diagonal);
      Detection detection{index, {}, effective_max_rms};
      for (size_t i = 0; i < std::min(rvecs.size(), tvecs.size()); ++i) {
        Candidate candidate;
        candidate.rotation = eigenRotation(rvecs[i]);
        candidate.translation = eigenTranslation(tvecs[i]);
        if (!validCandidate(candidate, R_world_camera, geometry)) continue;
        const Eigen::Matrix3d world_rotation = R_world_camera * candidate.rotation;
        const double roll = std::atan2(world_rotation(2, 1), world_rotation(2, 2));
        candidate.world_roll_deg = std::abs(roll) * RAD_TO_DEG;
        if (use_ba_ && std::abs(roll) <= options_.max_roll_deg / RAD_TO_DEG) {
          const auto refined = ba_solver_->solveBa(
            armor, candidate.translation, candidate.rotation, R_world_camera,
            armor.number == "outpost" ? options_.outpost_pitch_deg : options_.armor_pitch_deg,
            options_.refinement_iterations, geometry);
          if (refined.valid) {
            candidate.rotation = refined.rotation;
            candidate.translation = refined.translation;
            const Eigen::Matrix3d refined_world = R_world_camera * candidate.rotation;
            candidate.world_roll_deg =
              std::abs(std::atan2(refined_world(2, 1), refined_world(2, 2))) * RAD_TO_DEG;
            candidate.refined = true;
          }
        }
        if (use_ba_ && !candidate.refined) detection.fully_compared = false;
        if (!validCandidate(candidate, R_world_camera, geometry)) {
          detection.fully_compared = false;
          continue;
        }
        candidate.rms = reprojectionRms(armor, candidate, geometry);
        candidate.world_yaw = heading(R_world_camera * candidate.rotation.col(0));
        candidate.relative_yaw =
          wrap(candidate.world_yaw - heading(R_world_camera * candidate.translation));
        candidate.yaw_std_deg = yawUncertainty(armor, candidate, R_world_camera, geometry);
        if (!std::isfinite(candidate.rms) || candidate.rms > effective_max_rms) continue;
        detection.candidates.push_back(candidate);
      }
      // When applicable, compare constrained hypotheses to each other, not to a
      // raw six-DOF pose with a different model and freedom.
      const bool has_refined = std::any_of(
        detection.candidates.begin(), detection.candidates.end(),
        [](const Candidate & c) { return c.refined; });
      if (has_refined)
        detection.candidates.erase(
          std::remove_if(
            detection.candidates.begin(), detection.candidates.end(),
            [](const Candidate & c) { return !c.refined; }),
          detection.candidates.end());
      std::sort(
        detection.candidates.begin(), detection.candidates.end(),
        [](const Candidate & a, const Candidate & b) { return a.rms < b.rms; });
      // Both seeds may converge to the same minimum: this is not a left/right tie.
      std::vector<Candidate> distinct;
      for (const auto & c : detection.candidates) {
        const bool duplicate =
          std::any_of(distinct.begin(), distinct.end(), [&](const Candidate & d) {
            return std::abs(wrap(c.world_yaw - d.world_yaw)) < 2.0 / RAD_TO_DEG &&
                   (c.translation - d.translation).norm() < 0.02;
          });
        if (!duplicate) distinct.push_back(c);
      }
      detection.candidates = std::move(distinct);
      if (!detection.candidates.empty()) detections.push_back(std::move(detection));
    } catch (const cv::Exception &) {
      // A degenerate contour should not terminate the image callback.
      continue;
    }
  }

  std::vector<int> matches(detections.size(), -1);
  std::vector<Eigen::Vector3d> positions;
  for (const auto & d : detections)
    positions.push_back(R_world_camera * d.candidates.front().translation + t_world_camera);
  if (timed) {
    for (size_t i = 0; i < detections.size(); ++i) {
      const auto & armor = armors[detections[i].source];
      double nearest = std::numeric_limits<double>::infinity(),
             second = std::numeric_limits<double>::infinity();
      int match = -1;
      for (size_t h = 0; h < history_.size(); ++h) {
        if (history_[h].number != armor.number || history_[h].type != armor.type) continue;
        const double distance = (history_[h].position - positions[i]).norm();
        if (distance < nearest) {
          second = nearest;
          nearest = distance;
          match = static_cast<int>(h);
        } else
          second = std::min(second, distance);
      }
      if (match < 0 || nearest >= options_.association_distance || second - nearest < 0.05)
        continue;
      bool unique = true;
      for (size_t j = 0; j < detections.size(); ++j) {
        if (i == j) continue;
        const auto & other = armors[detections[j].source];
        if (
          other.number == armor.number && other.type == armor.type &&
          (history_[match].position - positions[j]).norm() <= nearest + 0.05)
          unique = false;
      }
      if (unique) matches[i] = match;
    }
  }

  std::vector<History> updated;
  for (size_t i = 0; i < detections.size(); ++i) {
    const auto & detection = detections[i];
    const auto & armor = armors[detection.source];
    const auto & candidates = detection.candidates;
    const double required_gap = std::max(
      options_.min_error_gap_px,
      options_.min_relative_error_gap * std::max(candidates.front().rms, options_.pixel_noise_std));
    const double gap = candidates.size() > 1 ? candidates[1].rms - candidates[0].rms
                                             : std::numeric_limits<double>::infinity();
    const bool separated = gap >= required_gap;
    size_t chosen = 0;
    bool used_history = false;
    History previous;
    const bool has_history = matches[i] >= 0;
    if (has_history) previous = history_[matches[i]];
    if (
      !separated && has_history && previous.reliable &&
      stamp_seconds - previous.reliable_stamp <= options_.history_timeout) {
      double nearest = CV_PI, second = CV_PI;
      for (size_t c = 0; c < candidates.size(); ++c) {
        if (candidates[c].rms > candidates[0].rms + options_.history_max_error_increase_px)
          continue;
        const double distance = std::abs(wrap(candidates[c].world_yaw - previous.world_yaw));
        if (distance < nearest) {
          second = nearest;
          nearest = distance;
          chosen = c;
        } else
          second = std::min(second, distance);
      }
      used_history = nearest < options_.history_max_yaw_delta_deg / RAD_TO_DEG &&
                     second - nearest > 10.0 / RAD_TO_DEG;
      if (!used_history) chosen = 0;
    }
    bool roll_separated = false;
    if (!use_ba_ && !separated && !used_history && candidates.size() > 1) {
      // 软判据：两解 RMS 未拉开且无可靠历史时，优先选择世界系 roll 正常的解。
      if (candidates[0].world_roll_deg > options_.max_roll_deg) {
        for (size_t c = 1; c < candidates.size(); ++c) {
          if (
            candidates[c].rms <= candidates[0].rms + options_.history_max_error_increase_px &&
            candidates[c].world_roll_deg <= options_.max_roll_deg) {
            chosen = c;
            break;
          }
        }
      }
      if (candidates[chosen].world_roll_deg <= options_.max_roll_deg) {
        bool other_valid_roll = false;
        for (size_t c = 0; c < candidates.size(); ++c) {
          if (c == chosen) continue;
          if (
            candidates[c].rms <= candidates[0].rms + options_.history_max_error_increase_px &&
            candidates[c].world_roll_deg <= options_.max_roll_deg) {
            other_valid_roll = true;
            break;
          }
        }
        roll_separated = !other_valid_roll;
      }
    }
    if (
      !use_ba_ && !separated && !used_history && !roll_separated && has_history &&
      previous.has_pose && candidates.size() > 1) {
      // 两解 RMS 几乎持平且单帧几何尚未分开：发布位姿保持上一帧同侧分支，防止 IPPE 镜像逐帧横跳
      // 打爆下游 EKF 转速；不伪造方向确定性，ArmorOrientation 仍如实报告 UNKNOWN。
      double nearest = CV_PI;
      size_t best_branch = chosen;
      for (size_t c = 0; c < candidates.size(); ++c) {
        if (candidates[c].rms > candidates[0].rms + options_.history_max_error_increase_px)
          continue;
        if (
          candidates[chosen].world_roll_deg <= options_.max_roll_deg &&
          candidates[c].world_roll_deg > options_.max_roll_deg)
          continue;
        const double distance = std::abs(wrap(candidates[c].world_yaw - previous.last_world_yaw));
        if (distance < nearest) {
          nearest = distance;
          best_branch = c;
        }
      }
      if (nearest < options_.history_max_yaw_delta_deg / RAD_TO_DEG) chosen = best_branch;
    }
    const auto & candidate = candidates[chosen];
    ArmorOrientation orientation;
    orientation.source_index = detection.source;
    orientation.relative_yaw_deg = options_.yaw_display_sign * candidate.relative_yaw * RAD_TO_DEG;
    orientation.reprojection_error_px = candidate.rms;
    orientation.yaw_std_deg = candidate.yaw_std_deg;
    orientation.refined = candidate.refined;
    double edge_length = std::numeric_limits<double>::infinity();
    for (int edge = 0; edge < 4; ++edge)
      edge_length =
        std::min(edge_length, cv::norm(armor.corners[edge] - armor.corners[(edge + 1) % 4]));
    const bool observable =
      detection.fully_compared && (!use_ba_ || candidate.refined) &&
      candidate.rms <= detection.max_rms && candidate.yaw_std_deg <= options_.max_yaw_std_deg &&
      edge_length >= options_.min_edge_length_px && std::abs(orientation.relative_yaw_deg) <= 85.0;
    const bool reliable = observable && (separated || roll_separated || used_history);
    if (reliable) {
      const double angle = orientation.relative_yaw_deg;
      orientation.direction = std::abs(angle) <= options_.front_threshold_deg
                                ? ArmorDirection::FRONT
                                : (std::abs(angle) < 2 * candidate.yaw_std_deg
                                     ? ArmorDirection::UNKNOWN
                                     : (angle > 0 ? ArmorDirection::LEFT : ArmorDirection::RIGHT));
      orientation.confidence = std::clamp(
        std::min(
          1 - candidate.rms / detection.max_rms,
          1 - candidate.yaw_std_deg / (2 * options_.max_yaw_std_deg)),
        0.0, 1.0);
      if (used_history) orientation.confidence = std::min(0.6, orientation.confidence);
    }
    orientation.used_history = used_history && orientation.direction != ArmorDirection::UNKNOWN;
    orientations_.push_back(orientation);

    rm_interfaces::msg::Armor message;
    message.type = armorTypeToString(armor.type);
    message.number = armor.number;
    message.pose.position.x = candidate.translation.x();
    message.pose.position.y = candidate.translation.y();
    message.pose.position.z = candidate.translation.z();
    const Eigen::Quaterniond q(candidate.rotation);
    message.pose.orientation.x = q.x();
    message.pose.orientation.y = q.y();
    message.pose.orientation.z = q.z();
    message.pose.orientation.w = q.w();
    cv::Point2d board_center_px;
    if (use_fast_projection_) {
      board_center_px = projectCameraPoint(candidate.translation);
    } else {
      std::vector<cv::Point2d> board_center;
      cv::projectPoints(
        std::vector<cv::Point3d>{{0, 0, 0}}, cv::Vec3d(0, 0, 0),
        cv::Vec3d(candidate.translation.x(), candidate.translation.y(), candidate.translation.z()),
        camera_matrix_, distortion_, board_center);
      board_center_px = board_center.front();
    }
    message.distance_to_image_center = pnp_solver_->calculateDistanceToCenter(board_center_px);
    output.push_back(message);

    if (timed) {
      History next = has_history ? previous : History{};
      next.number = armor.number;
      next.type = armor.type;
      next.position = R_world_camera * candidate.translation + t_world_camera;
      next.last_world_yaw = candidate.world_yaw;
      next.has_pose = true;
      next.stamp = stamp_seconds;
      // Do not renew an ambiguous lock solely using its own previous conclusion.
      if (orientation.direction != ArmorDirection::UNKNOWN && !used_history) {
        next.reliable = true;
        next.reliable_stamp = stamp_seconds;
        next.world_yaw = candidate.world_yaw;
      }
      updated.push_back(next);
    }
  }
  if (timed) history_ = std::move(updated);
  return output;
}
}  // namespace fyt::auto_aim
