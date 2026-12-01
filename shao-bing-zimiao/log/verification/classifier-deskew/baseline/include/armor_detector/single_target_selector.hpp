// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_SINGLE_TARGET_SELECTOR_HPP_
#define ARMOR_DETECTOR_SINGLE_TARGET_SELECTOR_HPP_

#include <string>
#include <vector>

#include "armor_detector/types.hpp"

namespace fyt::auto_aim
{
struct SingleTargetOptions
{
  int min_observations = 2;
  double confirm_time = 0.04;
  double lost_timeout = 0.25;
  double center_gate_scale = 0.6;
  double center_gate_px = 12;
  double max_scale_ratio = 1.8;
  double ambiguity_margin = 0.10;
  void validate() const;
};

// Selects zero or one fresh observation. A retained lock never generates pixels.
class SingleTargetSelector
{
public:
  explicit SingleTargetSelector(const SingleTargetOptions & options = {});
  std::vector<Armor> select(
    const std::vector<Armor> & fresh_candidates, double stamp_seconds, cv::Size image_size,
    const std::string & frame_id);
  void reset();

private:
  SingleTargetOptions options_;
  bool has_context_ = false;
  double last_stamp_ = 0;
  cv::Size image_size_;
  std::string frame_id_;
  bool has_target_ = false;
  bool locked_ = false;
  Armor last_measured_;
  double first_seen_ = 0;
  double last_seen_ = 0;
  int observations_ = 0;
};
}  // namespace fyt::auto_aim
#endif
