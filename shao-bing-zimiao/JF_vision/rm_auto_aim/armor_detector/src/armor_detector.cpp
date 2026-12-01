// Copyright Chen Jun 2023. Licensed under the MIT License.
//
// Additional modifications and features by Chengfu Zou, Labor. Licensed under Apache License 2.0.
//
// Copyright (C) FYT Vision Group. All rights reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "armor_detector/armor_detector.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <opencv2/imgproc.hpp>
#include <stdexcept>

namespace fyt::auto_aim
{
void DigitParams::validate() const
{
  if (
    (foreground_mode != "white" && foreground_mode != "color") || value_min < 0 ||
    value_min > 255 || saturation_max < 0 || saturation_max > 255 || color_difference_min < 0 ||
    color_difference_min > 255 || color_close_kernel < 1 || color_close_kernel > 15 ||
    color_close_kernel % 2 == 0 || !std::isfinite(color_seed_ratio) || color_seed_ratio < 0 ||
    color_seed_ratio > 1 || local_seed_radius_px < 16 || local_seed_radius_px > 512 ||
    min_area < 1 || min_side < 2 || max_candidates < 1 || max_candidates > 256 ||
    !std::isfinite(max_area_fraction) || max_area_fraction <= 0 || max_area_fraction > 1 ||
    !std::isfinite(max_aspect_ratio) || max_aspect_ratio < 1)
    throw std::invalid_argument("Invalid digit foreground/geometry parameters");
  if (
    allowed_numbers.empty() || allowed_numbers.size() > 32 ||
    std::any_of(
      allowed_numbers.begin(), allowed_numbers.end(),
      [](const std::string & id) { return id.empty() || id == "negative" || id == "base"; }) ||
    !std::isfinite(min_fill_ratio) || !std::isfinite(max_fill_ratio) || min_fill_ratio <= 0 ||
    max_fill_ratio > 1 || min_fill_ratio >= max_fill_ratio ||
    !std::isfinite(min_number_aspect_ratio) || !std::isfinite(max_number_aspect_ratio) ||
    min_number_aspect_ratio <= 0 || min_number_aspect_ratio >= max_number_aspect_ratio ||
    !std::isfinite(min_number_1_aspect_ratio) || min_number_1_aspect_ratio <= 0 ||
    min_number_1_aspect_ratio >= max_number_aspect_ratio ||
    !std::isfinite(max_number_7_aspect_ratio) ||
    max_number_7_aspect_ratio <= min_number_aspect_ratio || led_core_diff_p75_min < 0 ||
    led_core_diff_p75_min > 255 || led_border_v_median_max < 0 || led_border_v_median_max > 255 ||
    led_min_contrast < 0 || led_min_contrast > 255)
    throw std::invalid_argument("Invalid digit whitelist or contour thresholds");
}
CandidateEvaluation DigitParams::evaluateCandidate(const Armor & armor, int foreground_area) const
{
  using Reason = rm_interfaces::msg::DebugArmor;
  CandidateEvaluation result;
  if (
    std::find(allowed_numbers.begin(), allowed_numbers.end(), armor.number) ==
    allowed_numbers.end()) {
    result.rejection_reason = Reason::UNLISTED_NUMBER;
    return result;
  }
  if (
    armor.component_mask.empty() || armor.component_mask.type() != CV_8UC1 ||
    !std::all_of(armor.corners.begin(), armor.corners.end(), [](const cv::Point2f & p) {
      return std::isfinite(p.x) && std::isfinite(p.y);
    })) {
    result.rejection_reason = Reason::INVALID_GEOMETRY;
    return result;
  }
  const double width = (cv::norm(armor.corners[1] - armor.corners[2]) +
                        cv::norm(armor.corners[0] - armor.corners[3])) /
                       2;
  const double height = (cv::norm(armor.corners[0] - armor.corners[1]) +
                         cv::norm(armor.corners[2] - armor.corners[3])) /
                        2;
  if (!std::isfinite(width) || !std::isfinite(height) || width < 1 || height < 1) {
    result.rejection_reason = Reason::INVALID_GEOMETRY;
    return result;
  }
  result.aspect_ratio = width / height;
  // connectedComponentsWithStats already counted this label's foreground pixels.
  // Reuse that count rather than rescanning the same mask at each filter stage.
  result.fill_ratio =
    (foreground_area >= 0 ? foreground_area : cv::countNonZero(armor.component_mask)) /
    (width * height);
  const double min_aspect =
    armor.number == "1" ? min_number_1_aspect_ratio : min_number_aspect_ratio;
  if (result.aspect_ratio < min_aspect)
    result.rejection_reason = Reason::ASPECT_TOO_SMALL;
  else if (
    result.aspect_ratio >
    (armor.number == "7" ? max_number_7_aspect_ratio : max_number_aspect_ratio))
    result.rejection_reason = Reason::ASPECT_TOO_LARGE;
  else if (result.fill_ratio < min_fill_ratio)
    result.rejection_reason = Reason::FILL_TOO_SMALL;
  else if (result.fill_ratio > max_fill_ratio)
    result.rejection_reason = Reason::FILL_TOO_LARGE;
  return result;
}
std::pair<double, double> DigitParams::allowedAspectBounds() const
{
  double min_ar = std::numeric_limits<double>::infinity();
  double max_ar = 0.0;
  for (const auto & number : allowed_numbers) {
    min_ar = std::min(min_ar, number == "1" ? min_number_1_aspect_ratio : min_number_aspect_ratio);
    max_ar = std::max(max_ar, number == "7" ? max_number_7_aspect_ratio : max_number_aspect_ratio);
  }
  if (!std::isfinite(min_ar) || max_ar <= 0.0) {
    return {min_number_aspect_ratio, max_number_aspect_ratio};
  }
  return {min_ar, max_ar};
}
bool DigitParams::acceptsCandidate(const Armor & armor) const
{
  return evaluateCandidate(armor).accepted();
}
Detector::Detector(const DigitParams & params, EnemyColor color)
: digit_params(params), detect_color(color)
{
  digit_params.validate();
}
void Detector::setImageUp(cv::Point2f up) noexcept
{
  const double norm = std::hypot(static_cast<double>(up.x), static_cast<double>(up.y));
  if (!std::isfinite(norm) || norm < 0.2) {
    image_up_ = {0.0f, -1.0f};
    return;
  }
  image_up_ = {static_cast<float>(up.x / norm), static_cast<float>(up.y / norm)};
}
cv::Size2f Detector::assignBoxCorners(Armor & armor, const std::vector<cv::Point> & pixels) const
{
  if (!digit_params.gravity_aligned_box) {
    const auto envelope = cv::minAreaRect(pixels);
    armor.setEnvelope(envelope, 0);
    return envelope.size;
  }
  // 沿 IMU 重力投影的竖直向上向量 v_up 与正交水平向右向量 u_right 先做四方向极值逼近；
  // 正立/微倾/纯仰俯时严格锁死 IMU 重力方向（杜绝圆弧 3 上 minAreaRect ±15° 歪框跳变），
  // 当靶板自身大滚转（20°~75°）且旋转外接框显著更紧致时平滑跟随主轴，兼顾大角度识别与精确测距。
  const cv::Point2f v_up = image_up_;
  const cv::Point2f u_right(-v_up.y, v_up.x);
  auto projectBounds = [&](cv::Point2f axis_right, cv::Point2f axis_up) {
    float s_min = std::numeric_limits<float>::infinity();
    float s_max = -std::numeric_limits<float>::infinity();
    float t_min = std::numeric_limits<float>::infinity();
    float t_max = -std::numeric_limits<float>::infinity();
    for (const auto & p : pixels) {
      const float px = static_cast<float>(p.x);
      const float py = static_cast<float>(p.y);
      const float s = px * axis_right.x + py * axis_right.y;
      const float t = px * axis_up.x + py * axis_up.y;
      if (s < s_min) s_min = s;
      if (s > s_max) s_max = s;
      if (t < t_min) t_min = t;
      if (t > t_max) t_max = t;
    }
    return std::array<float, 4>{s_min, s_max, t_min, t_max};
  };

  auto bounds = projectBounds(u_right, v_up);
  cv::Point2f eff_up = v_up;
  cv::Point2f eff_right = u_right;
  const double area_up =
    static_cast<double>(bounds[1] - bounds[0]) * static_cast<double>(bounds[3] - bounds[2]);
  if (area_up >= 1.0) {
    const cv::RotatedRect mar = cv::minAreaRect(pixels);
    const double l_long =
      std::max(static_cast<double>(mar.size.width), static_cast<double>(mar.size.height));
    const double l_short =
      std::min(static_cast<double>(mar.size.width), static_cast<double>(mar.size.height));
    const double area_rot = l_long * l_short;
    const double tight = area_rot / area_up;
    const double mar_ar = l_short > 1e-3 ? l_long / l_short : 0.0;
    // 大俯仰压扁后的数字接近正方形（mar_ar≈1.0~1.30），minAreaRect 主轴病态易误斜切；
    // 仅当轮廓明显细长（mar_ar>1.30）且旋转外接框显著更紧致（tight<0.84）时才判定为真实大滚转。
    if (tight < 0.84 && mar_ar > 1.30) {
      cv::Point2f raw[4];
      mar.points(raw);
      const cv::Point2f e0 = raw[1] - raw[0];
      const cv::Point2f e1 = raw[2] - raw[1];
      const double l0 = std::hypot(e0.x, e0.y);
      const double l1 = std::hypot(e1.x, e1.y);
      cv::Point2f v_mar = l0 >= l1 ? e0 : e1;
      const double len = std::max(l0, l1);
      if (len > 1e-3) {
        v_mar = {static_cast<float>(v_mar.x / len), static_cast<float>(v_mar.y / len)};
        // 强制取与 IMU 世界向上向量点积为正的方向，杜绝 180° 倒翻。
        if (v_mar.x * v_up.x + v_mar.y * v_up.y < 0.0f) v_mar = -v_mar;
        const double cos_a = static_cast<double>(v_mar.x * v_up.x + v_mar.y * v_up.y);
        const double sin_a = static_cast<double>(v_mar.x * u_right.x + v_mar.y * u_right.y);
        const double delta_deg = std::abs(std::atan2(sin_a, cos_a)) * (180.0 / CV_PI);
        if (delta_deg > 18.0 && delta_deg <= 72.0) {
          const double wt = std::clamp((0.84 - tight) / (0.84 - 0.76), 0.0, 1.0);
          const double wa = std::clamp((delta_deg - 18.0) / (26.0 - 18.0), 0.0, 1.0);
          const double wm = std::clamp((mar_ar - 1.30) / (1.45 - 1.30), 0.0, 1.0);
          const double w = wt * wa * wm;
          if (w > 1e-4) {
            const double bx = (1.0 - w) * v_up.x + w * v_mar.x;
            const double by = (1.0 - w) * v_up.y + w * v_mar.y;
            const double bnorm = std::hypot(bx, by);
            if (bnorm > 1e-4) {
              eff_up = {static_cast<float>(bx / bnorm), static_cast<float>(by / bnorm)};
              eff_right = {-eff_up.y, eff_up.x};
              bounds = projectBounds(eff_right, eff_up);
            }
          }
        }
      }
    }
  }

  armor.pose_points_valid = false;
  armor.quarter_turns_ccw = 0;
  // 语义顺序 P0 左下(BL), P1 左上(TL), P2 右上(TR), P3 右下(BR)，保持正面积绕序。
  armor.corners[0] = bounds[0] * eff_right + bounds[2] * eff_up;
  armor.corners[1] = bounds[0] * eff_right + bounds[3] * eff_up;
  armor.corners[2] = bounds[1] * eff_right + bounds[3] * eff_up;
  armor.corners[3] = bounds[1] * eff_right + bounds[2] * eff_up;
  armor.center =
    0.25f * (armor.corners[0] + armor.corners[1] + armor.corners[2] + armor.corners[3]);
  return {bounds[1] - bounds[0], bounds[3] - bounds[2]};
}

bool Detector::passesLedPhysicalCheck(
  const cv::Mat & input, const Armor & armor, cv::Point component_origin) const
{
  if (!digit_params.led_physical_check_enabled || digit_params.foreground_mode != "color") {
    return true;
  }
  if (input.empty() || input.type() != CV_8UC3) {
    return true;
  }
  if (armor.component_mask.empty() || armor.component_mask.type() != CV_8UC1) {
    return false;
  }

  const int rows = input.rows;
  const int cols = input.cols;
  const int selected = detect_color == EnemyColor::RED ? 0 : 2;
  const int opposite = selected == 0 ? 2 : 0;

  // 1) 候选数字内部稀疏指针采样（<=128点，栈上零堆分配），校验自发光 LED 的核心色纯度。
  constexpr size_t kMaxCoreSamples = 128;
  std::array<int, kMaxCoreSamples> core_diffs{};
  std::array<int, kMaxCoreSamples> core_vs{};
  size_t core_count = 0;

  const int mw = armor.component_mask.cols;
  const int mh = armor.component_mask.rows;
  const int coarse_step =
    std::max(1, static_cast<int>(std::ceil(std::sqrt(static_cast<double>(mw) * mh / 96.0))));

  auto sampleCore = [&](int step, size_t limit) {
    core_count = 0;
    for (int my = 0; my < mh && core_count < limit; my += step) {
      const int py = component_origin.y + my;
      if (py < 0 || py >= rows) continue;
      const uint8_t * mrow = armor.component_mask.ptr<uint8_t>(my);
      const uint8_t * irow = input.ptr<uint8_t>(py);
      for (int mx = 0; mx < mw && core_count < limit; mx += step) {
        if (!mrow[mx]) continue;
        const int px = component_origin.x + mx;
        if (px < 0 || px >= cols) continue;
        const uint8_t * p = irow + 3 * px;
        const int sel = p[selected];
        const int other = std::max(p[1], p[opposite]);
        core_diffs[core_count] = sel - other;
        core_vs[core_count] = std::max({p[0], p[1], p[2]});
        ++core_count;
      }
    }
  };

  sampleCore(coarse_step, kMaxCoreSamples);
  if (coarse_step > 1 && core_count < 12U) {
    sampleCore(1, 64U);
  }
  if (core_count == 0U) {
    return false;
  }

  const size_t p75_idx = std::min(core_count - 1U, (core_count * 3U) / 4U);
  std::nth_element(
    core_diffs.begin(), core_diffs.begin() + p75_idx, core_diffs.begin() + core_count);
  const int core_diff_p75 = core_diffs[p75_idx];
  if (core_diff_p75 < digit_params.led_core_diff_p75_min) {
    return false;
  }

  if (digit_params.led_border_v_median_max >= 255 && digit_params.led_min_contrast <= 0) {
    return true;
  }

  std::nth_element(core_vs.begin(), core_vs.begin() + p75_idx, core_vs.begin() + core_count);
  const int core_v_p75 = core_vs[p75_idx];

  // 2) 沿 160x160mm 黑色面板的左右安全区稀疏采样（24点），排除亮屏/白墙/大面积同色反光。
  const auto & bl = armor.corners[0];
  const auto & tl = armor.corners[1];
  const auto & tr = armor.corners[2];
  const auto & br = armor.corners[3];
  for (const auto & pt : armor.corners) {
    if (!std::isfinite(pt.x) || !std::isfinite(pt.y)) {
      return true;
    }
  }
  const double width_px = 0.5 * (cv::norm(tr - tl) + cv::norm(br - bl));
  const double height_px = 0.5 * (cv::norm(bl - tl) + cv::norm(br - tr));
  if (!std::isfinite(width_px) || !std::isfinite(height_px) || width_px < 4.0 || height_px < 4.0) {
    return true;
  }

  // 与 armor_detector_params.yaml 中 160x160mm 实体面板左右黑底边距严格对齐。
  double left_margin_ratio = 38.0 / 72.0;
  double right_margin_ratio = 50.0 / 72.0;
  if (armor.number == "1") {
    left_margin_ratio = 37.9 / 52.1;
    right_margin_ratio = 70.0 / 52.1;
  } else if (armor.number == "7") {
    left_margin_ratio = 30.0 / 92.0;
    right_margin_ratio = 38.0 / 92.0;
  }

  const double left_outer = 0.76 * left_margin_ratio;
  const double right_outer = 0.76 * right_margin_ratio;
  const bool sample_left = left_outer * width_px >= 3.5;
  const bool sample_right = right_outer * width_px >= 3.5;
  if (!sample_left && !sample_right) {
    return true;
  }
  const double left_inner =
    std::min(left_outer, std::max(0.42 * left_margin_ratio, 3.0 / width_px));
  const double right_inner =
    std::min(right_outer, std::max(0.42 * right_margin_ratio, 3.0 / width_px));

  constexpr std::array<float, 6> kVCoords = {0.12f, 0.27f, 0.42f, 0.58f, 0.73f, 0.88f};
  std::array<float, 4> u_coords{};
  size_t u_count = 0;
  if (sample_left) {
    u_coords[u_count++] = static_cast<float>(-left_outer);
    u_coords[u_count++] = static_cast<float>(-left_inner);
  }
  if (sample_right) {
    u_coords[u_count++] = static_cast<float>(1.0 + right_inner);
    u_coords[u_count++] = static_cast<float>(1.0 + right_outer);
  }

  std::array<int, 24> border_vs{};
  size_t border_count = 0;
  for (const float v : kVCoords) {
    const cv::Point2f left_edge = (1.0f - v) * tl + v * bl;
    const cv::Point2f right_edge = (1.0f - v) * tr + v * br;
    const cv::Point2f span = right_edge - left_edge;
    for (size_t ui = 0; ui < u_count; ++ui) {
      const cv::Point2f pt = left_edge + u_coords[ui] * span;
      const int px = static_cast<int>(std::lround(pt.x));
      const int py = static_cast<int>(std::lround(pt.y));
      if (px < 0 || px >= cols || py < 0 || py >= rows) continue;
      const uint8_t * p = input.ptr<uint8_t>(py) + 3 * px;
      border_vs[border_count++] = std::max({p[0], p[1], p[2]});
    }
  }

  if (border_count < 6U) {
    return true;
  }
  const size_t median_idx = border_count / 2U;
  std::nth_element(
    border_vs.begin(), border_vs.begin() + median_idx, border_vs.begin() + border_count);
  const int border_v_median = border_vs[median_idx];

  if (border_v_median > digit_params.led_border_v_median_max) {
    return false;
  }
  if (core_v_p75 - border_v_median < digit_params.led_min_contrast) {
    return false;
  }
  return true;
}

cv::Mat Detector::preprocessImage(const cv::Mat & input) const
{
  cv::Rect active_roi;
  return preprocessImageWithBounds(input, active_roi);
}

cv::Mat Detector::preprocessImageWithBounds(const cv::Mat & input, cv::Rect & active_roi) const
{
  active_roi = {};
  if (input.empty() || input.type() != CV_8UC3) return {};
  if (digit_params.foreground_mode == "white") {
    cv::Mat hsv, mask;
    cv::cvtColor(input, hsv, cv::COLOR_RGB2HSV);
    cv::inRange(
      hsv, cv::Scalar(0, 0, digit_params.value_min),
      cv::Scalar(179, digit_params.saturation_max, 255), mask);
    static const cv::Mat white_close_kernel = cv::Mat::ones(3, 3, CV_8U);
    cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, white_close_kernel);
    active_roi = cv::Rect(0, 0, input.cols, input.rows);
    return mask;
  }

