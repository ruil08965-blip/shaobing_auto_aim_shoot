// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_ROTATION_COMPENSATION_HPP_
#define ARMOR_DETECTOR_ROTATION_COMPENSATION_HPP_

#include <algorithm>
#include <array>
#include <cmath>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <vector>

namespace fyt::auto_aim
{
// 当前帧相机内参与姿态（r_world_cam 将 camera_optical_frame 向量映射到世界/odom 坐标系）。
// 用于把上一帧图像角点通过纯旋转单应性投影到当前帧视角，消除云台自转造成的像素偏移与滞后。
struct CameraRotationContext
{
  bool valid = false;
  cv::Matx33d k = cv::Matx33d::eye();
  cv::Matx33d k_inv = cv::Matx33d::eye();
  cv::Matx33d r_world_cam = cv::Matx33d::eye();
};

inline bool finiteMatrix(const cv::Matx33d & mat) noexcept
{
  for (int i = 0; i < 9; ++i) {
    if (!std::isfinite(mat.val[i])) return false;
  }
  return true;
}

inline CameraRotationContext makeCameraRotationContext(
  const std::array<double, 9> & k_row_major, const cv::Matx33d & r_world_cam) noexcept
{
  CameraRotationContext ctx;
  cv::Matx33d k;
  for (int i = 0; i < 9; ++i) k.val[i] = k_row_major[static_cast<size_t>(i)];
  if (!finiteMatrix(k) || !finiteMatrix(r_world_cam)) return ctx;
  const double fx = k(0, 0);
  const double fy = k(1, 1);
  if (fx <= 1.0 || fy <= 1.0) return ctx;
  // 校验旋转矩阵为有效右手正交阵（det ≈ +1），防止损坏 TF 导致镜像或 180° 翻转。
  const double det = cv::determinant(r_world_cam);
  if (!std::isfinite(det) || std::abs(det - 1.0) > 0.05) return ctx;
  const cv::Matx33d ortho_err = r_world_cam.t() * r_world_cam - cv::Matx33d::eye();
  double max_err = 0.0;
  for (int i = 0; i < 9; ++i) max_err = std::max(max_err, std::abs(ortho_err.val[i]));
  if (max_err > 0.05) return ctx;

  cv::Matx33d k_inv;
  if (
    std::abs(k(0, 1)) < 1e-6 && std::abs(k(1, 0)) < 1e-6 && std::abs(k(2, 0)) < 1e-6 &&
    std::abs(k(2, 1)) < 1e-6 && std::abs(k(2, 2) - 1.0) < 1e-6) {
    k_inv = cv::Matx33d(1.0 / fx, 0.0, -k(0, 2) / fx, 0.0, 1.0 / fy, -k(1, 2) / fy, 0.0, 0.0, 1.0);
  } else {
    bool inverted = false;
    k_inv = k.inv(cv::DECOMP_LU, &inverted);
    if (!inverted || !finiteMatrix(k_inv)) return ctx;
  }

  ctx.valid = true;
  ctx.k = k;
  ctx.k_inv = k_inv;
  ctx.r_world_cam = r_world_cam;
  return ctx;
}

// 校验帧间相对旋转不超过安全角上限（约 75°），防止相机大角度甩转/180° 回头时误投到相机后方。
inline bool safeRelativeRotation(
  const cv::Matx33d & prev_r_world_cam, const CameraRotationContext & curr,
  cv::Matx33d & r_rel) noexcept
{
  if (!curr.valid || !finiteMatrix(prev_r_world_cam)) return false;
  r_rel = curr.r_world_cam.t() * prev_r_world_cam;
  const double trace = r_rel(0, 0) + r_rel(1, 1) + r_rel(2, 2);
  const double cos_angle = 0.5 * (trace - 1.0);
  return std::isfinite(cos_angle) && cos_angle >= 0.25;
}

inline bool warpPointByRotation(
  const cv::Point2f & pt, const cv::Matx33d & prev_r_world_cam, const CameraRotationContext & curr,
  cv::Point2f & out) noexcept
{
  if (!std::isfinite(pt.x) || !std::isfinite(pt.y)) return false;
  cv::Matx33d r_rel;
  if (!safeRelativeRotation(prev_r_world_cam, curr, r_rel)) return false;
  const cv::Vec3d ray_prev = curr.k_inv * cv::Vec3d(pt.x, pt.y, 1.0);
  const cv::Vec3d ray_curr = r_rel * ray_prev;
  // 严格要求投影射线位于当前相机光轴前方，杜绝 z<=0 透视除零或 180° 反向符号翻转。
  if (!std::isfinite(ray_curr[2]) || ray_curr[2] <= 0.1) return false;
  const cv::Vec3d proj = curr.k * (ray_curr * (1.0 / ray_curr[2]));
  if (!std::isfinite(proj[0]) || !std::isfinite(proj[1])) return false;
  out = {static_cast<float>(proj[0]), static_cast<float>(proj[1])};
  return true;
}

inline bool warpCornersByRotation(
  const std::array<cv::Point2f, 4> & in, const cv::Matx33d & prev_r_world_cam,
  const CameraRotationContext & curr, std::array<cv::Point2f, 4> & out)
{
  cv::Matx33d r_rel;
  if (!safeRelativeRotation(prev_r_world_cam, curr, r_rel)) return false;
  for (size_t i = 0; i < 4; ++i) {
    if (!std::isfinite(in[i].x) || !std::isfinite(in[i].y)) return false;
    const cv::Vec3d ray_prev = curr.k_inv * cv::Vec3d(in[i].x, in[i].y, 1.0);
    const cv::Vec3d ray_curr = r_rel * ray_prev;
    if (!std::isfinite(ray_curr[2]) || ray_curr[2] <= 0.1) return false;
    const cv::Vec3d proj = curr.k * (ray_curr * (1.0 / ray_curr[2]));
    if (!std::isfinite(proj[0]) || !std::isfinite(proj[1])) return false;
    out[i] = {static_cast<float>(proj[0]), static_cast<float>(proj[1])};
  }
  const std::vector<cv::Point2f> points(out.begin(), out.end());
  const double area = cv::contourArea(points, true);
  return cv::isContourConvex(points) && std::isfinite(area) && area > 1.0;
}

// 将图像平面速度矢量按相对旋转的面内滚转角对齐到当前帧。
inline cv::Point2d rotateInPlaneVelocity(
  const cv::Point2d & vel, const cv::Matx33d & prev_r_world_cam,
  const CameraRotationContext & curr) noexcept
{
  cv::Matx33d r_rel;
  if (!safeRelativeRotation(prev_r_world_cam, curr, r_rel)) return vel;
  const double norm_xy = std::hypot(r_rel(0, 0), r_rel(1, 0));
  if (!std::isfinite(norm_xy) || norm_xy < 0.5) return vel;
  const double c = r_rel(0, 0) / norm_xy;
  const double s = r_rel(1, 0) / norm_xy;
  return {c * vel.x - s * vel.y, s * vel.x + c * vel.y};
}
}  // namespace fyt::auto_aim

#endif  // ARMOR_DETECTOR_ROTATION_COMPENSATION_HPP_
