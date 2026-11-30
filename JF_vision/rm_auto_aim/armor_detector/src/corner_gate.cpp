// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include "armor_detector/corner_gate.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <opencv2/imgproc.hpp>
#include <stdexcept>
#include <utility>

namespace fyt::auto_aim
{
namespace
{
bool finitePoint(const cv::Point2f & point)
{
  return std::isfinite(point.x) && std::isfinite(point.y);
}

double signedArea(const std::array<cv::Point2f, 4> & corners)
{
  const std::vector<cv::Point2f> points(corners.begin(), corners.end());
  return cv::contourArea(points, true);
}

cv::Point2f meanOf(const std::array<cv::Point2f, 4> & corners)
{
  cv::Point2f mean(0, 0);
  for (const auto & corner : corners) mean += corner;
  return mean * 0.25f;
}

double diagonalOf(const std::array<cv::Point2f, 4> & corners)
{
  return std::max(cv::norm(corners[0] - corners[2]), cv::norm(corners[1] - corners[3]));
}

double medianOf(std::vector<double> values)
{
  if (values.empty()) return 0.0;
  const size_t middle = values.size() / 2;
  std::nth_element(values.begin(), values.begin() + middle, values.end());
  if (values.size() % 2 == 1) return values[middle];
  const double upper = values[middle];
  std::nth_element(values.begin(), values.begin() + middle - 1, values.end());
  return 0.5 * (upper + values[middle - 1]);
}

// 单帧几何合法性；返回原因位（0 表示合法）。
uint32_t validateQuad(
  const std::array<cv::Point2f, 4> & corners, cv::Size image_size,
  const CornerGateOptions & options)
{
  const float tol = static_cast<float>(options.border_tolerance_px);
  for (const auto & corner : corners) {
    if (!finitePoint(corner)) return CornerGateReason::NOT_FINITE;
    if (
      corner.x < -tol || corner.y < -tol ||
      corner.x > static_cast<float>(image_size.width - 1) + tol ||
      corner.y > static_cast<float>(image_size.height - 1) + tol)
      return CornerGateReason::OUT_OF_IMAGE;
  }
  const std::vector<cv::Point2f> points(corners.begin(), corners.end());
  if (!cv::isContourConvex(points)) return CornerGateReason::NON_CONVEX;
  double shortest = std::numeric_limits<double>::infinity();
  for (size_t i = 0; i < corners.size(); ++i)
    shortest = std::min(
      shortest, static_cast<double>(cv::norm(corners[i] - corners[(i + 1) % corners.size()])));
  const double area = signedArea(corners);
  if (
    !std::isfinite(area) || !std::isfinite(shortest) || area <= 0.0 || area < options.min_area_px ||
    shortest < options.min_edge_px)
    return CornerGateReason::DEGENERATE;
  return 0;
}

// 相似变换（旋转+尺度+平移）拟合后的逐角残差；median/maximum 同时输出。
void similarityResiduals(
  const std::array<cv::Point2f, 4> & previous, const std::array<cv::Point2f, 4> & current,
  std::vector<double> & residuals, double & median, double & maximum)
{
  const cv::Point2f previous_mean = meanOf(previous);
  const cv::Point2f current_mean = meanOf(current);
  double dot = 0.0, cross = 0.0, variance = 0.0;
  for (size_t i = 0; i < 4; ++i) {
    const cv::Point2d x = cv::Point2d(previous[i]) - cv::Point2d(previous_mean);
    const cv::Point2d y = cv::Point2d(current[i]) - cv::Point2d(current_mean);
    dot += x.x * y.x + x.y * y.y;
    cross += x.x * y.y - x.y * y.x;
    variance += x.x * x.x + x.y * x.y;
  }
  const double angle = std::atan2(cross, dot);
  const double scale = variance > 1e-9 ? std::hypot(dot, cross) / variance : 1.0;
  const double cosine = std::cos(angle) * scale;
  const double sine = std::sin(angle) * scale;
  residuals.clear();
  residuals.reserve(4);
  for (size_t i = 0; i < 4; ++i) {
    const cv::Point2d x = cv::Point2d(previous[i]) - cv::Point2d(previous_mean);
    const cv::Point2d projected(
      cosine * x.x - sine * x.y + current_mean.x, sine * x.x + cosine * x.y + current_mean.y);
    residuals.push_back(cv::norm(cv::Point2d(current[i]) - projected));
  }
  median = medianOf(residuals);
  maximum = *std::max_element(residuals.begin(), residuals.end());
}

double edgeChangeRatio(
  const std::array<cv::Point2f, 4> & previous, const std::array<cv::Point2f, 4> & current)
{
  double ratio = 0.0;
  for (size_t i = 0; i < 4; ++i) {
    const double before = cv::norm(previous[i] - previous[(i + 1) % 4]);
    const double after = cv::norm(current[i] - current[(i + 1) % 4]);
    if (before > 1e-6) ratio = std::max(ratio, std::abs(after - before) / before);
  }
  return ratio;
}

double areaChangeRatio(
  const std::array<cv::Point2f, 4> & previous, const std::array<cv::Point2f, 4> & current)
{
  const double before = std::abs(signedArea(previous));
  const double after = std::abs(signedArea(current));
  if (before <= 1e-6) return 0.0;
  return std::abs(after - before) / before;
}

void addReason(CornerGateDiagnostic & diagnostic, uint32_t reason_bits)
{
  for (size_t bit = 0; bit < CornerGateReason::REASON_COUNT; ++bit)
    if ((reason_bits & (1u << bit)) != 0) ++diagnostic.reason_counts[bit];
}
}  // namespace

const char * cornerGateStatusName(CornerGateStatus status)
{
  switch (status) {
    case CornerGateStatus::VALID:
      return "VALID";
    case CornerGateStatus::SUSPECT:
      return "SUSPECT";
    default:
      return "INVALID";
  }
}

void CornerGateOptions::validate() const
{
  if (suspect_policy != "skip" && suspect_policy != "pass")
    throw std::invalid_argument("stabilization.suspect_policy must be skip or pass");
  for (const double value :
       {min_edge_px, min_area_px, max_dt_s, history_timeout_s, max_single_corner_residual_ratio,
        single_corner_median_multiplier, max_edge_change_ratio, max_area_change_ratio,
        center_gate_px, center_gate_scale, ambiguity_margin})
    if (!std::isfinite(value) || value <= 0)
      throw std::invalid_argument("Corner gate thresholds must be finite and positive");
  if (
    !std::isfinite(border_tolerance_px) || border_tolerance_px < 0.0 || border_tolerance_px > 64.0)
    throw std::invalid_argument("Corner gate border_tolerance_px must be in [0, 64]");
  if (
    max_single_corner_residual_ratio >= 1.0 || max_edge_change_ratio >= 4.0 ||
    max_area_change_ratio >= 4.0 || ambiguity_margin >= 1.0)
    throw std::invalid_argument("Corner gate thresholds are out of range");
}

CornerGate::CornerGate(const CornerGateOptions & options) : options_(options)
{
  options_.validate();
}

void CornerGate::reset()
{
  tracks_.clear();
  associations_.clear();
  has_context_ = false;
  last_stamp_ = 0;
  image_size_ = {};
  frame_id_.clear();
  last_camera_rotation_ = {};
  diagnostic_ = {};
}

void CornerGate::resetContext()
{
  tracks_.clear();
  associations_.clear();
  has_context_ = false;
  last_stamp_ = 0;
  last_camera_rotation_ = {};
  ++diagnostic_.reset_count;
}

void CornerGate::expireTracks(double stamp_seconds)
{
  tracks_.erase(
    std::remove_if(
      tracks_.begin(), tracks_.end(),
      [&](const Track & track) {
        return stamp_seconds - track.stamp > options_.history_timeout_s;
      }),
    tracks_.end());
}

int CornerGate::matchTrack(
  const std::string & number, const cv::Point2f & center, double diagonal) const
{
  int best = -1;
  double best_cost = std::numeric_limits<double>::infinity();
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

std::vector<CornerGateResult> CornerGate::evaluate(
  const std::vector<Armor> & armors, double stamp_seconds, cv::Size image_size,
  const std::string & frame_id, const CameraRotationContext & camera_rotation)
{
  std::vector<CornerGateResult> results(armors.size());
  diagnostic_ = {};
  associations_.assign(armors.size(), -1);
  if (
    !std::isfinite(stamp_seconds) || stamp_seconds <= 0 || image_size.width <= 0 ||
    image_size.height <= 0) {
    resetContext();
    return results;
  }
  if (
    has_context_ &&
    (image_size != image_size_ || frame_id != frame_id_ || stamp_seconds <= last_stamp_))
    resetContext();
  has_context_ = true;
  last_stamp_ = stamp_seconds;
  image_size_ = image_size;
  frame_id_ = frame_id;
  last_camera_rotation_ = camera_rotation;
  expireTracks(stamp_seconds);

  // 将各历史轨四角按 IMU 相机纯旋转投影到当前帧视角，消除云台快转导致的错配与误拒。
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

  // 单帧合法性 + 候选关联（数字一致、中心门内最近轨）。
  std::vector<int> best_track(armors.size(), -1);
  std::vector<double> best_cost(armors.size(), std::numeric_limits<double>::infinity());
  std::vector<double> second_cost(armors.size(), std::numeric_limits<double>::infinity());
  std::vector<double> diagonals(armors.size(), 0.0);
  for (size_t index = 0; index < armors.size(); ++index) {
    const auto & armor = armors[index];
    const uint32_t invalid = validateQuad(armor.corners, image_size, options_);
    if (invalid != 0) {
      results[index].status = CornerGateStatus::INVALID;
      results[index].reason_bits = invalid;
      ++diagnostic_.invalid;
      addReason(diagnostic_, results[index].reason_bits);
      continue;
    }
    diagonals[index] = diagonalOf(armor.corners);
    for (size_t track_index = 0; track_index < tracks_.size(); ++track_index) {
      const auto & track = tracks_[track_index];
      const auto & view = track_views[track_index];
      if (!view.valid || track.number != armor.number) continue;
      const double gate = options_.center_gate_px +
                          options_.center_gate_scale * std::max(view.diagonal, diagonals[index]);
      const double distance = cv::norm(armor.center - view.center);
      if (!std::isfinite(distance) || distance > gate) continue;
      const double cost = distance / gate;
      if (cost < best_cost[index]) {
        second_cost[index] = best_cost[index];
        best_cost[index] = cost;
        best_track[index] = static_cast<int>(track_index);
      } else if (cost < second_cost[index]) {
        second_cost[index] = cost;
      }
    }
    results[index].ambiguous = best_track[index] >= 0 && std::isfinite(second_cost[index]) &&
                               second_cost[index] - best_cost[index] <= options_.ambiguity_margin;
  }

  // 一对一贪心分配：歧义候选不抢占轨道，轨道也不被多条候选复用。
  struct Pair
  {
    double cost;
    size_t armor;
    size_t track;
  };
  std::vector<Pair> pairs;
  for (size_t index = 0; index < armors.size(); ++index) {
    if (
      best_track[index] < 0 || results[index].status != CornerGateStatus::VALID ||
      results[index].ambiguous)
      continue;
    pairs.push_back({best_cost[index], index, static_cast<size_t>(best_track[index])});
  }
  std::sort(
    pairs.begin(), pairs.end(), [](const Pair & a, const Pair & b) { return a.cost < b.cost; });
  std::vector<bool> track_used(tracks_.size(), false);
  for (const auto & pair : pairs) {
    if (associations_[pair.armor] >= 0 || track_used[pair.track]) continue;
    associations_[pair.armor] = static_cast<int>(pair.track);
    track_used[pair.track] = true;
  }

  // 时序检查：只有已关联且未歧义的候选才做比较；其余标 NO_HISTORY/AMBIGUOUS。
  for (size_t index = 0; index < armors.size(); ++index) {
    auto & result = results[index];
    if (result.status == CornerGateStatus::INVALID) {
      continue;
    }
    if (result.ambiguous) {
      result.reason_bits |= CornerGateReason::AMBIGUOUS_MATCH;
      ++diagnostic_.ambiguous;
      result.status = CornerGateStatus::VALID;
      ++diagnostic_.valid;
      addReason(diagnostic_, result.reason_bits);
      continue;
    }
    const int track_index = associations_[index];
    if (track_index < 0) {
      result.reason_bits |= CornerGateReason::NO_HISTORY;
      result.status = CornerGateStatus::VALID;
      ++diagnostic_.valid;
      ++diagnostic_.no_history;
      addReason(diagnostic_, result.reason_bits);
      continue;
    }
    const auto & track = tracks_[static_cast<size_t>(track_index)];
    const auto & view = track_views[static_cast<size_t>(track_index)];
    const auto & armor = armors[index];
    const double dt = stamp_seconds - track.stamp;
    result.track_age = dt;
    if (!std::isfinite(dt) || dt <= 1e-6 || dt > options_.max_dt_s) {
      result.reason_bits |= CornerGateReason::NO_HISTORY;
      result.status = CornerGateStatus::VALID;
      ++diagnostic_.valid;
      ++diagnostic_.no_history;
      addReason(diagnostic_, result.reason_bits);
      continue;
    }
    result.history_used = true;
    std::vector<double> residuals;
    double median = 0.0, maximum = 0.0;
    similarityResiduals(view.corners, armor.corners, residuals, median, maximum);
    const double diagonal = std::max(view.diagonal, diagonalOf(armor.corners));
    result.corner_residual_ratio = diagonal > 1e-6 ? maximum / diagonal : 0.0;
    result.edge_change_ratio = edgeChangeRatio(view.corners, armor.corners);
    result.area_change_ratio = areaChangeRatio(view.corners, armor.corners);
    result.center_error = cv::norm(armor.center - view.center);
    // 中心远跳的候选在关联阶段已无法匹配（成为新轨，不拒绝）；这里只做形状时序判断。
    const bool outlier = result.corner_residual_ratio > options_.max_single_corner_residual_ratio &&
                         maximum > options_.single_corner_median_multiplier * median + 1e-9;
    if (outlier) {
      result.status = CornerGateStatus::SUSPECT;
      result.reason_bits |= CornerGateReason::SINGLE_CORNER_OUTLIER;
    }
    if (result.edge_change_ratio > options_.max_edge_change_ratio) {
      result.status = CornerGateStatus::SUSPECT;
      result.reason_bits |= CornerGateReason::EDGE_JUMP;
    }
    if (result.area_change_ratio > options_.max_area_change_ratio) {
      result.status = CornerGateStatus::SUSPECT;
      result.reason_bits |= CornerGateReason::AREA_JUMP;
    }
    // 安全阀：同一目标连续被拒达到上限后放行本帧，并在 commit 时用它重建历史，
    // 避免阈值把连续帧全部吞掉（前端视觉与下游跟随即时恢复）。
    if (
      result.status == CornerGateStatus::SUSPECT &&
      track.consecutive_rejections >= options_.max_consecutive_rejections) {
      result.status = CornerGateStatus::VALID;
      result.forced_pass = true;
      result.reason_bits |= CornerGateReason::FORCED_PASS;
    }
    if (result.status == CornerGateStatus::VALID)
      ++diagnostic_.valid;
    else if (result.status == CornerGateStatus::SUSPECT)
      ++diagnostic_.suspect;
    else
      ++diagnostic_.invalid;
    addReason(diagnostic_, result.reason_bits);
  }

  // 未关联且有效的候选在 commit 时新建轨迹；歧义候选不新建也不更新历史。
  return results;
}

void CornerGate::storeTrack(int index, const Armor & armor, double stamp_seconds)
{
  Track track;
  track.id = next_id_++;
  track.number = armor.number;
  track.corners = armor.corners;
  track.center = armor.center;
  track.diagonal = diagonalOf(armor.corners);
  track.stamp = stamp_seconds;
  track.has_rotation = last_camera_rotation_.valid;
  track.r_world_cam = last_camera_rotation_.r_world_cam;
  if (index >= 0) {
    tracks_[static_cast<size_t>(index)] = track;
  } else {
    tracks_.push_back(track);
  }
}

void CornerGate::commit(
  const std::vector<Armor> & armors, const std::vector<CornerGateResult> & results,
  double stamp_seconds)
{
  if (
    armors.size() != results.size() || !std::isfinite(stamp_seconds) || stamp_seconds <= 0 ||
    !has_context_ || stamp_seconds != last_stamp_)
    return;
  expireTracks(stamp_seconds);
  for (size_t index = 0; index < armors.size(); ++index) {
    const int track_index = index < associations_.size() ? associations_[index] : -1;
    if (results[index].status == CornerGateStatus::VALID && !results[index].ambiguous) {
      if (track_index >= 0 && static_cast<size_t>(track_index) < tracks_.size())
        storeTrack(track_index, armors[index], stamp_seconds);
      else
        storeTrack(-1, armors[index], stamp_seconds);
      continue;
    }
    // 被拒帧不更新几何历史，但累计连续拒绝计数供安全阀使用。
    if (
      results[index].status == CornerGateStatus::SUSPECT && track_index >= 0 &&
      static_cast<size_t>(track_index) < tracks_.size())
      ++tracks_[static_cast<size_t>(track_index)].consecutive_rejections;
  }
}

std::vector<size_t> CornerGate::poseInputIndices(
  const std::vector<CornerGateResult> & results, const std::string & suspect_policy)
{
  std::vector<size_t> indices;
  indices.reserve(results.size());
  const bool pass_suspect = suspect_policy == "pass";
  for (size_t index = 0; index < results.size(); ++index) {
    if (results[index].status == CornerGateStatus::VALID) {
      indices.push_back(index);
    } else if (pass_suspect && results[index].status == CornerGateStatus::SUSPECT) {
      // 对照模式：SUSPECT 原样透传（不滤波、不更新历史），仅用于 A/B。
      indices.push_back(index);
    }
  }
  return indices;
}
}  // namespace fyt::auto_aim