  // 单遍融合扫描：直接在 RGB 行指针上完成通道差 + 亮度门限 + 紧致前景 ROI 统计，
  // 避免 7 次全图临时 Mat 分配与遍历；空帧直接秒退。
  const int rows = input.rows, cols = input.cols;
  const int selected = detect_color == EnemyColor::RED ? 0 : 2;
  const int opposite = selected == 0 ? 2 : 0;
  const int value_min = digit_params.value_min;
  const int diff_min = digit_params.color_difference_min;

  cv::Mat mask(rows, cols, CV_8UC1);
  int min_x = cols, max_x = -1, min_y = rows, max_y = -1;
  int global_peak = 0;

  for (int y = 0; y < rows; ++y) {
    const uint8_t * src = input.ptr<uint8_t>(y);
    uint8_t * dst = mask.ptr<uint8_t>(y);
    int row_min_x = cols, row_max_x = -1;
    int row_peak = 0;
    for (int x = 0; x < cols; ++x) {
      const uint8_t sel = src[3 * x + selected];
      if (sel >= value_min) {
        const uint8_t other = std::max(src[3 * x + 1], src[3 * x + opposite]);
        if (static_cast<int>(sel) - static_cast<int>(other) > diff_min) {
          dst[x] = 255;
          if (x < row_min_x) row_min_x = x;
          row_max_x = x;
          if (sel > row_peak) row_peak = sel;
          continue;
        }
      }
      dst[x] = 0;
    }
    if (row_max_x >= 0) {
      if (y < min_y) min_y = y;
      max_y = y;
      if (row_min_x < min_x) min_x = row_min_x;
      if (row_max_x > max_x) max_x = row_max_x;
      if (row_peak > global_peak) global_peak = row_peak;
    }
  }

