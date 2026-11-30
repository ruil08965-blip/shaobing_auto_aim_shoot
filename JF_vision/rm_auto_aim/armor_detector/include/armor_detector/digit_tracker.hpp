// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_DIGIT_TRACKER_HPP_
#define ARMOR_DETECTOR_DIGIT_TRACKER_HPP_

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "armor_detector/types.hpp"

namespace fyt::auto_aim
{
struct DigitTrackOptions
{
  int min_observations = 2;
  // Seconds; confirmation needs both count and elapsed observation time.
  double confirm_time = 0.04;
  double loss_timeout = 0.25;
  double reset_gap = 0.75;
  // Center gate = pixels + scale * the larger quad diagonal.
  double center_gate_px = 12.0;
  double center_gate_scale = 0.75;
  // Ratio of sqrt(area); semantic corner RMS is normalized by quad diagonal.
  double max_scale_ratio = 1.8;
  double corner_gate_scale = 0.35;
  // Minimum best-to-second-best dimensionless assignment cost gap.
  double ambiguity_margin = 0.12;
  // Extrapolation time is capped; displacement is also bounded by the gates.
  double prediction_horizon = 0.10;
  void validate() const;
};

struct TrackedDigit
{
  uint64_t track_id;
  Armor armor;
  bool confirmed = false;
};

// Predictions are search/debug state. Only update() returns fresh observations.
class DigitTracker
{
public:
  explicit DigitTracker(const DigitTrackOptions & options = {});
  std::vector<TrackedDigit> update(
    const std::vector<Armor> & current_measurements, double stamp_seconds, cv::Size image_size,
    const std::string & frame_id);
  std::vector<TrackedDigit> predictions(double stamp_seconds) const;
  void reset();

private:
  struct Track
  {
    uint64_t id;
    Armor observation;
    cv::Point2f center_velocity{};
    std::array<cv::Point2f, 4> corner_velocity{};
    double first_seen;
    double last_seen;
    int observations = 1;
    bool confirmed = false;
  };
  Armor predict(const Track & track, double stamp_seconds) const;
  DigitTrackOptions options_;
  std::vector<Track> tracks_;
  uint64_t next_id_ = 1;
  double last_stamp_ = 0;
  cv::Size image_size_;
  std::string frame_id_;
};
}  // namespace fyt::auto_aim
#endif
