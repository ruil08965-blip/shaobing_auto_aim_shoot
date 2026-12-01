// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_PREVIEW_OVERLAY_HPP_
#define ARMOR_DETECTOR_PREVIEW_OVERLAY_HPP_

#include <cstdint>
#include <limits>
#include <std_msgs/msg/header.hpp>
#include <string>

#include "armor_detector/preview_image.hpp"
#include "armor_detector/types.hpp"

namespace fyt::auto_aim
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
namespace preview_detail
{
using Quad = std::array<cv::Point2f, 4>;

// Inspect only the resized, unpainted RGB preview. A rejected crop leaves
// the display points intact. All coordinates here are preview pixels.
inline void refineCorners(const cv::Mat & image, const cv::Rect & content, Quad & points)
{
  constexpr int padding = 5;
  constexpr int max_working_side = 112;
  constexpr float max_corner_shift_squared = 9;
  if (
    image.type() != CV_8UC3 || cv::norm(points[1] - points[0]) < 8 ||
    cv::norm(points[2] - points[1]) < 8)
    return;
  // Leave room for a complete edge transition and exclude the letterbox bars.
  if (!std::all_of(points.begin(), points.end(), [&](const auto & p) {
        return p.x >= content.x + padding && p.y >= content.y + padding &&
               p.x < content.br().x - padding && p.y < content.br().y - padding;
      }))
    return;
  const auto bounds = cv::boundingRect(cv::Mat(points));
  const cv::Rect roi(
    bounds.x - padding, bounds.y - padding, bounds.width + 2 * padding,
    bounds.height + 2 * padding);
  auto sample = image(roi);
  const int long_side = std::max(roi.width, roi.height);
  if (long_side > max_working_side) {
    const double scale = static_cast<double>(max_working_side) / long_side;
    cv::resize(
      sample, sample,
      {std::max(1, cvRound(roi.width * scale)), std::max(1, cvRound(roi.height * scale))}, 0, 0,
      cv::INTER_LINEAR);
  }

  cv::Mat gray, mask;
  cv::cvtColor(sample, gray, cv::COLOR_RGB2GRAY);
  double dark, bright;
  cv::minMaxLoc(gray, &dark, &bright);
  const float contrast = static_cast<float>(bright - dark);
  if (contrast < 48) return;
  const float level = static_cast<float>((dark + bright) * 0.5);
  cv::threshold(gray, mask, level, 255, cv::THRESH_BINARY);
  std::vector<std::vector<cv::Point>> contours;
  cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_NONE);
  if (contours.size() != 1 || contours.front().size() < 8) return;
  const auto & contour = contours.front();
  const auto contour_bounds = cv::boundingRect(contour);
  if (
    contour_bounds.x == 0 || contour_bounds.y == 0 || contour_bounds.br().x >= gray.cols ||
    contour_bounds.br().y >= gray.rows)
    return;

  const float scale_x = static_cast<float>(roi.width) / gray.cols;
  const float scale_y = static_cast<float>(roi.height) / gray.rows;
  const std::array<cv::Point, 4> neighbors{{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};
  std::vector<cv::Point2f> boundary;
  boundary.reserve(contour.size() * 2);
  size_t sharp = 0;
  for (const auto & p : contour) {
    const float value = gray.at<uint8_t>(p);
    float strongest_step = 0;
    for (const auto & offset : neighbors) {
      const float other = gray.at<uint8_t>(p + offset);
      if (other > level) continue;
      const float step = value - other;
      strongest_step = std::max(strongest_step, step);
      const float fraction = (value - level) / step;
      boundary.emplace_back(
        roi.x + (p.x + fraction * offset.x + 0.5f) * scale_x - 0.5f,
        roi.y + (p.y + fraction * offset.y + 0.5f) * scale_y - 0.5f);
    }
    if (strongest_step == 0) return;
    // A clear edge should cross much of the tonal range in one pixel.
    if (strongest_step >= 0.35f * contrast) ++sharp;
  }
  if (sharp * 5 < contour.size() * 4) return;

  Quad fitted;
  cv::minAreaRect(boundary).points(fitted.data());
  // Inherit P0..P3 from the measured quad, even when the numeral is rotated.
  size_t shift = 0;
  float best_cost = std::numeric_limits<float>::infinity();
  for (size_t candidate = 0; candidate < fitted.size(); ++candidate) {
    float cost = 0;
    for (size_t i = 0; i < points.size(); ++i) {
      const auto delta = fitted[(i + candidate) % fitted.size()] - points[i];
      cost += delta.dot(delta);
    }
    if (cost < best_cost) {
      best_cost = cost;
      shift = candidate;
    }
  }
  std::rotate(fitted.begin(), fitted.begin() + shift, fitted.end());
  for (size_t i = 0; i < points.size(); ++i) {
    const auto delta = fitted[i] - points[i];
    if (delta.dot(delta) > max_corner_shift_squared) return;
  }
  points = fitted;
}
}  // namespace preview_detail

inline void drawPreviewResults(
  cv::Mat & image, const std::vector<Armor> & observations, const PreviewTransform & transform,
  bool refine_corners = true)
{
  constexpr size_t max_refined_boxes = 3;
  // Sample every display box before painting any of them onto the preview.
  std::vector<preview_detail::Quad> boxes;
  boxes.reserve(observations.size());
  const auto content =
    cv::Rect(transform.offset, transform.content) & cv::Rect(0, 0, image.cols, image.rows);
  for (const auto & armor : observations) {
    auto & points = boxes.emplace_back();
    for (size_t i = 0; i < points.size(); ++i) points[i] = transform.map(armor.corners[i]);
    if (refine_corners && boxes.size() <= max_refined_boxes)
      preview_detail::refineCorners(image, content, points);
  }
  for (size_t index = 0; index < observations.size(); ++index) {
    const auto & armor = observations[index];
    const auto & points = boxes[index];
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
// 阶段1安全阀配套：被角点质量门跳过的原始检测用灰色细框显示，避免前端画面
// 出现"掉帧"观感。仅显示，不参与 PnP 或控制；被跳过目标本帧无位姿。
inline void drawSkippedCorners(
  cv::Mat & image, const std::vector<Armor> & armors, const std::vector<std::string> & labels,
  const PreviewTransform & transform, const std::string & default_label = "SKIPPED")
{
  const cv::Scalar gray(170, 170, 170);
  for (size_t index = 0; index < armors.size(); ++index) {
    std::array<cv::Point2f, 4> points{};
    bool valid = true;
    for (size_t corner = 0; corner < 4; ++corner) {
      points[corner] = transform.map(armors[index].corners[corner]);
      valid = valid && std::isfinite(points[corner].x) && std::isfinite(points[corner].y);
    }
    if (!valid) continue;
    for (size_t corner = 0; corner < 4; ++corner)
      drawPreviewLine(image, points[corner], points[(corner + 1) % 4], gray);
    const std::string label = index < labels.size() ? labels[index] : default_label;
    cv::putText(
      image, label, transform.map(armors[index].center) + cv::Point2f(-18.0f, 16.0f),
      cv::FONT_HERSHEY_SIMPLEX, 0.42, gray, 1, cv::LINE_AA);
  }
}
}  // namespace fyt::auto_aim
#endif
