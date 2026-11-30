// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_TARGET_GEOMETRY_HPP_
#define ARMOR_DETECTOR_TARGET_GEOMETRY_HPP_
#include <cmath>
#include <stdexcept>
#include <vector>
namespace fyt::auto_aim
{
// Metres. +X normal, +Y left, +Z up. Left/top anchor the glyph; right/bottom
// remain independent audit measurements. Never balance their closure errors.
struct TargetGeometry
{
  double board_width = 0.160, board_height = 0.160;
  double digit_width = 0.072, digit_height = 0.144;
  double margin_left = 0.038, margin_right = 0.050;
  double margin_top = 0.008, margin_bottom = 0.008;
  static TargetGeometry digitOne()
  {
    TargetGeometry geometry;
    geometry.digit_width = 0.0521;
    geometry.margin_left = 0.0379;
    geometry.margin_right = 0.070;
    return geometry;
  }
  static TargetGeometry digitSeven()
  {
    TargetGeometry geometry;
    geometry.digit_width = 0.092;
    geometry.margin_left = 0.030;
    geometry.margin_right = 0.038;
    return geometry;
  }
  void validate() const
  {
    for (double v : {board_width, board_height, digit_width, digit_height})
      if (!std::isfinite(v) || v <= 0) throw std::invalid_argument("Invalid target dimension");
    for (double v : {margin_left, margin_right, margin_top, margin_bottom})
      if (!std::isfinite(v) || v < 0) throw std::invalid_argument("Invalid target margin");
    if (margin_left + digit_width > board_width || margin_top + digit_height > board_height)
      throw std::invalid_argument("Anchored digit does not fit inside board");
  }
  template <typename PointType>
  std::vector<PointType> objectPoints() const
  {
    validate();
    const double left = board_width / 2 - margin_left, right = left - digit_width;
    const double top = board_height / 2 - margin_top, bottom = top - digit_height;
    return {
      PointType(0, left, bottom), PointType(0, left, top), PointType(0, right, top),
      PointType(0, right, bottom)};
  }
};
}  // namespace fyt::auto_aim
#endif
