// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef RM_UTILS_PERFORMANCE_STAGE_TIMINGS_HPP_
#define RM_UTILS_PERFORMANCE_STAGE_TIMINGS_HPP_

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace fyt
{
namespace performance
{
// Single-owner accumulator. Use separate instances for capture, detection and
// preview threads. Means/maxima cover the full window; P95 uses the most recent
// 256 samples, keeping collection bounded and avoiding per-frame allocation.
class StageTimings
{
public:
  struct Snapshot
  {
    uint32_t sample_count = 0;
    double window_seconds = 0;
    std::vector<std::string> labels;
    std::vector<double> mean_ms, p95_ms, max_ms;
  };

  explicit StageTimings(std::vector<std::string> labels, double interval_seconds = 2.0)
  : labels_(std::move(labels)),
    interval_(interval_seconds),
    sums_(labels_.size(), 0),
    maxima_(labels_.size(), 0),
    recent_(capacity_ * labels_.size(), 0)
  {
    if (labels_.empty() || labels_.size() > 32 || !std::isfinite(interval_) || interval_ <= 0)
      throw std::invalid_argument("Invalid stage timing labels or interval");
  }

  // Invalid observations do not partially update a window or affect detection.
  bool add(const std::vector<double> & values)
  {
    if (values.size() != labels_.size()) return false;
    for (const double value : values)
      if (!std::isfinite(value) || value < 0) return false;
    for (size_t i = 0; i < values.size(); ++i) {
      sums_[i] += values[i];
      maxima_[i] = std::max(maxima_[i], values[i]);
      recent_[next_ * values.size() + i] = values[i];
    }
    next_ = (next_ + 1) % capacity_;
    if (recent_count_ < capacity_) ++recent_count_;
    ++count_;
    return true;
  }

  bool ready(double steady_seconds)
  {
    if (!std::isfinite(steady_seconds) || steady_seconds < 0) return false;
    if (!initialized_ || steady_seconds < start_) {
      initialized_ = true;
      start_ = steady_seconds;
      return false;
    }
    return count_ > 0 && steady_seconds - start_ >= interval_;
  }

  Snapshot take(double steady_seconds)
  {
    Snapshot result;
    result.sample_count = count_;
    result.labels = labels_;
    result.window_seconds =
      initialized_ && std::isfinite(steady_seconds) ? std::max(0.0, steady_seconds - start_) : 0;
    result.mean_ms.resize(labels_.size(), 0);
    result.p95_ms.resize(labels_.size(), 0);
    result.max_ms = maxima_;
    if (count_) {
      std::vector<double> sorted(recent_count_);
      const size_t rank = (95 * recent_count_ + 99) / 100 - 1;
      for (size_t i = 0; i < labels_.size(); ++i) {
        result.mean_ms[i] = sums_[i] / count_;
        for (size_t j = 0; j < recent_count_; ++j) sorted[j] = recent_[j * labels_.size() + i];
        std::nth_element(sorted.begin(), sorted.begin() + rank, sorted.end());
        result.p95_ms[i] = sorted[rank];
      }
    }
    count_ = 0;
    next_ = recent_count_ = 0;
    std::fill(sums_.begin(), sums_.end(), 0);
    std::fill(maxima_.begin(), maxima_.end(), 0);
    initialized_ = std::isfinite(steady_seconds) && steady_seconds >= 0;
    start_ = initialized_ ? steady_seconds : 0;
    return result;
  }

private:
  static constexpr size_t capacity_ = 256;
  std::vector<std::string> labels_;
  double interval_;
  std::vector<double> sums_, maxima_, recent_;
  size_t next_ = 0, recent_count_ = 0;
  uint32_t count_ = 0;
  bool initialized_ = false;
  double start_ = 0;
};
}  // namespace performance
}  // namespace fyt
#endif
