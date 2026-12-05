// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include "armor_detector/corner_stabilizer.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <opencv2/imgproc.hpp>
#include <stdexcept>

namespace fyt::auto_aim
{
namespace
{
constexpr double kInfinity = std::numeric_limits<double>::infinity();

// 两帧四角的相似变换：旋转角（rad）与尺度比。
struct SimilarityMotion
{
  double angle = 0;
  double scale = 1;
};

SimilarityMotion fitMotion(
  const std::array<cv::Point2f, 4> & from, const std::array<cv::Point2f, 4> & to)
{
  SimilarityMotion motion;
  cv::Point2f from_mean(0, 0), to_mean(0, 0);
  for (size_t i = 0; i < 4; ++i) {
    from_mean += from[i];
    to_mean += to[i];
  }
  from_mean *= 0.25f;
  to_mean *= 0.25f;
  double dot = 0.0, cross = 0.0, variance = 0.0;
  for (size_t i = 0; i < 4; ++i) {
    const cv::Point2d x = cv::Point2d(from[i]) - cv::Point2d(from_mean);
    const cv::Point2d y = cv::Point2d(to[i]) - cv::Point2d(to_mean);
    dot += x.x * y.x + x.y * y.y;
    cross += x.x * y.y - x.y * y.x;
    variance += x.x * x.x + x.y * x.y;
  }
  motion.angle = std::atan2(cross, dot);
  motion.scale = variance > 1e-9 ? std::hypot(dot, cross) / variance : 1.0;
  return motion;
}

bool computeLogAspect(const std::array<cv::Point2f, 4> & corners, double & log_aspect)
{
  // Semantic upright order: 0=BL, 1=TL, 2=TR, 3=BR.
  const double width =
    0.5 * (cv::norm(corners[2] - corners[1]) + cv::norm(corners[3] - corners[0]));
  const double height =
    0.5 * (cv::norm(corners[0] - corners[1]) + cv::norm(corners[3] - corners[2]));
  if (!std::isfinite(width) || !std::isfinite(height) || width <= 1e-3 || height <= 1e-3) {
    return false;
  }
  log_aspect = std::log(width / height);
  return std::isfinite(log_aspect);
}
}  // namespace

void CornerStabilizerOptions::validate() const
{
  for (const double value :
       {tau_static_ms, tau_fast_ms, speed_low_diag_per_s, speed_high_diag_per_s, reset_gap_s,
        max_lag_ratio})
    if (!std::isfinite(value) || value <= 0)
      throw std::invalid_argument("Corner filter time/speed thresholds must be positive");
  for (const double value : {center_gate_px, center_gate_scale, ambiguity_margin})
    if (!std::isfinite(value) || value <= 0)
      throw std::invalid_argument("Corner filter association thresholds must be positive");
  if (tau_fast_ms > tau_static_ms)
    throw std::invalid_argument("Corner filter tau_fast_ms must not exceed tau_static_ms");
  if (!std::isfinite(tau_shape_static_ms) || tau_shape_static_ms < 0.0)
    throw std::invalid_argument(
      "Corner filter tau_shape_static_ms must be finite and non-negative");
  if (tau_shape_static_ms > 0.0 && tau_fast_ms > tau_shape_static_ms)
    throw std::invalid_argument("Corner filter tau_fast_ms must not exceed tau_shape_static_ms");
  if (speed_high_diag_per_s <= speed_low_diag_per_s)
    throw std::invalid_argument("Corner filter speed_high must exceed speed_low");
  if (max_lag_ratio >= 2.0 || ambiguity_margin >= 1.0)
    throw std::invalid_argument("Corner filter lag/ambiguity thresholds are out of range");
  for (const double value : {rot_ref_rad_s, scale_ref_per_s, motion_filter_tau_ms})
    if (!std::isfinite(value) || value <= 0)
      throw std::invalid_argument("Corner filter rotation/scale triggers must be positive");
  if (!std::isfinite(aspect_ref_per_s) || aspect_ref_per_s < 0)
    throw std::invalid_argument("Corner filter aspect_ref_per_s must be finite and non-negative");
  if (!std::isfinite(hold_px) || hold_px < 0)
    throw std::invalid_argument("Corner filter hold_px must be finite and non-negative");
}

cv::Point2f CornerStabilizer::meanOf(const std::array<cv::Point2f, 4> & corners)
{
  cv::Point2f mean(0, 0);
  for (const auto & corner : corners) mean += corner;
  return mean * 0.25f;
}

double CornerStabilizer::diagonalOf(const std::array<cv::Point2f, 4> & corners)
{
  return std::max(cv::norm(corners[0] - corners[2]), cv::norm(corners[1] - corners[3]));
}

bool CornerStabilizer::validCorners(const std::array<cv::Point2f, 4> & corners)
{
  for (const auto & corner : corners)
    if (!std::isfinite(corner.x) || !std::isfinite(corner.y)) return false;
  const std::vector<cv::Point2f> points(corners.begin(), corners.end());
  if (!cv::isContourConvex(points)) return false;
  const double area = cv::contourArea(points, true);
  return std::isfinite(area) && area > 1.0;
}

CornerStabilizer::CornerStabilizer(const CornerStabilizerOptions & options) : options_(options)
{
  options_.validate();
}

void CornerStabilizer::reset()
{
  tracks_.clear();
  has_context_ = false;
  last_stamp_ = 0;
  image_size_ = {};
  frame_id_.clear();
  diagnostic_ = {};
}

void CornerStabilizer::resetContext()
{
  tracks_.clear();
  has_context_ = false;
  last_stamp_ = 0;
  ++diagnostic_.reset_count;
}

void CornerStabilizer::expire(double stamp_seconds)
{
  const size_t before = tracks_.size();
  tracks_.erase(
    std::remove_if(
      tracks_.begin(), tracks_.end(),
      [&](const Track & track) { return stamp_seconds - track.stamp > options_.reset_gap_s; }),
    tracks_.end());
  diagnostic_.expired += static_cast<uint32_t>(before - tracks_.size());
}

int CornerStabilizer::match(
  const std::string & number, const cv::Point2f & center, double diagonal) const
{
  int best = -1;
  double best_cost = kInfinity;
  for (size_t index = 0; index < tracks_.size(); ++index) {
    const auto & track = tracks_[index];
    if (track.number != number) continue;
    const double gate =
      options_.center_gate_px + options_.center_gate_scale * std::max(track.diagonal, diagonal);
    const double distance = cv::norm(center - track.center);
    if (!std::isfinite(distance) || distance > gate) continue;
    const double cost = distance / gate;
    if (cost < best_cost) {
      best_cost = cost;
      best = static_cast<int>(index);
    }
  }
  return best;
}

void CornerStabilizer::remember(
  int index, const Armor & armor, double stamp_seconds, bool use_corners,
  const CameraRotationContext & camera_rotation, double rotation_rate, double scale_rate,
  double aspect_rate, double raw_log_aspect, bool has_log_aspect)
{
  Track track;
  track.number = armor.number;
  track.corners = armor.corners;
  track.center = use_corners ? meanOf(armor.corners) : armor.center;
  track.diagonal = diagonalOf(armor.corners);
  track.stamp = stamp_seconds;
  track.rotation_rate = rotation_rate;
  track.scale_rate = scale_rate;
  track.aspect_rate = aspect_rate;
  if (has_log_aspect) {
    track.log_aspect = raw_log_aspect;
    track.has_log_aspect = true;
  } else {
    track.has_log_aspect = computeLogAspect(armor.corners, track.log_aspect);
  }
  track.has_rotation = camera_rotation.valid;
  track.r_world_cam = camera_rotation.r_world_cam;
  if (index >= 0 && static_cast<size_t>(index) < tracks_.size())
    tracks_[static_cast<size_t>(index)] = track;
  else
    tracks_.push_back(track);
}

std::vector<StabilizedArmor> CornerStabilizer::update(
  const std::vector<Armor> & armors, const std::vector<bool> & reset_flags, double stamp_seconds,
  cv::Size image_size, const std::string & frame_id, const CameraRotationContext & camera_rotation)
{
  std::vector<StabilizedArmor> outputs(armors.size());
  for (size_t index = 0; index < armors.size(); ++index) {
    outputs[index].armor = armors[index];
    outputs[index].raw = armors[index];
  }
  diagnostic_ = {};
  if (
    armors.empty() || !std::isfinite(stamp_seconds) || stamp_seconds <= 0 ||
    image_size.width <= 0 || image_size.height <= 0)
    return outputs;
  if (
    has_context_ &&
    (image_size != image_size_ || frame_id != frame_id_ || stamp_seconds <= last_stamp_))
    resetContext();
  has_context_ = true;
  last_stamp_ = stamp_seconds;
  image_size_ = image_size;
  frame_id_ = frame_id;
  expire(stamp_seconds);

  // 用当前帧 IMU 旋转矩阵把历史轨迹角点补偿到当前视角：
  // 1) 杜绝云台转动时“旧像素角点 + 新 IMU 姿态”混拼导致的虚假世界漂移与闭环震荡；
  // 2) 自适应速度与旋转/缩放检测仅反映目标真实世界相对运动。
  struct TrackView
  {
    bool valid = true;
    std::array<cv::Point2f, 4> corners{};
    cv::Point2f center{};
    double diagonal = 0.0;
  };
  std::vector<TrackView> track_views(tracks_.size());
  for (size_t track_index = 0; track_index < tracks_.size(); ++track_index) {
    const auto & track = tracks_[track_index];
    auto & view = track_views[track_index];
    if (camera_rotation.valid && track.has_rotation) {
      if (warpCornersByRotation(track.corners, track.r_world_cam, camera_rotation, view.corners)) {
        view.center = meanOf(view.corners);
        view.diagonal = diagonalOf(view.corners);
      } else {
        view.valid = false;
      }
    } else {
      view.corners = track.corners;
      view.center = track.center;
      view.diagonal = track.diagonal;
    }
  }

  // 关联（数字一致 + 中心门），歧义时不滤波、不更新状态。
  std::vector<int> best(armors.size(), -1);
  std::vector<double> best_cost(armors.size(), kInfinity);
  std::vector<double> second_cost(armors.size(), kInfinity);
  std::vector<double> diagonals(armors.size(), 0.0);
  std::vector<bool> raw_valid(armors.size(), false);
  std::vector<bool> ambiguous(armors.size(), false);
  for (size_t index = 0; index < armors.size(); ++index) {
    if (!validCorners(armors[index].corners)) continue;
    raw_valid[index] = true;
    diagonals[index] = diagonalOf(armors[index].corners);
    for (size_t track_index = 0; track_index < tracks_.size(); ++track_index) {
      const auto & track = tracks_[track_index];
      const auto & view = track_views[track_index];
      if (!view.valid || track.number != armors[index].number) continue;
      const double gate = options_.center_gate_px +
                          options_.center_gate_scale * std::max(view.diagonal, diagonals[index]);
      const double distance = cv::norm(armors[index].center - view.center);
      if (!std::isfinite(distance) || distance > gate) continue;
      const double cost = distance / gate;
      if (cost < best_cost[index]) {
        second_cost[index] = best_cost[index];
        best_cost[index] = cost;
        best[index] = static_cast<int>(track_index);
      } else if (cost < second_cost[index]) {
        second_cost[index] = cost;
      }
    }
    ambiguous[index] = best[index] >= 0 && std::isfinite(second_cost[index]) &&
                       second_cost[index] - best_cost[index] <= options_.ambiguity_margin;
  }

  struct Pair
  {
    double cost;
    size_t armor;
    size_t track;
  };
  std::vector<Pair> pairs;
  for (size_t index = 0; index < armors.size(); ++index) {
    if (best[index] < 0 || ambiguous[index] || !raw_valid[index]) continue;
    pairs.push_back({best_cost[index], index, static_cast<size_t>(best[index])});
  }
  std::sort(
    pairs.begin(), pairs.end(), [](const Pair & a, const Pair & b) { return a.cost < b.cost; });
  std::vector<int> assigned(armors.size(), -1);
  std::vector<bool> track_used(tracks_.size(), false);
  for (const auto & pair : pairs) {
    if (track_used[pair.track]) continue;
    assigned[pair.armor] = static_cast<int>(pair.track);
    track_used[pair.track] = true;
  }

  for (size_t index = 0; index < armors.size(); ++index) {
    auto & output = outputs[index];
    const auto & raw = armors[index];
    if (!raw_valid[index]) {
      ++diagnostic_.passed_through;
      continue;
    }
    const bool force_reset = index < reset_flags.size() && reset_flags[index];
    if (ambiguous[index]) {
      ++diagnostic_.ambiguous;
      ++diagnostic_.passed_through;
      continue;
    }
    if (force_reset) {
      output.reset = true;
      ++diagnostic_.reset;
      remember(assigned[index], raw, stamp_seconds, true, camera_rotation);
      continue;
    }
    const int track_index = assigned[index];
    if (track_index < 0) {
      ++diagnostic_.passed_through;
      remember(-1, raw, stamp_seconds, true, camera_rotation);
      continue;
    }
    const auto & track = tracks_[static_cast<size_t>(track_index)];
    const auto & view = track_views[static_cast<size_t>(track_index)];
    const double dt = stamp_seconds - track.stamp;
    if (!std::isfinite(dt) || dt <= 1e-6 || dt > options_.reset_gap_s) {
      output.reset = true;
      ++diagnostic_.reset;
      remember(track_index, raw, stamp_seconds, true, camera_rotation);
      continue;
    }
    const auto & prev_corners = view.corners;
    const auto & prev_center = view.center;
    // 滞后上限按“当前帧”对角线衡量：相对当前测量尺寸的不一致更直观，
    // 触发时回退原始四角（安全方向），不会把过期形状送进 PnP。
    const double diagonal = std::max(diagonals[index], 1e-6);
    const double center_step = cv::norm(raw.center - prev_center);
    const double speed = diagonal > 1e-6 ? center_step / (diagonal * dt) : 0.0;
    const double span = options_.speed_high_diag_per_s - options_.speed_low_diag_per_s;
    const double speed_blend =
      span > 1e-9 ? std::clamp((speed - options_.speed_low_diag_per_s) / span, 0.0, 1.0) : 0.0;
    // 旋转/缩放变化率（先对有符号变化率低通，再取绝对值判断）：
    // 220 FPS 下像素量化导致的正负交替微抖会被低通抵消，不再被 abs() 整流成虚假高速旋转/缩放；
    // 真实单向原地自转或快速逼近仍持续累加，照常触发快速跟随。
    const auto motion = fitMotion(prev_corners, raw.corners);
    const double angle_delta = std::atan2(std::sin(motion.angle), std::cos(motion.angle));
    const double signed_rotation_rate = angle_delta / dt;
    const double signed_scale_rate = std::log(std::max(motion.scale, 1e-6)) / dt;
    const double motion_alpha = 1.0 - std::exp(-(dt * 1000.0) / options_.motion_filter_tau_ms);
    const double filtered_rotation =
      motion_alpha * signed_rotation_rate + (1.0 - motion_alpha) * track.rotation_rate;
    const double filtered_scale =
      motion_alpha * signed_scale_rate + (1.0 - motion_alpha) * track.scale_rate;
    const double rotation_blend =
      std::clamp(std::abs(filtered_rotation) / options_.rot_ref_rad_s, 0.0, 1.0);
    const double scale_blend =
      std::clamp(std::abs(filtered_scale) / options_.scale_ref_per_s, 0.0, 1.0);
    double raw_log_aspect = 0.0;
    const bool has_raw_aspect = computeLogAspect(raw.corners, raw_log_aspect);
    double filtered_aspect = track.aspect_rate;
    if (has_raw_aspect && track.has_log_aspect) {
      const double signed_aspect_rate = (raw_log_aspect - track.log_aspect) / dt;
      filtered_aspect =
        motion_alpha * signed_aspect_rate + (1.0 - motion_alpha) * track.aspect_rate;
    } else {
      filtered_aspect *= (1.0 - motion_alpha);
    }
    double aspect_blend = 0.0;
    if (options_.aspect_ref_per_s > 0.0) {
      const double aspect_low = 0.35 * options_.aspect_ref_per_s;
      const double aspect_span = options_.aspect_ref_per_s - aspect_low;
      aspect_blend =
        aspect_span > 1e-9
          ? std::clamp((std::abs(filtered_aspect) - aspect_low) / aspect_span, 0.0, 1.0)
          : 0.0;
    }
    const double blend = std::max({speed_blend, rotation_blend, scale_blend});
    const double shape_blend = std::max(blend, aspect_blend);
    const double tau_center_ms =
      options_.tau_static_ms + (options_.tau_fast_ms - options_.tau_static_ms) * blend;
    const double shape_static_ms =
      options_.tau_shape_static_ms > 0.0 ? options_.tau_shape_static_ms : options_.tau_static_ms;
    const double tau_shape_ms =
      shape_static_ms + (options_.tau_fast_ms - shape_static_ms) * shape_blend;
    // 死区保持：无快速触发且原始四角相对旋转补偿后的上次输出偏差很小时冻结输出。
    if (options_.hold_px > 0.0 && shape_blend < 0.5) {
      double max_delta = 0.0;
      for (size_t corner = 0; corner < 4; ++corner)
        max_delta = std::max(
          max_delta, static_cast<double>(cv::norm(raw.corners[corner] - prev_corners[corner])));
      if (max_delta <= options_.hold_px) {
        Armor held = raw;
        held.corners = prev_corners;
        held.center = prev_center;
        output.armor = held;
        output.filtered = true;
        output.alpha = 0.0;
        output.lag_px = max_delta;
        output.track_age = dt;
        output.speed_diag_per_s = speed;
        ++diagnostic_.filtered;
        remember(
          track_index, held, stamp_seconds, true, camera_rotation, filtered_rotation,
          filtered_scale, filtered_aspect, raw_log_aspect, has_raw_aspect);
        continue;
      }
    }
    // 中心/形状双通道解耦滤波：中心极致低延迟（管瞄准方向），相对形状更平稳（管测距/姿态稳态）。
    const double alpha_center = 1.0 - std::exp(-(dt * 1000.0) / tau_center_ms);
    const double alpha_shape = 1.0 - std::exp(-(dt * 1000.0) / tau_shape_ms);
    const cv::Point2f raw_center = meanOf(raw.corners);
    const cv::Point2f filtered_center = static_cast<float>(alpha_center) * raw_center +
                                        static_cast<float>(1.0 - alpha_center) * prev_center;
    std::array<cv::Point2f, 4> filtered{};
    double lag = 0.0;
    for (size_t corner = 0; corner < 4; ++corner) {
      const cv::Point2f raw_offset = raw.corners[corner] - raw_center;
      const cv::Point2f prev_offset = prev_corners[corner] - prev_center;
      filtered[corner] = filtered_center + static_cast<float>(alpha_shape) * raw_offset +
                         static_cast<float>(1.0 - alpha_shape) * prev_offset;
      lag = std::max(lag, static_cast<double>(cv::norm(filtered[corner] - raw.corners[corner])));
    }
    output.alpha = alpha_center;
    output.track_age = dt;
    output.speed_diag_per_s = speed;
    output.lag_px = lag;
    const bool bounded = lag <= options_.max_lag_ratio * diagonal;
    if (!validCorners(filtered) || !bounded) {
      // 滤波输出不可用或滞后超限：本帧回退原始并重建状态，绝不输出非法/过期形状。
      output.fallback = true;
      output.reset = true;
      ++diagnostic_.fallback;
      ++diagnostic_.reset;
      remember(track_index, raw, stamp_seconds, true, camera_rotation);
      continue;
    }
    Armor filtered_armor = raw;
    filtered_armor.corners = filtered;
    filtered_armor.center = filtered_center;
    output.armor = filtered_armor;
    output.filtered = true;
    ++diagnostic_.filtered;
    remember(
      track_index, filtered_armor, stamp_seconds, true, camera_rotation, filtered_rotation,
      filtered_scale, filtered_aspect, raw_log_aspect, has_raw_aspect);
  }
  // 空帧返回空结果，不下发历史；保持"当前帧无测量则输出空"的既有语义。
  return outputs;
}
}  // namespace fyt::auto_aim
