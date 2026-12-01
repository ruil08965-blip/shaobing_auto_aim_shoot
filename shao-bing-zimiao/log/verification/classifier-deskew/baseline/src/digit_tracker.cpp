// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include "armor_detector/digit_tracker.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <opencv2/imgproc.hpp>
#include <stdexcept>

namespace fyt::auto_aim
{
namespace
{
bool validQuad(const Armor & armor)
{
  if (
    !std::isfinite(armor.center.x) || !std::isfinite(armor.center.y) ||
    !std::isfinite(armor.confidence) || armor.number.empty() || armor.type != ArmorType::SMALL)
    return false;
  for (const auto & point : armor.corners)
    if (!std::isfinite(point.x) || !std::isfinite(point.y)) return false;
  const auto points = armor.landmarks();
  // BL -> TL -> TR -> BR has positive signed area in image coordinates.
  return cv::isContourConvex(points) && cv::contourArea(points, true) > 1.0;
}

double diagonal(const Armor & armor)
{
  return std::max(
    cv::norm(armor.corners[0] - armor.corners[2]), cv::norm(armor.corners[1] - armor.corners[3]));
}

double shapeResidual(const Armor & measured, const Armor & predicted)
{
  double square_error = 0;
  for (size_t i = 0; i < 4; ++i) {
    const auto difference =
      (measured.corners[i] - measured.center) - (predicted.corners[i] - predicted.center);
    square_error += difference.dot(difference);
  }
  return std::sqrt(square_error / 4) / diagonal(predicted);
}

cv::Point2f boundedStep(const cv::Point2f & velocity, double dt, double maximum)
{
  if (!std::isfinite(velocity.x) || !std::isfinite(velocity.y)) return {};
  const double x = velocity.x * dt, y = velocity.y * dt;
  const double distance = std::hypot(x, y);
  const double factor = distance > maximum ? maximum / distance : 1.0;
  return {static_cast<float>(x * factor), static_cast<float>(y * factor)};
}
}  // namespace

void DigitTrackOptions::validate() const
{
  for (const double value :
       {confirm_time, loss_timeout, reset_gap, center_gate_px, center_gate_scale, max_scale_ratio,
        corner_gate_scale, ambiguity_margin, prediction_horizon})
    if (!std::isfinite(value) || value <= 0)
      throw std::invalid_argument("Digit tracking thresholds must be finite and positive");
  if (
    min_observations < 2 || min_observations > 1000 || max_scale_ratio <= 1 ||
    corner_gate_scale >= 0.5 || ambiguity_margin >= 1 || reset_gap < loss_timeout ||
    prediction_horizon > loss_timeout)
    throw std::invalid_argument("Inconsistent digit tracking thresholds");
}

DigitTracker::DigitTracker(const DigitTrackOptions & options) : options_(options)
{
  options_.validate();
}

Armor DigitTracker::predict(const Track & track, double stamp_seconds) const
{
  const double dt = std::clamp(stamp_seconds - track.last_seen, 0.0, options_.prediction_horizon);
  Armor predicted = track.observation;
  predicted.pose_points_valid = false;
  const double size = diagonal(track.observation);
  const auto center_step = boundedStep(
    track.center_velocity, dt, options_.center_gate_px + options_.center_gate_scale * size);
  predicted.center += center_step;
  for (size_t i = 0; i < 4; ++i) {
    const auto shape_step = boundedStep(
      track.corner_velocity[i] - track.center_velocity, dt, options_.corner_gate_scale * size);
    predicted.corners[i] += center_step + shape_step;
  }
  // Linear corner extrapolation can eventually invert a strongly deforming quad.
  // Fall back to translation of the measured quad; never reorder its vertices.
  if (!validQuad(predicted)) {
    for (size_t i = 0; i < 4; ++i)
      predicted.corners[i] = track.observation.corners[i] + center_step;
  }
  return predicted;
}

std::vector<TrackedDigit> DigitTracker::update(
  const std::vector<Armor> & current_measurements, double stamp_seconds, cv::Size image_size,
  const std::string & frame_id)
{
  if (
    !std::isfinite(stamp_seconds) || stamp_seconds <= 0 ||
    (last_stamp_ > 0 && stamp_seconds <= last_stamp_) || image_size.width <= 0 ||
    image_size.height <= 0) {
    reset();
    return {};
  }
  if (
    last_stamp_ > 0 && (stamp_seconds - last_stamp_ > options_.reset_gap ||
                        image_size != image_size_ || frame_id != frame_id_))
    reset();
  last_stamp_ = stamp_seconds;
  image_size_ = image_size;
  frame_id_ = frame_id;
  tracks_.erase(
    std::remove_if(
      tracks_.begin(), tracks_.end(),
      [&](const Track & track) { return stamp_seconds - track.last_seen > options_.loss_timeout; }),
    tracks_.end());

  std::vector<Armor> predicted;
  for (const auto & track : tracks_) predicted.push_back(predict(track, stamp_seconds));
  const double infinity = std::numeric_limits<double>::infinity();
  std::vector<std::vector<double>> costs(
    tracks_.size(), std::vector<double>(current_measurements.size(), infinity));
  std::vector<std::vector<bool>> nearby(
    tracks_.size(), std::vector<bool>(current_measurements.size()));
  std::vector<bool> valid(current_measurements.size());
  for (size_t m = 0; m < current_measurements.size(); ++m) {
    const auto & measured = current_measurements[m];
    valid[m] = validQuad(measured);
    if (!valid[m]) continue;
    for (size_t t = 0; t < tracks_.size(); ++t) {
      const auto & estimate = predicted[t];
      if (measured.number != estimate.number || measured.type != estimate.type) continue;
      const double scale_ratio =
        std::sqrt(cv::contourArea(measured.landmarks()) / cv::contourArea(estimate.landmarks()));
      const double center_gate =
        options_.center_gate_px +
        options_.center_gate_scale * std::max(diagonal(estimate), diagonal(measured));
      const double center_error = cv::norm(measured.center - estimate.center);
      if (
        center_error > center_gate || scale_ratio > options_.max_scale_ratio ||
        scale_ratio < 1.0 / options_.max_scale_ratio)
        continue;
      nearby[t][m] = true;
      const double corner_error = shapeResidual(measured, estimate);
      if (corner_error > options_.corner_gate_scale) continue;
      costs[t][m] = center_error / center_gate + corner_error + std::abs(std::log(scale_ratio));
    }
  }

  // Accept only an unambiguous mutual best match. This conservative one-to-one
  // assignment deliberately leaves indistinguishable crossings unobserved.
  std::vector<int> best_measurement(tracks_.size(), -1);
  std::vector<bool> ambiguous(tracks_.size());
  for (size_t t = 0; t < tracks_.size(); ++t) {
    double best = infinity, second = infinity;
    for (size_t m = 0; m < current_measurements.size(); ++m) {
      if (costs[t][m] < best) {
        second = best;
        best = costs[t][m];
        best_measurement[t] = static_cast<int>(m);
      } else {
        second = std::min(second, costs[t][m]);
      }
    }
    ambiguous[t] = std::isfinite(best) && second - best < options_.ambiguity_margin;
    if (!std::isfinite(best) || ambiguous[t]) best_measurement[t] = -1;
  }

  std::vector<int> assigned_track(current_measurements.size(), -1);
  for (size_t m = 0; m < current_measurements.size(); ++m) {
    double best = infinity, second = infinity;
    int best_track = -1;
    for (size_t t = 0; t < tracks_.size(); ++t) {
      if (costs[t][m] < best) {
        second = best;
        best = costs[t][m];
        best_track = static_cast<int>(t);
      } else {
        second = std::min(second, costs[t][m]);
      }
    }
    if (std::isfinite(best) && second - best < options_.ambiguity_margin)
      for (size_t t = 0; t < tracks_.size(); ++t)
        if (costs[t][m] - best < options_.ambiguity_margin) ambiguous[t] = true;
    if (
      best_track >= 0 && second - best >= options_.ambiguity_margin &&
      best_measurement[best_track] == static_cast<int>(m))
      assigned_track[m] = best_track;
  }
  for (auto & assigned : assigned_track)
    if (assigned >= 0 && ambiguous[assigned]) assigned = -1;

  std::vector<int> assigned_measurement(tracks_.size(), -1);
  for (size_t m = 0; m < assigned_track.size(); ++m)
    if (assigned_track[m] >= 0) assigned_measurement[assigned_track[m]] = static_cast<int>(m);
  for (size_t t = 0; t < tracks_.size(); ++t)
    if (assigned_measurement[t] < 0 && !tracks_[t].confirmed) tracks_[t].observations = 0;

  std::vector<TrackedDigit> output;
  for (size_t m = 0; m < current_measurements.size(); ++m) {
    const auto & measured = current_measurements[m];
    if (assigned_track[m] >= 0) {
      auto & track = tracks_[assigned_track[m]];
      const double dt = stamp_seconds - track.last_seen;
      track.center_velocity = (measured.center - track.observation.center) / dt;
      for (size_t i = 0; i < 4; ++i)
        track.corner_velocity[i] = (measured.corners[i] - track.observation.corners[i]) / dt;
      track.observation = measured;
      track.last_seen = stamp_seconds;
      if (track.observations == 0) track.first_seen = stamp_seconds;
      track.observations = std::min(track.observations + 1, options_.min_observations);
      track.confirmed =
        track.confirmed || (track.observations >= options_.min_observations &&
                            stamp_seconds - track.first_seen >= options_.confirm_time);
      if (track.confirmed) output.push_back({track.id, measured, true});
    } else if (valid[m]) {
      bool blocked = false;
      for (size_t t = 0; t < nearby.size(); ++t) {
        if (!nearby[t][m]) continue;
        const int assigned = assigned_measurement[t];
        // Unresolved nearby tracks retain their identity during ambiguity or a
        // rejected relabel. Once a track has its own unambiguous observation,
        // a spatially distinct arrival can start an independent tentative track.
        if (
          assigned < 0 || cv::norm(measured.center - current_measurements[assigned].center) <=
                            options_.center_gate_px)
          blocked = true;
      }
      if (!blocked)
        tracks_.push_back({next_id_++, measured, {}, {}, stamp_seconds, stamp_seconds, 1, false});
    }
  }
  // A finite-cost crossing ambiguity destroys physical identity information.
  // Reacquisition must confirm new IDs instead of asserting cross versus bounce.
  // Pure semantic-corner rejection is not assignment ambiguity and may coast.
  for (size_t t = ambiguous.size(); t-- > 0;)
    if (ambiguous[t]) tracks_.erase(tracks_.begin() + t);
  return output;
}

std::vector<TrackedDigit> DigitTracker::predictions(double stamp_seconds) const
{
  std::vector<TrackedDigit> result;
  if (!std::isfinite(stamp_seconds) || stamp_seconds <= 0 || stamp_seconds < last_stamp_)
    return result;
  for (const auto & track : tracks_)
    if (stamp_seconds - track.last_seen <= options_.loss_timeout)
      result.push_back({track.id, predict(track, stamp_seconds), track.confirmed});
  return result;
}

void DigitTracker::reset()
{
  tracks_.clear();
  last_stamp_ = 0;
  image_size_ = {};
  frame_id_.clear();
  // IDs remain monotonic across reset, avoiding accidental identity reuse.
}
}  // namespace fyt::auto_aim
