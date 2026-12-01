// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_PREVIEW_IMAGE_HPP_
#define ARMOR_DETECTOR_PREVIEW_IMAGE_HPP_
#include <algorithm>
#include <cmath>
#include <opencv2/imgproc.hpp>
#include <stdexcept>

namespace fyt::auto_aim
{
inline cv::Mat letterboxPreview(const cv::Mat & image, cv::Size target)
{
  if (target.width < 1 || target.height < 1 || target.width > 3840 || target.height > 2160)
    throw std::invalid_argument("Preview dimensions must fit inside 3840x2160");
  if (image.empty()) return {};
  if (image.size() == target) return image;
  const double scale = std::min(
    static_cast<double>(target.width) / image.cols,
    static_cast<double>(target.height) / image.rows);
  const cv::Size content(
    std::clamp(static_cast<int>(std::lround(image.cols * scale)), 1, target.width),
    std::clamp(static_cast<int>(std::lround(image.rows * scale)), 1, target.height));
  cv::Mat resized;
  cv::resize(image, resized, content, 0, 0, scale < 1 ? cv::INTER_AREA : cv::INTER_LINEAR);
  cv::Mat preview = cv::Mat::zeros(target, image.type());
  resized.copyTo(preview(cv::Rect(
    (target.width - content.width) / 2, (target.height - content.height) / 2, content.width,
    content.height)));
  return preview;
}
class PreviewRateLimiter
{
public:
  bool ready(double seconds, double fps)
  {
    if (!std::isfinite(fps) || fps < 1 || fps > 120)
      throw std::invalid_argument("Preview frame rate must be in [1,120]");
    if (!std::isfinite(seconds) || seconds < 0) return false;
    const double period = 1.0 / fps;
    if (!initialized_ || seconds < last_observed_) {
      initialized_ = true;
      last_observed_ = seconds;
      next_due_ = seconds + period;
      return true;
    }
    last_observed_ = seconds;
    if (seconds + 1e-9 < next_due_) return false;
    // Advance the schedule rather than drifting to each slightly late camera
    // tick; after a long pause, emit only the newest frame, never catch up.
    next_due_ = seconds - next_due_ >= period ? seconds + period : next_due_ + period;
    return true;
  }

private:
  bool initialized_ = false;
  double last_observed_ = 0, next_due_ = 0;
};
}  // namespace fyt::auto_aim
#endif