  if (max_x < 0 || global_peak < value_min) {
    return mask;
  }

  const int kernel_size = digit_params.color_close_kernel;
  const int pad = std::max(kernel_size / 2 + 4, 8);
  const int roi_x0 = std::max(0, min_x - pad);
  const int roi_y0 = std::max(0, min_y - pad);
  const int roi_x1 = std::min(cols, max_x + 1 + pad);
  const int roi_y1 = std::min(rows, max_y + 1 + pad);
  active_roi = cv::Rect(roi_x0, roi_y0, roi_x1 - roi_x0, roi_y1 - roi_y0);

  cv::Mat mask_roi = mask(active_roi);
  if (digit_params.color_seed_ratio > 0) {
    const int rw = active_roi.width, rh = active_roi.height;
    cv::Mat cores(rh, rw, CV_8UC1, cv::Scalar(0));
    if (digit_params.local_seed_enabled) {
      // 8x8 局部最大池化 + 邻域膨胀：既抑制单块板自身泛光，又避免远处强光吞掉较暗目标。
      constexpr int kCell = 8;
      const int gw = (rw + kCell - 1) / kCell;
      const int gh = (rh + kCell - 1) / kCell;
      cv::Mat grid(gh, gw, CV_8UC1, cv::Scalar(0));
      for (int y = 0; y < rh; ++y) {
        const uint8_t * src = input.ptr<uint8_t>(roi_y0 + y) + 3 * roi_x0;
        const uint8_t * mrow = mask_roi.ptr<uint8_t>(y);
        uint8_t * grow = grid.ptr<uint8_t>(y / kCell);
        for (int x = 0; x < rw; ++x) {
          if (!mrow[x]) continue;
          const uint8_t sel = src[3 * x + selected];
          uint8_t & cell = grow[x / kCell];
          if (sel > cell) cell = sel;
        }
      }
      const int radius_cells = std::max(1, (digit_params.local_seed_radius_px + kCell - 1) / kCell);
      const int dilate_size = 2 * radius_cells + 1;
      cv::Mat local_peaks;
      cv::dilate(
        grid, local_peaks, cv::getStructuringElement(cv::MORPH_RECT, {dilate_size, dilate_size}));
      for (int y = 0; y < rh; ++y) {
        const uint8_t * src = input.ptr<uint8_t>(roi_y0 + y) + 3 * roi_x0;
        const uint8_t * mrow = mask_roi.ptr<uint8_t>(y);
        const uint8_t * prow = local_peaks.ptr<uint8_t>(y / kCell);
        uint8_t * crow = cores.ptr<uint8_t>(y);
        for (int x = 0; x < rw; ++x) {
          if (!mrow[x]) continue;
          const int local_peak = prow[x / kCell];
          const int seed_threshold = std::max(
            value_min, static_cast<int>(std::ceil(local_peak * digit_params.color_seed_ratio)));
          if (src[3 * x + selected] >= seed_threshold) crow[x] = 255;
        }
      }
    } else {
      const int seed_threshold = std::max(
        value_min, static_cast<int>(std::ceil(global_peak * digit_params.color_seed_ratio)));
      for (int y = 0; y < rh; ++y) {
        const uint8_t * src = input.ptr<uint8_t>(roi_y0 + y) + 3 * roi_x0;
        const uint8_t * mrow = mask_roi.ptr<uint8_t>(y);
        uint8_t * crow = cores.ptr<uint8_t>(y);
        for (int x = 0; x < rw; ++x) {
          if (mrow[x] && src[3 * x + selected] >= seed_threshold) crow[x] = 255;
        }
      }
    }

    // 仅保留距亮核 2px 内的颜色支撑区，抑制面板泛光，再做 3x3 中值去孤立噪点。
    static const cv::Mat support_kernel = cv::Mat::ones(5, 5, CV_8U);
    cv::Mat support;
    cv::dilate(cores, support, support_kernel);
    cv::bitwise_and(mask_roi, support, mask_roi);
    cv::medianBlur(mask_roi, mask_roi, 3);
  }

