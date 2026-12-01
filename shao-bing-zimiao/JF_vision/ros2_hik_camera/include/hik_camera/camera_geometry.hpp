// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef HIK_CAMERA_CAMERA_GEOMETRY_HPP_
#define HIK_CAMERA_CAMERA_GEOMETRY_HPP_

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <sensor_msgs/msg/camera_info.hpp>
#include <stdexcept>

namespace hik_camera
{
// Hardware ROI keeps the original pixel pitch. Translate principal points;
// do not scale focal lengths as if the sensor image had been resized.
inline sensor_msgs::msg::CameraInfo cropCameraInfo(
  const sensor_msgs::msg::CameraInfo & source, uint32_t width, uint32_t height, uint32_t offset_x,
  uint32_t offset_y)
{
  if (
    width == 0 || height == 0 || uint64_t(offset_x) + width > source.width ||
    uint64_t(offset_y) + height > source.height || source.binning_x > 1 || source.binning_y > 1 ||
    source.roi.x_offset != 0 || source.roi.y_offset != 0 ||
    (source.roi.width != 0 && source.roi.width != source.width) ||
    (source.roi.height != 0 && source.roi.height != source.height) || source.k[0] <= 0 ||
    source.k[4] <= 0 ||
    !std::all_of(source.k.begin(), source.k.end(), [](double x) { return std::isfinite(x); }) ||
    !std::all_of(source.p.begin(), source.p.end(), [](double x) { return std::isfinite(x); }))
    throw std::invalid_argument("ROI requires valid full-sensor calibration and in-bounds pixels");
  auto output = source;
  output.width = width;
  output.height = height;
  for (int col = 0; col < 3; ++col) {
    output.k[col] -= offset_x * source.k[6 + col];
    output.k[3 + col] -= offset_y * source.k[6 + col];
  }
  for (int col = 0; col < 4; ++col) {
    output.p[col] -= offset_x * source.p[8 + col];
    output.p[4 + col] -= offset_y * source.p[8 + col];
  }
  // K/P now describe the published crop directly. A second ROI/binning hint
  // would cause downstream image_geometry users to apply the crop twice.
  output.roi = sensor_msgs::msg::RegionOfInterest{};
  output.binning_x = output.binning_y = 1;
  return output;
}
}  // namespace hik_camera
#endif
