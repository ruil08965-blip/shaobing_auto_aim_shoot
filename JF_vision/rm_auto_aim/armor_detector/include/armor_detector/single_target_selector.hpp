// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_SINGLE_TARGET_SELECTOR_HPP_
#define ARMOR_DETECTOR_SINGLE_TARGET_SELECTOR_HPP_

#include <cstdint>
#include <string>
#include <vector>

#include "armor_detector/rotation_compensation.hpp"
#include "armor_detector/types.hpp"

namespace fyt::auto_aim
{
struct SingleTargetOptions
{
  int min_observations = 1;   // Admit the first valid current-frame measurement.
  double confirm_time = 0.0;  // No temporal confirmation delay.
  double lost_timeout = 0.25;
  double center_gate_scale = 0.6;
  double center_gate_px = 12;
  double max_scale_ratio = 1.8;
  double ambiguity_margin = 0.10;
  bool motion_enabled = true;
  double prediction_horizon = 0.10;   // Seconds since the last real observation.
  double recovery_timeout = 0.20;     // Bounded reacquisition after an observed missed frame.
  double max_prediction_scale = 2.0;  // Maximum prediction displacement in quad diagonals.
  double measurement_noise_px = 2.0;
  double acceleration_noise = 3000.0;  // Acceleration standard deviation, pixels/s^2.
  void validate() const;
};

struct SelectionDiagnostic
{
  enum Status : uint8_t {
    BYPASSED = 0,
    SELECTED = 1,
    CONFIRMING = 2,
    NO_CANDIDATES = 3,
    INVALID_CANDIDATES = 4,
    ASSOCIATION_REJECTED = 5,
    AMBIGUOUS = 6,
    INVALID_CONTEXT = 7,
  };
  Status status = BYPASSED;
  bool prediction_used = false;
  bool resumed = false;
  bool lock_retained = false;
  double age = 0;
  uint32_t valid_candidates = 0;
  uint32_t association_rejections = 0;
};

// Selects zero or one fresh observation. A retained lock never generates pixels.
class SingleTargetSelector
{
public:
  struct AssociationProbe
  {
    bool retained = false;
    bool locked = false;
    bool recovering = false;
    std::vector<bool> valid;
    std::vector<double> costs;
  };
  explicit SingleTargetSelector(const SingleTargetOptions & options = {});
  // Read-only association proposal. Does not refresh the track or generate measurements.
  AssociationProbe probe(
    const std::vector<Armor> & candidates, double stamp_seconds, cv::Size image_size,
    const std::string & frame_id, const CameraRotationContext & camera_rotation = {}) const;
  std::vector<Armor> select(
    const std::vector<Armor> & fresh_candidates, double stamp_seconds, cv::Size image_size,
    const std::string & frame_id, const CameraRotationContext & camera_rotation = {});
  void reset();
  const SelectionDiagnostic & diagnostic() const { return diagnostic_; }

private:
  struct MatchContext
  {
    cv::Point2d center;
    double sigma = 0;
    bool use_prediction = false;
    bool recovering = false;
  };
  bool compensatedPrevious(
    const CameraRotationContext & camera_rotation, Armor & prev_measured,
    cv::Vec4d & prev_motion) const;
  MatchContext matchContext(
    double stamp_seconds, const Armor & prev_measured, const cv::Vec4d & prev_motion) const;
  void updateMotion(
    const Armor & measured, double stamp_seconds, bool new_target, const Armor & prev_measured,
    const cv::Vec4d & prev_motion, bool rotation_valid);
  void predictMotion(
    double dt, const cv::Vec4d & base_state, cv::Vec4d & state, cv::Matx22d & covariance) const;

  SingleTargetOptions options_;
  bool has_context_ = false;
  double last_stamp_ = 0;
  cv::Size image_size_;
  std::string frame_id_;
  bool has_target_ = false;
  bool locked_ = false;
  Armor last_measured_;
  bool has_rotation_ = false;
  cv::Matx33d last_r_world_cam_ = cv::Matx33d::eye();
  double first_seen_ = 0;
  double last_seen_ = 0;
  int observations_ = 0;
  // Four states (u, v, du/dt, dv/dt). The independent image axes share the
  // same 2x2 position/velocity covariance; all calculations are fixed-size.
  cv::Vec4d motion_state_ = cv::Vec4d::all(0);
  cv::Matx22d motion_covariance_ = cv::Matx22d::eye();
  bool velocity_initialized_ = false;
  bool missed_since_last_measurement_ = false;
  SelectionDiagnostic diagnostic_;
};
}  // namespace fyt::auto_aim
#endif
