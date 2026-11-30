// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_PREVIEW_IMAGE_HPP_
#define ARMOR_DETECTOR_PREVIEW_IMAGE_HPP_
#include <algorithm>
#include <cmath>
#include <opencv2/imgproc.hpp>
#include <stdexcept>

namespace fyt::auto_aim
{
inline void validatePreviewSize(cv::Size target)
{
  if (target.width < 1 || target.height < 1 || target.width > 3840 || target.height > 2160)
    throw std::invalid_argument("Preview dimensions must fit inside 3840x2160");
}
struct PreviewTransform
{
  cv::Size content;
  cv::Point offset;
  double scale_x = 1, scale_y = 1;

  PreviewTransform(cv::Size original, cv::Size target)
  {
    validatePreviewSize(target);
    if (original.width < 1 || original.height < 1)
      throw std::invalid_argument("Preview source must have positive dimensions");
    const double scale = std::min(
      static_cast<double>(target.width) / original.width,
      static_cast<double>(target.height) / original.height);
    content = {
      std::clamp(static_cast<int>(std::lround(original.width * scale)), 1, target.width),
      std::clamp(static_cast<int>(std::lround(original.height * scale)), 1, target.height)};
    offset = {(target.width - content.width) / 2, (target.height - content.height) / 2};
    scale_x = static_cast<double>(content.width) / original.width;
    scale_y = static_cast<double>(content.height) / original.height;
  }

  cv::Point2f map(const cv::Point2f & point) const
  {
    // Match resize's pixel-center convention, including rounded output sizes.
    return {
      static_cast<float>((point.x + 0.5) * scale_x - 0.5 + offset.x),
      static_cast<float>((point.y + 0.5) * scale_y - 0.5 + offset.y)};
  }
};
inline cv::Mat letterboxPreview(const cv::Mat & image, cv::Size target)
{
  validatePreviewSize(target);
  if (image.empty()) return {};
  if (image.size() == target) return image;
  const PreviewTransform transform(image.size(), target);
  const cv::Rect bounds(transform.offset, transform.content);
  cv::Mat preview(target, image.type());
  auto content = preview(bounds);
  cv::resize(
    image, content, transform.content, 0, 0,
    transform.scale_x < 1 || transform.scale_y < 1 ? cv::INTER_AREA : cv::INTER_LINEAR);
  // Content is already in the canvas. Fill only the padding.
  cv::copyMakeBorder(
    content, preview, bounds.y, target.height - bounds.br().y, bounds.x,
    target.width - bounds.br().x, cv::BORDER_CONSTANT | cv::BORDER_ISOLATED);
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
