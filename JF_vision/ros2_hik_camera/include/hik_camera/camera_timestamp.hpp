// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef HIK_CAMERA_CAMERA_TIMESTAMP_HPP_
#define HIK_CAMERA_CAMERA_TIMESTAMP_HPP_

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace hik_camera
{
// Aligns host capture timestamps to exposure midpoint, applies an optional signed
// calibration offset, and guarantees strictly monotonic positive nanosecond stamps
// even if exposure_time or timestamp_offset_ms is adjusted dynamically at runtime.
class CameraTimestampTracker
{
public:
  int64_t computeStampNs(
    int64_t capture_now_ns, double exposure_time_us, double timestamp_offset_ms = 0.0) noexcept
  {
    const double safe_exposure_us =
      (std::isfinite(exposure_time_us) && exposure_time_us > 0.0) ? exposure_time_us : 0.0;
    const double safe_offset_ms = std::isfinite(timestamp_offset_ms) ? timestamp_offset_ms : 0.0;
    const int64_t half_exposure_ns = static_cast<int64_t>(std::llround(safe_exposure_us * 500.0));
    const int64_t offset_ns = static_cast<int64_t>(std::llround(safe_offset_ms * 1e6));

    int64_t adjusted = capture_now_ns - half_exposure_ns + offset_ns;
    if (adjusted < 1) adjusted = 1;
    if (has_last_ && adjusted <= last_stamp_ns_) adjusted = last_stamp_ns_ + 1;

    last_stamp_ns_ = adjusted;
    has_last_ = true;
    return adjusted;
  }

  void reset() noexcept
  {
    has_last_ = false;
    last_stamp_ns_ = 0;
  }

private:
  bool has_last_ = false;
  int64_t last_stamp_ns_ = 0;
};
}  // namespace hik_camera
#endif  // HIK_CAMERA_CAMERA_TIMESTAMP_HPP_
