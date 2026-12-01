// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_MULTI_TARGET_SELECTOR_HPP_
#define ARMOR_DETECTOR_MULTI_TARGET_SELECTOR_HPP_

#include "armor_detector/single_target_selector.hpp"

namespace fyt::auto_aim
{
// Bounded independent single-target filters, with exclusive candidate assignment.
// Predictions retain identity only; select() returns current measured pixels.
class MultiTargetSelector
{
public:
  explicit MultiTargetSelector(const SingleTargetOptions & options = {}, int max_targets = 3);
  std::vector<Armor> select(
    const std::vector<Armor> & fresh_candidates, double stamp_seconds, cv::Size image_size,
    const std::string & frame_id, const CameraRotationContext & camera_rotation = {});
  const SelectionDiagnostic & diagnostic() const { return diagnostic_; }
  void reset();

private:
  SingleTargetOptions options_;
  int max_targets_;
  std::vector<SingleTargetSelector> tracks_;
  bool has_context_ = false;
  double last_stamp_ = 0;
  cv::Size image_size_;
  std::string frame_id_;
  SelectionDiagnostic diagnostic_;
};
}  // namespace fyt::auto_aim
#endif