  if (kernel_size > 1) {
    // 椭圆核在各倾角下闭运算半径一致，消除方形核在倾斜数字上的斜向连接抖动。
    const cv::Mat close_kernel =
      cv::getStructuringElement(cv::MORPH_ELLIPSE, {kernel_size, kernel_size});
    cv::morphologyEx(mask_roi, mask_roi, cv::MORPH_CLOSE, close_kernel);
  }
  return mask;
}
std::vector<Armor> Detector::detect(
  const cv::Mat & input, const cv::Rect & search_region, const std::vector<Armor> & predictions)
{
  armors_.clear();
  rm_interfaces::msg::DebugArmors fresh_debug;
  fresh_debug.data = std::move(debug_armors.data);
  fresh_debug.data.clear();
  debug_armors = std::move(fresh_debug);
  binary_img.release();
  if (input.empty() || input.type() != CV_8UC3) return armors_;
  const cv::Rect full_frame(0, 0, input.cols, input.rows);
  const auto region = search_region.empty() ? full_frame : (search_region & full_frame);
  if (region.empty()) return armors_;
  cv::Rect active_roi;
  const auto mask = preprocessImageWithBounds(input(region), active_roi);
  if (mask.empty()) return armors_;
  if (region == full_frame) {
    binary_img = mask;
  } else {
    binary_img = cv::Mat::zeros(input.size(), CV_8UC1);
    mask.copyTo(binary_img(region));
  }
  if (active_roi.empty()) return armors_;
  cv::Mat labels, stats, centers;
  const int count = cv::connectedComponentsWithStats(mask(active_roi), labels, stats, centers);
  debug_armors.foreground_components = count - 1;
  std::vector<int> candidates;
  std::vector<int> satellites;
  const int sat_min_area = std::max(12, digit_params.min_area / 12);
  for (int i = 1; i < count; ++i) {
    const int x = stats.at<int>(i, 0), y = stats.at<int>(i, 1);
    const int gx = x + active_roi.x, gy = y + active_roi.y;
    const int w = stats.at<int>(i, 2), h = stats.at<int>(i, 3), area = stats.at<int>(i, 4);
    const bool inside_border = gx > 0 && gy > 0 && gx + w < region.width && gy + h < region.height;
    if (
      inside_border && area >= sat_min_area &&
      area <= input.total() * digit_params.max_area_fraction && std::min(w, h) >= 2)
      satellites.push_back(i);
    if (area < digit_params.min_area) {
      ++debug_armors.rejected_small_area;
      continue;
    }
    if (area > input.total() * digit_params.max_area_fraction) {
      ++debug_armors.rejected_large_area;
      continue;
    }
    if (std::min(w, h) < digit_params.min_side) {
      ++debug_armors.rejected_short_side;
      continue;
    }
    if (!inside_border) {
      ++debug_armors.rejected_boundary;
      continue;
    }
    if (
      std::max(static_cast<double>(w) / h, static_cast<double>(h) / w) >
      digit_params.max_aspect_ratio) {
      ++debug_armors.rejected_axis_aspect;
      continue;
    }
    candidates.push_back(i);
  }
  std::sort(candidates.begin(), candidates.end(), [&](int a, int b) {
    return stats.at<int>(a, 4) > stats.at<int>(b, 4);
  });
  if (candidates.size() > static_cast<size_t>(digit_params.max_candidates)) {
    debug_armors.rejected_candidate_limit = candidates.size() - digit_params.max_candidates;
    candidates.resize(digit_params.max_candidates);
  }
  if (satellites.size() > 64U) {
    std::partial_sort(
      satellites.begin(), satellites.begin() + 64, satellites.end(),
      [&](int a, int b) { return stats.at<int>(a, 4) > stats.at<int>(b, 4); });
    satellites.resize(64U);
  }
  // Everything in these vectors belongs to this input image. The classifier
  // flushes bounded chunks synchronously, including the final one/two entries.
  const bool effective_upright = classifier_upright_only && digit_params.gravity_aligned_box;
  if (classifier) classifier->upright_only = effective_upright;
  const auto [min_allowed_aspect, max_allowed_aspect] = digit_params.allowedAspectBounds();
  struct CandidateMeta
  {
    int primary_label = -1;
    bool is_merged = false;
    std::vector<int> member_labels;
  };
  std::vector<Armor> prepared;
  std::vector<cv::Point> origins;
  std::vector<cv::Size2f> box_sizes;
  std::vector<int> areas;
  std::vector<CandidateMeta> metas;
  prepared.reserve(candidates.size());
  origins.reserve(candidates.size());
  box_sizes.reserve(candidates.size());
  areas.reserve(candidates.size());
  metas.reserve(candidates.size());

  auto passesPreFilter =
    [&](const Armor & armor, const cv::Size2f & box_size, int area, bool record_debug) {
      if (template_matcher) return true;
      const double box_area =
        static_cast<double>(box_size.width) * static_cast<double>(box_size.height);
      const double fill_ratio = box_area >= 1.0 ? static_cast<double>(area) / box_area : 0.0;
      if (
        box_area >= 1.0 &&
        (fill_ratio < digit_params.min_fill_ratio || fill_ratio > digit_params.max_fill_ratio)) {
        if (record_debug) {
          using Reason = rm_interfaces::msg::DebugArmor;
          rm_interfaces::msg::DebugArmor debug;
          debug.center_x = static_cast<int>(armor.center.x);
          debug.type = armorTypeToString(armor.type);
          debug.number = "negative";
          debug.confidence = 0.0f;
          debug.area = area;
          debug.fill_ratio = fill_ratio;
          debug.rejection_reason = fill_ratio < digit_params.min_fill_ratio
                                     ? Reason::FILL_TOO_SMALL
                                     : Reason::FILL_TOO_LARGE;
          debug.accepted = false;
          debug_armors.data.push_back(std::move(debug));
        }
        return false;
      }
      if (effective_upright && box_size.height >= 1.0f) {
        const double aspect =
          static_cast<double>(box_size.width) / static_cast<double>(box_size.height);
        if (aspect < min_allowed_aspect - 1e-4 || aspect > max_allowed_aspect + 1e-4) {
          if (record_debug) {
            using Reason = rm_interfaces::msg::DebugArmor;
            rm_interfaces::msg::DebugArmor debug;
            debug.center_x = static_cast<int>(armor.center.x);
            debug.type = armorTypeToString(armor.type);
            debug.number = "negative";
            debug.confidence = 0.0f;
            debug.area = area;
            debug.aspect_ratio = aspect;
            debug.fill_ratio = fill_ratio;
            debug.rejection_reason =
              aspect < min_allowed_aspect ? Reason::ASPECT_TOO_SMALL : Reason::ASPECT_TOO_LARGE;
            debug.accepted = false;
            debug_armors.data.push_back(std::move(debug));
          }
          return false;
        }
      }
      return true;
    };

  for (size_t candidate_idx = 0; candidate_idx < candidates.size(); ++candidate_idx) {
    const int i = candidates[candidate_idx];
    const cv::Rect roi(
      stats.at<int>(i, 0), stats.at<int>(i, 1), stats.at<int>(i, 2), stats.at<int>(i, 3));
    const int area = stats.at<int>(i, 4);

    // 针对 LED 点阵屏俯仰时细横弧断裂（如 3 裂成右主干 + 左上/左下圆头）：
    // 仅对面积前 8 大候选检测邻域内小尺寸卫星碎片并尝试重组完整数字；与原单连通域同批送 LeNet，
    // 合并体通过则优先采用完整框，失败则自动无缝回退原单连通域，干净帧零额外开销。
    bool has_merged_candidate = false;
    if (!template_matcher && candidate_idx < 8U && satellites.size() > 1U) {
      cv::Rect group_rect = roi;
      int group_area = area;
      std::vector<int> group_labels{i};
      const int anchor_span = std::max(roi.width, roi.height);
      for (int pass = 0; pass < 2 && group_labels.size() < 4U; ++pass) {
        const size_t before_size = group_labels.size();
        for (const int sat : satellites) {
          if (group_labels.size() >= 4U) break;
          if (std::find(group_labels.begin(), group_labels.end(), sat) != group_labels.end())
            continue;
          const int sat_w = stats.at<int>(sat, 2);
          const int sat_h = stats.at<int>(sat, 3);
          const int sat_area = stats.at<int>(sat, 4);
          // 严格限制为小卫星碎片，确保相邻另一块等高完整装甲板绝不被误合并。
          if (
            sat_area > static_cast<int>(area * 0.55) ||
            std::max(sat_w, sat_h) > static_cast<int>(anchor_span * 0.65))
            continue;
          const cv::Rect sat_rect(stats.at<int>(sat, 0), stats.at<int>(sat, 1), sat_w, sat_h);
          const int dx =
            std::max({0, sat_rect.x - group_rect.br().x, group_rect.x - sat_rect.br().x});
          const int dy =
            std::max({0, sat_rect.y - group_rect.br().y, group_rect.y - sat_rect.br().y});
          const int span = std::max(group_rect.width, group_rect.height);
          const double max_gap = std::clamp(span * 0.38, 8.0, 42.0);
          const double max_y_gap = std::clamp(span * 0.28, 6.0, 32.0);
          if (
            std::hypot(static_cast<double>(dx), static_cast<double>(dy)) > max_gap ||
            dy > max_y_gap)
            continue;
          const cv::Rect combined = group_rect | sat_rect;
          if (
            combined.width > 512 || combined.height > 512 ||
            group_area + sat_area > input.total() * digit_params.max_area_fraction ||
            std::max(
              static_cast<double>(combined.width) / combined.height,
              static_cast<double>(combined.height) / combined.width) >
              digit_params.max_aspect_ratio)
            continue;
          group_rect = combined;
          group_area += sat_area;
          group_labels.push_back(sat);
        }
        if (group_labels.size() == before_size) break;
      }
      if (group_labels.size() >= 2U) {
        Armor merged;
        merged.component_mask = cv::Mat::zeros(group_rect.size(), CV_8UC1);
        const cv::Mat label_patch = labels(group_rect);
        for (const int member : group_labels) {
          cv::Mat part;
          cv::compare(label_patch, member, part, cv::CMP_EQ);
          cv::bitwise_or(merged.component_mask, part, merged.component_mask);
        }
        const auto merged_origin = group_rect.tl() + active_roi.tl() + region.tl();
        std::vector<std::vector<cv::Point>> merged_contours;
        cv::findContours(
          merged.component_mask, merged_contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE,
          merged_origin);
        std::vector<cv::Point> merged_pixels;
        for (const auto & contour : merged_contours)
          merged_pixels.insert(merged_pixels.end(), contour.begin(), contour.end());
        if (merged_pixels.size() >= 4U) {
          const cv::Size2f merged_size = assignBoxCorners(merged, merged_pixels);
          if (passesPreFilter(merged, merged_size, group_area, false)) {
            prepared.push_back(std::move(merged));
            origins.push_back(merged_origin);
            box_sizes.push_back(merged_size);
            areas.push_back(group_area);
            metas.push_back({i, true, std::move(group_labels)});
            has_merged_candidate = true;
          }
        }
      }
    }

    Armor armor;
    cv::compare(labels(roi), i, armor.component_mask, cv::CMP_EQ);
    const auto origin = roi.tl() + active_roi.tl() + region.tl();
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(
      armor.component_mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE, origin);
    std::vector<cv::Point> pixels;
    for (const auto & contour : contours)
      pixels.insert(pixels.end(), contour.begin(), contour.end());
    if (pixels.size() < 4) {
      if (!has_merged_candidate) ++debug_armors.rejected_invalid_contour;
      continue;
    }
    const cv::Size2f box_size = assignBoxCorners(armor, pixels);
    // 前置无损几何预筛：fill_ratio 与 90 度朝向无关，在非模板模式下直接拦掉实心光斑和细长反光；
    // 当重力正立分类生效时，物理宽高比也已唯一确定，超出允许数字并集范围的杂光直接跳过 LeNet。
    if (!passesPreFilter(armor, box_size, area, !has_merged_candidate)) continue;
    prepared.push_back(std::move(armor));
    origins.push_back(origin);
    box_sizes.push_back(box_size);
    areas.push_back(area);
    metas.push_back({i, false, {i}});
  }
  if (classifier) classifier->classifyBatch(prepared, origins);
  int registrations = 0;
  std::vector<int> consumed_labels;
  auto processPreparedEntry = [&](size_t index) {
    const auto & meta = metas[index];
    if (
      !meta.is_merged &&
      std::find(consumed_labels.begin(), consumed_labels.end(), meta.primary_label) !=
        consumed_labels.end())
      return;
    if (
      meta.is_merged &&
      std::any_of(meta.member_labels.begin(), meta.member_labels.end(), [&](int lbl) {
        return std::find(consumed_labels.begin(), consumed_labels.end(), lbl) !=
               consumed_labels.end();
      }))
      return;
    auto & armor = prepared[index];
    const auto & box_size = box_sizes[index];
    const auto origin = origins[index];
    if (classifier) {
      // Deskew classification already maps semantic corners to original pixels.
      if (!classifier->deskew_enabled) {
        const int shift = (armor.quarter_turns_ccw % 4 + 4) % 4;
        if (shift != 0)
          std::rotate(armor.corners.begin(), armor.corners.begin() + shift, armor.corners.end());
      }
    }
    using Reason = rm_interfaces::msg::DebugArmor;
    auto evaluation = digit_params.evaluateCandidate(armor, areas[index]);
    uint8_t rejection = evaluation.rejection_reason;
    const bool classified = classifier && armor.number != "negative" && armor.number != "base" &&
                            std::isfinite(armor.confidence) &&
                            armor.confidence >= classifier->threshold;
    if (classified) ++debug_armors.classified_candidates;
    if (!classifier)
      rejection = Reason::NO_CLASSIFIER;
    else if (armor.number == "negative" || armor.number == "base")
      rejection = Reason::CLASSIFIER_REJECTED;
    else if (!classified)
      rejection = Reason::LOW_CONFIDENCE;
    else if (rejection == Reason::ACCEPTED && !passesLedPhysicalCheck(input, armor, origin))
      rejection = Reason::CLASSIFIER_REJECTED;
    if (!template_matcher) armor.pose_points_valid = rejection == Reason::ACCEPTED;
    if (
      template_matcher && rejection == Reason::ACCEPTED && armor.number == template_number &&
      registrations < registration_max_candidates) {
      ++registrations;
      std::optional<GlyphMatch> match;
      // A nearby track supplies semantic point identity, never a stale observation.
      const Armor * nearest = nullptr;
      double nearest_distance = std::numeric_limits<double>::infinity();
      const double diagonal =
        std::max(1.0, std::hypot(static_cast<double>(box_size.width), box_size.height));
      for (const auto & prediction : predictions) {
        const auto distance = cv::norm(prediction.center - armor.center) / diagonal;
        if (
          prediction.number == template_number && distance < 0.75 && distance < nearest_distance) {
          nearest = &prediction;
          nearest_distance = distance;
        }
      }
      if (nearest) match = template_matcher->match(armor.component_mask, origin, nearest->corners);
      // Each seed keeps the reference's BL/TL/TR/BR labels. Matching decides
      // which whole-glyph orientation is supported; output points are never sorted.
      for (int shift = 0; !match && shift < 4; ++shift) {
        SemanticQuad seed;
        for (int point = 0; point < 4; ++point) seed[point] = armor.corners[(point + shift) % 4];
        match = template_matcher->match(armor.component_mask, origin, seed);
      }
      if (match) {
        armor.corners = match->corners_original;
        armor.center = match->center_original;
        armor.pose_points_valid = true;
        armor.registration_iou = match->iou;
        armor.registration_contour_error_px = match->contour_p90_px;
        const auto upward = armor.corners[1] - armor.corners[0];
        const int turns =
          static_cast<int>(std::lround((std::atan2(upward.y, upward.x) + CV_PI / 2) / (CV_PI / 2)));
        armor.quarter_turns_ccw = (turns % 4 + 4) % 4;
        // Registration changed the quad; only this optional route needs a new
        // geometric evaluation, still reusing the label's cached pixel count.
        evaluation = digit_params.evaluateCandidate(armor, areas[index]);
        rejection = evaluation.rejection_reason;
      }
    }
    if (template_matcher && rejection == Reason::ACCEPTED && !armor.pose_points_valid)
      rejection = Reason::REGISTRATION_FAILED;
    const bool accepted = rejection == Reason::ACCEPTED;
    // 合并候选未通过时静默回退到原单连通域，避免向 debug 注入冗余拒绝项。
    if (meta.is_merged && !accepted) return;
    rm_interfaces::msg::DebugArmor debug;
    debug.center_x = static_cast<int>(armor.center.x);
    debug.type = armorTypeToString(armor.type);
    debug.number = armor.number;
    debug.confidence = armor.confidence;
    debug.area = areas[index];
    debug.quarter_turns_ccw = armor.quarter_turns_ccw;
    debug.rejection_reason = rejection;
    debug.aspect_ratio = evaluation.aspect_ratio;
    debug.fill_ratio = evaluation.fill_ratio;
    debug.accepted = accepted;
    if (accepted) {
      ++debug_armors.filtered_candidates;
      consumed_labels.insert(
        consumed_labels.end(), meta.member_labels.begin(), meta.member_labels.end());
      armors_.push_back(std::move(armor));
    }
    debug_armors.data.push_back(std::move(debug));
  };
  // 优先结算卫星重组完整候选；通过后自动吞并其成员碎块，失败则由下一遍原单连通域接管。
  for (size_t index = 0; index < prepared.size(); ++index) {
    if (metas[index].is_merged) processPreparedEntry(index);
  }
  for (size_t index = 0; index < prepared.size(); ++index) {
    if (!metas[index].is_merged) processPreparedEntry(index);
  }
  if (angle_rescue_enabled && armors_.empty() && classifier && !template_matcher)
    rescueAngleCandidates(
      input, labels, stats, region.tl() + active_roi.tl(), active_roi.tl(), region.size(),
      input.total(), prepared, origins, areas);
  return armors_;
}
cv::Mat Detector::getAllNumbersImage() const
{
  const auto images = numberImages();
  if (images.empty()) return cv::Mat::zeros(28, 28, CV_8UC1);
  cv::Mat result;
  cv::vconcat(images, result);
  return result;
}
std::vector<cv::Mat> Detector::numberImages() const
{
  std::vector<cv::Mat> images;
  images.reserve(armors_.size());
  for (const auto & armor : armors_)
    if (!armor.number_img.empty()) images.push_back(armor.number_img);
  return images;
}
void Detector::drawResults(cv::Mat & image, const std::vector<Armor> & observations)
{
  for (const auto & armor : observations) {
    for (int i = 0; i < 4; ++i) {
      cv::line(image, armor.corners[i], armor.corners[(i + 1) % 4], {0, 255, 0}, 2);
      cv::circle(image, armor.corners[i], 4, {255, 160, 0}, -1);
      cv::putText(
        image, "P" + std::to_string(i), armor.corners[i] + cv::Point2f(5, -5),
        cv::FONT_HERSHEY_SIMPLEX, 0.5, {255, 200, 0}, 1);
    }
    cv::drawMarker(image, armor.center, {255, 255, 0}, cv::MARKER_CROSS, 16, 2);
    cv::putText(
      image, "digit " + armor.classfication_result, armor.center + cv::Point2f(-65, -25),
      cv::FONT_HERSHEY_SIMPLEX, 0.65, {0, 255, 0}, 2);
  }
}
}  // namespace fyt::auto_aim
