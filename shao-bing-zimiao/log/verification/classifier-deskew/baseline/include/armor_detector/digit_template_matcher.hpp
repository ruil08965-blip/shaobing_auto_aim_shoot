// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_DIGIT_TEMPLATE_MATCHER_HPP_
#define ARMOR_DETECTOR_DIGIT_TEMPLATE_MATCHER_HPP_

#include <array>
#include <opencv2/core.hpp>
#include <optional>
#include <vector>

namespace fyt::auto_aim
{
using SemanticQuad = std::array<cv::Point2f, 4>;

struct GlyphReference
{
  cv::Mat mask;
  // Upright target coordinates: BL, TL, TR, BR. Padding is not a reference edge.
  SemanticQuad reference_corners;
};

struct MatcherOptions
{
  int max_working_side = 192;
  int iterations = 35;
  double min_ecc = 0.80;
  double min_iou = 0.65;
  double min_foreground_precision = 0.80;
  double min_foreground_recall = 0.80;
  double max_contour_distance_fraction = 0.03;
  double min_quadrant_support = 0.60;
};

struct GlyphMatch
{
  SemanticQuad corners_original;
  cv::Point2f center_original;
  // Reference mask coordinates -> undistorted full-frame pixel coordinates.
  cv::Matx33d template_to_undistorted;
  double ecc = 0;
  double iou = 0;
  double foreground_precision = 0;
  double foreground_recall = 0;
  double contour_p90_px = 0;
};

class DigitTemplateMatcher
{
public:
  explicit DigitTemplateMatcher(GlyphReference reference, MatcherOptions options = {});
  void setCameraModel(const cv::Mat & K, const cv::Mat & D, cv::Size original_size);
  std::optional<GlyphMatch> match(
    const cv::Mat & component_mask, cv::Point roi_origin,
    const SemanticQuad & initial_corners_original) const;

private:
  GlyphReference reference_;
  MatcherOptions options_;
  cv::Mat template_image_;
  SemanticQuad template_corners_;
  cv::Matx33d reference_to_work_;
  std::vector<cv::Point2f> reference_boundary_, reference_boundary_units_;
  cv::Mat camera_matrix_, distortion_;
  cv::Size original_size_;
};
}  // namespace fyt::auto_aim
#endif  // ARMOR_DETECTOR_DIGIT_TEMPLATE_MATCHER_HPP_
