// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef BASELINE_ARMOR_DETECTOR_PREVIEW_OVERLAY_HPP_
#define BASELINE_ARMOR_DETECTOR_PREVIEW_OVERLAY_HPP_

#include <std_msgs/msg/header.hpp>

#include "baseline_preview_image.hpp"
#include "armor_detector/types.hpp"

namespace fyt::auto_aim::baseline
{
inline bool samePreviewFrame(
  const std_msgs::msg::Header & image, const std_msgs::msg::Header & measurement)
{
  return image.frame_id == measurement.frame_id && image.stamp.sec == measurement.stamp.sec &&
         image.stamp.nanosec == measurement.stamp.nanosec;
}
constexpr int PREVIEW_SUBPIXEL_SHIFT = 8;
inline cv::Point previewSubpixelPoint(const cv::Point2f & point)
{
  constexpr int units = 1 << PREVIEW_SUBPIXEL_SHIFT;
  return {cvRound(point.x * units), cvRound(point.y * units)};
}
inline void drawPreviewLine(
  cv::Mat & image, const cv::Point2f & a, const cv::Point2f & b, const cv::Scalar & color,
  int thickness = 1)
{
  cv::line(
    image, previewSubpixelPoint(a), previewSubpixelPoint(b), color, thickness, cv::LINE_AA,
    PREVIEW_SUBPIXEL_SHIFT);
}
inline void drawPreviewCircle(
  cv::Mat & image, const cv::Point2f & center, float radius, const cv::Scalar & color,
  int thickness = -1)
{
  cv::circle(
    image, previewSubpixelPoint(center), cvRound(radius * (1 << PREVIEW_SUBPIXEL_SHIFT)), color,
    thickness, cv::LINE_AA, PREVIEW_SUBPIXEL_SHIFT);
}
inline void drawPreviewResults(
  cv::Mat & image, const std::vector<Armor> & observations, const PreviewTransform & transform)
{
  // Drawing-only mapping: recognition, association and PnP keep original pixels.
  for (const auto & armor : observations) {
    std::array<cv::Point2f, 4> points;
    for (size_t i = 0; i < points.size(); ++i) points[i] = transform.map(armor.corners[i]);
    for (size_t i = 0; i < points.size(); ++i) {
      drawPreviewLine(image, points[i], points[(i + 1) % 4], {0, 255, 0});
      drawPreviewCircle(image, points[i], 2.5f, {255, 160, 0});
      cv::putText(
        image, "P" + std::to_string(i), points[i] + cv::Point2f(4, -4), cv::FONT_HERSHEY_SIMPLEX,
        0.35, {255, 200, 0}, 1, cv::LINE_AA);
    }
    const auto center = transform.map(armor.center);
    drawPreviewLine(image, center - cv::Point2f(5, 0), center + cv::Point2f(5, 0), {255, 255, 0});
    drawPreviewLine(image, center - cv::Point2f(0, 5), center + cv::Point2f(0, 5), {255, 255, 0});
    cv::putText(
      image, "digit " + armor.classfication_result, center + cv::Point2f(-43, -17),
      cv::FONT_HERSHEY_SIMPLEX, 0.45, {0, 255, 0}, 1, cv::LINE_AA);
  }
}
}  // namespace fyt::auto_aim::baseline
#endif
