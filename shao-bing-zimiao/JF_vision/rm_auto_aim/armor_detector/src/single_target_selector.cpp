// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include "armor_detector/single_target_selector.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <opencv2/imgproc.hpp>
#include <stdexcept>

namespace fyt::auto_aim
{
namespace
{
bool validMeasurement(const Armor & armor)
{
  if (
    !std::isfinite(armor.center.x) || !std::isfinite(armor.center.y) ||
    !std::isfinite(armor.confidence) || armor.confidence <= 0 || armor.confidence > 1 ||
    armor.number.empty() || armor.type != ArmorType::SMALL || !armor.pose_points_valid)
    return false;
  for (const auto & p : armor.corners)
    if (!std::isfinite(p.x) || !std::isfinite(p.y)) return false;
  const auto points = armor.landmarks();
  // Preserve semantic BL, TL, TR, BR winding; never reorder a measured quad.
  const double area = cv::contourArea(points, true);
  return cv::isContourConvex(points) && std::isfinite(area) && area > 1.0 &&
         cv::pointPolygonTest(points, armor.center, false) >= 0;
}

double diagonal(const Armor & armor)
{
  return std::max(
    cv::norm(armor.corners[0] - armor.corners[2]), cv::norm(armor.corners[1] - armor.corners[3]));
}

double associationCost(
  const Armor & candidate, const Armor & previous, const SingleTargetOptions & options,
  const cv::Point2d & predicted_center, double predicted_sigma, bool use_prediction,
  bool recovering)
{
  const double infinity = std::numeric_limits<double>::infinity();
  if (candidate.number != previous.number || candidate.type != previous.type) return infinity;
  const double ratio =
    std::sqrt(cv::contourArea(candidate.landmarks()) / cv::contourArea(previous.landmarks()));
  if (ratio > options.max_scale_ratio || ratio < 1.0 / options.max_scale_ratio) return infinity;
  const double previous_size = diagonal(previous), candidate_size = diagonal(candidate);
  const double gate =
    options.center_gate_px + options.center_gate_scale * std::max(previous_size, candidate_size);
  const double displacement = cv::norm(candidate.center - previous.center);
  double position_cost;
  if (use_prediction) {
    // Covariance may widen the ordinary gate by at most half. Prediction is
    // separately bounded, so a noisy estimate cannot search the whole image.
    const double predicted_gate = gate + std::min(0.5 * gate, 3 * predicted_sigma);
    const double predicted_error = cv::norm(cv::Point2d(candidate.center) - predicted_center);
    if (displacement > options.max_prediction_scale * previous_size + gate) return infinity;
    if (predicted_error <= predicted_gate) {
      position_cost = predicted_error / predicted_gate;
    } else if (!recovering && displacement <= gate) {
      // An abrupt stop/reversal may invalidate the velocity. Keep the original
      // local gate as a fallback, ranked below every valid predicted match.
      position_cost = 2.0 + std::log(options.max_scale_ratio) + displacement / gate;
    } else {
      return infinity;
    }
  } else {
    if (displacement > gate) return infinity;
    position_cost = displacement / gate;
  }
  double squared_error = 0;
  for (size_t i = 0; i < candidate.corners.size(); ++i) {
    const auto difference = (candidate.corners[i] - candidate.center) / candidate_size -
                            (previous.corners[i] - previous.center) / previous_size;
    squared_error += difference.dot(difference);
  }
  const double corner_error = std::sqrt(squared_error / 4);
  // Semantic-index comparison permits modest rotation/deformation but rejects
  // cyclic corner relabels. Trying all cyclic alignments would hide that error.
  constexpr double max_corner_error = 0.35;
  if (!std::isfinite(corner_error) || corner_error > max_corner_error) return infinity;
  return position_cost + corner_error + std::abs(std::log(ratio));
}

bool preferred(const Armor & candidate, const Armor & incumbent, cv::Size image_size)
{
  if (candidate.confidence != incumbent.confidence)
    return candidate.confidence > incumbent.confidence;
  const cv::Point2f image_center(image_size.width / 2.0f, image_size.height / 2.0f);
  const double candidate_distance = cv::norm(candidate.center - image_center);
  const double incumbent_distance = cv::norm(incumbent.center - image_center);
  if (candidate_distance != incumbent_distance) return candidate_distance < incumbent_distance;
  if (candidate.center.x != incumbent.center.x) return candidate.center.x < incumbent.center.x;
  if (candidate.center.y != incumbent.center.y) return candidate.center.y < incumbent.center.y;
  if (candidate.number != incumbent.number) return candidate.number < incumbent.number;
  for (size_t i = 0; i < candidate.corners.size(); ++i) {
    if (candidate.corners[i].x != incumbent.corners[i].x)
      return candidate.corners[i].x < incumbent.corners[i].x;
    if (candidate.corners[i].y != incumbent.corners[i].y)
      return candidate.corners[i].y < incumbent.corners[i].y;
  }
  return false;
}
}  // namespace

void SingleTargetOptions::validate() const
{
  for (const double value :
       {lost_timeout, center_gate_scale, center_gate_px, max_scale_ratio, ambiguity_margin,
        prediction_horizon, recovery_timeout, max_prediction_scale, measurement_noise_px,
        acceleration_noise})
    if (!std::isfinite(value) || value <= 0)
      throw std::invalid_argument("Single-target thresholds must be finite and positive");
  if (
    !std::isfinite(confirm_time) || confirm_time < 0 || min_observations < 1 ||
    min_observations > 1000 || max_scale_ratio <= 1 || ambiguity_margin >= 1 ||
    confirm_time > lost_timeout || recovery_timeout > lost_timeout ||
    prediction_horizon > recovery_timeout || prediction_horizon > 1 || max_prediction_scale > 10 ||
    measurement_noise_px > 1000 || acceleration_noise > 1e6)
    throw std::invalid_argument("Inconsistent single-target thresholds");
}

SingleTargetSelector::SingleTargetSelector(const SingleTargetOptions & options) : options_(options)
{
  options_.validate();
}

bool SingleTargetSelector::compensatedPrevious(
  const CameraRotationContext & camera_rotation, Armor & prev_measured,
  cv::Vec4d & prev_motion) const
{
  prev_measured = last_measured_;
  prev_motion = motion_state_;
  if (!has_rotation_ || !camera_rotation.valid) return true;
  std::array<cv::Point2f, 4> warped_corners{};
  cv::Point2f warped_center{};
  if (
    !warpCornersByRotation(
      last_measured_.corners, last_r_world_cam_, camera_rotation, warped_corners) ||
    !warpPointByRotation(last_measured_.center, last_r_world_cam_, camera_rotation, warped_center))
    return false;
  const cv::Point2d shift = cv::Point2d(warped_center) - cv::Point2d(last_measured_.center);
  prev_measured.corners = warped_corners;
  prev_measured.center = warped_center;
  prev_motion[0] += shift.x;
  prev_motion[1] += shift.y;
  const cv::Point2d rotated_vel =
    rotateInPlaneVelocity({prev_motion[2], prev_motion[3]}, last_r_world_cam_, camera_rotation);
  prev_motion[2] = rotated_vel.x;
  prev_motion[3] = rotated_vel.y;
  return true;
}

void SingleTargetSelector::predictMotion(
  double dt, const cv::Vec4d & base_state, cv::Vec4d & state, cv::Matx22d & covariance) const
{
  state = base_state;
  state[0] += state[2] * dt;
  state[1] += state[3] * dt;
  const cv::Matx22d transition(1, dt, 0, 1);
  const double dt2 = dt * dt;
  const double variance = options_.acceleration_noise * options_.acceleration_noise;
  const cv::Matx22d process_noise(
    variance * dt2 * dt2 / 4, variance * dt2 * dt / 2, variance * dt2 * dt / 2, variance * dt2);
  // Always predict from the last accepted posterior using the entire elapsed
  // interval. Missing frames neither advance that posterior nor reduce age.
  covariance = transition * motion_covariance_ * transition.t() + process_noise;
}

void SingleTargetSelector::updateMotion(
  const Armor & measured, double stamp_seconds, bool new_target, const Armor & prev_measured,
  const cv::Vec4d & prev_motion, bool rotation_valid)
{
  const double variance = options_.measurement_noise_px * options_.measurement_noise_px;
  const double dt = stamp_seconds - last_seen_;
  if (
    new_target || !rotation_valid || !options_.motion_enabled || dt < 0.001 ||
    dt > options_.prediction_horizon + 1e-9) {
    motion_state_ = {measured.center.x, measured.center.y, 0, 0};
    motion_covariance_ = {variance, 0, 0, variance};
    velocity_initialized_ = false;
    return;
  }
  if (!velocity_initialized_) {
    // Bootstrap from two real observations rather than waiting several frames
    // for a zero-velocity prior to catch up with a moving target.
    motion_state_ = {
      measured.center.x, measured.center.y, (measured.center.x - prev_measured.center.x) / dt,
      (measured.center.y - prev_measured.center.y) / dt};
    const double acceleration = options_.acceleration_noise * dt / 2;
    motion_covariance_ = {
      variance, variance / dt, variance / dt,
      2 * variance / (dt * dt) + acceleration * acceleration};
    velocity_initialized_ = true;
    return;
  }

  cv::Vec4d prior;
  cv::Matx22d covariance;
  predictMotion(dt, prev_motion, prior, covariance);
  const double innovation_variance = covariance(0, 0) + variance;
  const double position_gain = covariance(0, 0) / innovation_variance;
  const double velocity_gain = covariance(1, 0) / innovation_variance;
  const double du = measured.center.x - prior[0], dv = measured.center.y - prior[1];
  motion_state_ = {
    prior[0] + position_gain * du, prior[1] + position_gain * dv, prior[2] + velocity_gain * du,
    prior[3] + velocity_gain * dv};
  // Joseph form keeps the posterior positive despite roundoff.
  const cv::Matx22d correction(1 - position_gain, 0, -velocity_gain, 1);
  const cv::Matx22d measurement_noise(
    variance * position_gain * position_gain, variance * position_gain * velocity_gain,
    variance * velocity_gain * position_gain, variance * velocity_gain * velocity_gain);
  motion_covariance_ = correction * covariance * correction.t() + measurement_noise;
}

SingleTargetSelector::MatchContext SingleTargetSelector::matchContext(
  double stamp_seconds, const Armor & prev_measured, const cv::Vec4d & prev_motion) const
{
  MatchContext context;
  context.center = cv::Point2d(prev_measured.center);
  const double age = stamp_seconds - last_seen_;
  context.recovering = missed_since_last_measurement_ && age > options_.prediction_horizon + 1e-9 &&
                       age <= options_.recovery_timeout + 1e-9;
  context.use_prediction = options_.motion_enabled && locked_ && velocity_initialized_ &&
                           (age <= options_.prediction_horizon + 1e-9 || context.recovering);
  if (context.use_prediction) {
    cv::Vec4d prior;
    cv::Matx22d covariance;
    // Recovery reuses the bounded horizon endpoint; it never extrapolates
    // farther just because several frames were missed.
    predictMotion(std::min(age, options_.prediction_horizon), prev_motion, prior, covariance);
    cv::Point2d displacement = cv::Point2d(prior[0], prior[1]) - context.center;
    const double distance = cv::norm(displacement);
    const double limit = options_.max_prediction_scale * diagonal(prev_measured);
    if (distance > limit) displacement *= limit / distance;
    context.center += displacement;
    context.sigma = std::sqrt(std::max(0.0, covariance(0, 0)));
  }
  return context;
}

SingleTargetSelector::AssociationProbe SingleTargetSelector::probe(
  const std::vector<Armor> & candidates, double stamp_seconds, cv::Size image_size,
  const std::string & frame_id, const CameraRotationContext & camera_rotation) const
{
  AssociationProbe result;
  result.costs.assign(candidates.size(), std::numeric_limits<double>::infinity());
  result.valid.reserve(candidates.size());
  for (const auto & candidate : candidates) result.valid.push_back(validMeasurement(candidate));
  result.retained = has_context_ && has_target_ && std::isfinite(stamp_seconds) &&
                    stamp_seconds > last_stamp_ && image_size == image_size_ &&
                    frame_id == frame_id_ && stamp_seconds - last_seen_ <= options_.lost_timeout;
  if (!result.retained) return result;
  Armor prev_measured;
  cv::Vec4d prev_motion;
  if (!compensatedPrevious(camera_rotation, prev_measured, prev_motion)) {
    // 相机相对上次观测旋转超过安全角或转至背后：旧轨不再保留，避免跨 180° 错配或残留幽灵轨。
    result.retained = false;
    return result;
  }
  result.locked = locked_;
  const auto context = matchContext(stamp_seconds, prev_measured, prev_motion);
  result.recovering = context.recovering && context.use_prediction;
  for (size_t i = 0; i < candidates.size(); ++i) {
    if (!result.valid[i]) continue;
    result.costs[i] = associationCost(
      candidates[i], prev_measured, options_, context.center, context.sigma, context.use_prediction,
      context.recovering);
  }
  return result;
}

std::vector<Armor> SingleTargetSelector::select(
  const std::vector<Armor> & fresh_candidates, double stamp_seconds, cv::Size image_size,
  const std::string & frame_id, const CameraRotationContext & camera_rotation)
{
  diagnostic_ = {};
  if (
    !std::isfinite(stamp_seconds) || stamp_seconds <= 0 ||
    (has_context_ && stamp_seconds <= last_stamp_) || image_size.width <= 0 ||
    image_size.height <= 0) {
    reset();
    diagnostic_.status = SelectionDiagnostic::INVALID_CONTEXT;
    return {};
  }
  const bool context_changed = has_context_ && (image_size != image_size_ || frame_id != frame_id_);
  if (context_changed) reset();
  has_context_ = true;
  last_stamp_ = stamp_seconds;
  image_size_ = image_size;
  frame_id_ = frame_id;
  diagnostic_.age = has_target_ ? stamp_seconds - last_seen_ : 0;
  if (has_target_ && stamp_seconds - last_seen_ > options_.lost_timeout) {
    has_target_ = false;
    locked_ = false;
    observations_ = 0;
    velocity_initialized_ = false;
    missed_since_last_measurement_ = false;
    has_rotation_ = false;
  }

  Armor prev_measured = last_measured_;
  cv::Vec4d prev_motion = motion_state_;
  const bool rotation_valid =
    !has_target_ || compensatedPrevious(camera_rotation, prev_measured, prev_motion);
  const auto context = matchContext(stamp_seconds, prev_measured, prev_motion);
  const bool use_prediction = rotation_valid && context.use_prediction;
  const bool recovering = rotation_valid && context.recovering;
  diagnostic_.prediction_used = use_prediction;
  diagnostic_.lock_retained = locked_;
  const auto costFor = [&](const Armor & candidate) {
    if (!rotation_valid) return std::numeric_limits<double>::infinity();
    return associationCost(
      candidate, prev_measured, options_, context.center, context.sigma, use_prediction,
      recovering);
  };

  const Armor * selected = nullptr;
  bool new_target = !has_target_;
  if (locked_) {
    double best = std::numeric_limits<double>::infinity(), second = best;
    for (const auto & candidate : fresh_candidates) {
      if (!validMeasurement(candidate)) continue;
      ++diagnostic_.valid_candidates;
      const double cost = costFor(candidate);
      if (!std::isfinite(cost)) ++diagnostic_.association_rejections;
      if (cost < best) {
        second = best;
        best = cost;
        selected = &candidate;
      } else {
        second = std::min(second, cost);
      }
    }
    // Neither missing nor ambiguous frames refresh last_seen_. Keep the lock
    // until timeout and publish nothing rather than jumping to another object.
    if (!selected) {
      diagnostic_.status = fresh_candidates.empty() ? SelectionDiagnostic::NO_CANDIDATES
                           : diagnostic_.valid_candidates == 0
                             ? SelectionDiagnostic::INVALID_CANDIDATES
                             : SelectionDiagnostic::ASSOCIATION_REJECTED;
      missed_since_last_measurement_ = true;
      return {};
    }
    if (
      second - best <= options_.ambiguity_margin ||
      (recovering && use_prediction && std::isfinite(second))) {
      diagnostic_.status = SelectionDiagnostic::AMBIGUOUS;
      missed_since_last_measurement_ = true;
      return {};
    }
  } else {
    for (const auto & candidate : fresh_candidates) {
      if (!validMeasurement(candidate)) continue;
      ++diagnostic_.valid_candidates;
      if (!selected || preferred(candidate, *selected, image_size)) selected = &candidate;
    }
    if (!selected) {
      has_target_ = false;
      observations_ = 0;
      missed_since_last_measurement_ = false;
      diagnostic_.status = fresh_candidates.empty() ? SelectionDiagnostic::NO_CANDIDATES
                                                    : SelectionDiagnostic::INVALID_CANDIDATES;
      return {};
    }
    if (has_target_) {
      double best = std::numeric_limits<double>::infinity(), second = best;
      for (const auto & candidate : fresh_candidates) {
        if (!validMeasurement(candidate)) continue;
        const double cost = costFor(candidate);
        if (!std::isfinite(cost)) ++diagnostic_.association_rejections;
        if (cost < best) {
          second = best;
          best = cost;
        } else {
          second = std::min(second, cost);
        }
      }
      if (std::isfinite(best) && second - best <= options_.ambiguity_margin) {
        has_target_ = false;
        observations_ = 0;
        missed_since_last_measurement_ = false;
        diagnostic_.status = SelectionDiagnostic::AMBIGUOUS;
        return {};
      }
    }
    if (!has_target_ || !std::isfinite(costFor(*selected))) {
      first_seen_ = stamp_seconds;
      observations_ = 0;
      new_target = true;
    }
  }
  diagnostic_.resumed = locked_ && missed_since_last_measurement_;
  updateMotion(*selected, stamp_seconds, new_target, prev_measured, prev_motion, rotation_valid);
  missed_since_last_measurement_ = false;
  has_target_ = true;
  last_measured_ = *selected;
  has_rotation_ = camera_rotation.valid;
  last_r_world_cam_ = camera_rotation.r_world_cam;
  last_seen_ = stamp_seconds;
  observations_ = std::min(observations_ + 1, options_.min_observations);
  locked_ = locked_ || (observations_ >= options_.min_observations &&
                        stamp_seconds - first_seen_ >= options_.confirm_time);
  diagnostic_.lock_retained = locked_;
  diagnostic_.status = locked_ ? SelectionDiagnostic::SELECTED : SelectionDiagnostic::CONFIRMING;
  if (context_changed) diagnostic_.status = SelectionDiagnostic::INVALID_CONTEXT;
  return locked_ ? std::vector<Armor>{*selected} : std::vector<Armor>{};
}

void SingleTargetSelector::reset()
{
  has_context_ = false;
  last_stamp_ = 0;
  image_size_ = {};
  frame_id_.clear();
  has_target_ = false;
  locked_ = false;
  last_measured_ = {};
  has_rotation_ = false;
  last_r_world_cam_ = cv::Matx33d::eye();
  first_seen_ = 0;
  last_seen_ = 0;
  observations_ = 0;
  motion_state_ = cv::Vec4d::all(0);
  motion_covariance_ = cv::Matx22d::eye();
  velocity_initialized_ = false;
  missed_since_last_measurement_ = false;
  diagnostic_ = {};
}
}  // namespace fyt::auto_aim
