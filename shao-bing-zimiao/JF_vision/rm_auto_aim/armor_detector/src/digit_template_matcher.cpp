// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include "armor_detector/digit_template_matcher.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <numeric>
#include <opencv2/calib3d.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/video/tracking.hpp>
#include <stdexcept>
#include <utility>
#include <vector>

namespace fyt::auto_aim
{
namespace
{
constexpr double MAX_COORDINATE = 1000000.0;
bool finite(const cv::Point2f & p)
{
  return std::isfinite(p.x) && std::isfinite(p.y) && std::abs(p.x) < MAX_COORDINATE &&
         std::abs(p.y) < MAX_COORDINATE;
}
bool validQuad(const SemanticQuad & q, double min_edge = 3.0)
{
  if (!std::all_of(q.begin(), q.end(), finite)) return false;
  const std::vector<cv::Point2f> points(q.begin(), q.end());
  if (!cv::isContourConvex(points) || cv::contourArea(points, true) <= 4.0) return false;
  for (size_t i = 0; i < q.size(); ++i)
    if (cv::norm(q[i] - q[(i + 1) % q.size()]) < min_edge) return false;
  return true;
}
cv::Matx33d matrix(const cv::Mat & source)
{
  cv::Mat converted;
  source.convertTo(converted, CV_64F);
  cv::Matx33d result;
  for (int row = 0; row < 3; ++row)
    for (int col = 0; col < 3; ++col) result(row, col) = converted.at<double>(row, col);
  return result;
}
std::optional<cv::Point2f> transform(const cv::Matx33d & H, const cv::Point2f & p)
{
  const auto v = H * cv::Vec3d(p.x, p.y, 1);
  if (!std::isfinite(v[2]) || std::abs(v[2]) < 1e-8) return std::nullopt;
  const cv::Point2f result(static_cast<float>(v[0] / v[2]), static_cast<float>(v[1] / v[2]));
  return finite(result) ? std::optional<cv::Point2f>(result) : std::nullopt;
}
bool projectQuad(const cv::Matx33d & H, const SemanticQuad & source, SemanticQuad & output)
{
  double sign = 0;
  for (size_t i = 0; i < source.size(); ++i) {
    const double denominator = H(2, 0) * source[i].x + H(2, 1) * source[i].y + H(2, 2);
    if (!std::isfinite(denominator) || std::abs(denominator) < 1e-6) return false;
    if (i && sign * denominator <= 0) return false;
    sign = denominator;
    const auto point = transform(H, source[i]);
    if (!point) return false;
    output[i] = *point;
  }
  return validQuad(output);
}
cv::Point2f referenceCenter(const SemanticQuad & q)
{
  // Intersect the diagonals, rather than averaging a projective quadrilateral.
  const auto a = q[2] - q[0], b = q[3] - q[1], c = q[1] - q[0];
  const double denominator = a.x * b.y - a.y * b.x;
  const double t = (c.x * b.y - c.y * b.x) / denominator;
  return q[0] + static_cast<float>(t) * a;
}
std::vector<cv::Point2f> contourSamples(const cv::Mat & mask, size_t max_samples = 512)
{
  std::vector<std::vector<cv::Point>> contours;
  cv::findContours(mask, contours, cv::RETR_LIST, cv::CHAIN_APPROX_NONE);
  const size_t total = std::accumulate(
    contours.begin(), contours.end(), size_t{0},
    [](size_t sum, const auto & contour) { return sum + contour.size(); });
  const size_t stride = std::max<size_t>(1, (total + max_samples - 1) / max_samples);
  std::vector<cv::Point2f> points;
  size_t index = 0;
  for (const auto & contour : contours)
    for (const auto & p : contour)
      if (index++ % stride == 0) points.emplace_back(p);
  return points;
}
std::vector<double> nearestDistances(
  const std::vector<cv::Point2f> & from, const std::vector<cv::Point2f> & to)
{
  std::vector<double> distances;
  distances.reserve(from.size());
  for (const auto & p : from) {
    double nearest = std::numeric_limits<double>::infinity();
    for (const auto & q : to) {
      const auto d = p - q;
      nearest = std::min(nearest, static_cast<double>(d.dot(d)));
    }
    distances.push_back(std::sqrt(nearest));
  }
  return distances;
}
double percentile90(std::vector<double> values)
{
  const auto index = std::min(values.size() - 1, values.size() * 9 / 10);
  std::nth_element(values.begin(), values.begin() + index, values.end());
  return values[index];
}
}  // namespace

DigitTemplateMatcher::DigitTemplateMatcher(GlyphReference reference, MatcherOptions options)
: reference_(std::move(reference)), options_(options)
{
  const double probabilities[] = {
    options.min_ecc, options.min_iou, options.min_foreground_precision,
    options.min_foreground_recall, options.min_quadrant_support};
  for (const auto value : probabilities)
    if (!std::isfinite(value) || value <= 0 || value > 1)
      throw std::invalid_argument("Invalid template matching threshold");
  if (
    options.max_working_side < 64 || options.max_working_side > 192 || options.iterations < 1 ||
    options.iterations > 40 || !std::isfinite(options.max_contour_distance_fraction) ||
    options.max_contour_distance_fraction <= 0 || options.max_contour_distance_fraction > 0.1 ||
    reference_.mask.empty() || reference_.mask.type() != CV_8UC1 ||
    reference_.mask.total() > 8U * 1024 * 1024 || reference_.mask.cols > 8192 ||
    reference_.mask.rows > 8192 || !validQuad(reference_.reference_corners))
    throw std::invalid_argument("Invalid glyph reference or matcher options");
  if (std::any_of(
        reference_.reference_corners.begin(), reference_.reference_corners.end(),
        [&](const auto & point) {
          return point.x < 0 || point.y < 0 || point.x > reference_.mask.cols - 1 ||
                 point.y > reference_.mask.rows - 1;
        }))
    throw std::invalid_argument("Reference corners must lie in the reference mask");
  reference_.mask = reference_.mask.clone();
  cv::compare(reference_.mask, 0, reference_.mask, cv::CMP_GT);
  const auto area = cv::countNonZero(reference_.mask);
  if (!area || area == static_cast<int>(reference_.mask.total()))
    throw std::invalid_argument("Glyph reference must have foreground and background");
  cv::Mat outside = cv::Mat::zeros(reference_.mask.size(), CV_8UC1);
  std::vector<cv::Point> polygon;
  std::transform(
    reference_.reference_corners.begin(), reference_.reference_corners.end(),
    std::back_inserter(polygon),
    [](const auto & point) { return cv::Point(cvRound(point.x), cvRound(point.y)); });
  cv::fillConvexPoly(outside, polygon, 255);
  cv::bitwise_not(outside, outside);
  cv::bitwise_and(outside, reference_.mask, outside);
  if (cv::countNonZero(outside))
    throw std::invalid_argument("Reference corners must enclose the complete glyph");
  const int padding = cvRound(options.max_working_side * 0.12);
  const double scale = static_cast<double>(options.max_working_side - 2 * padding) /
                       std::max(reference_.mask.cols, reference_.mask.rows);
  reference_to_work_ = {
    scale, 0, static_cast<double>(padding), 0, scale, static_cast<double>(padding), 0, 0, 1};
  const cv::Size size(
    cvRound(reference_.mask.cols * scale) + 2 * padding,
    cvRound(reference_.mask.rows * scale) + 2 * padding);
  cv::warpPerspective(
    reference_.mask, template_image_, cv::Mat(reference_to_work_), size, cv::INTER_NEAREST);
  for (size_t i = 0; i < template_corners_.size(); ++i)
    template_corners_[i] = *transform(reference_to_work_, reference_.reference_corners[i]);
  // Keep finer reference boundary evidence than the ECC raster, with a fixed allocation cap.
  const double boundary_scale =
    std::min(1.0, 512.0 / std::max(reference_.mask.cols, reference_.mask.rows));
  cv::Mat boundary_image;
  cv::resize(
    reference_.mask, boundary_image, {}, boundary_scale, boundary_scale, cv::INTER_NEAREST);
  reference_boundary_ = contourSamples(boundary_image, 2048);
  const SemanticQuad unit_corners{{{0, 1}, {0, 0}, {1, 0}, {1, 1}}};
  const auto to_unit =
    matrix(cv::getPerspectiveTransform(reference_.reference_corners.data(), unit_corners.data()));
  for (auto & point : reference_boundary_) {
    point *= static_cast<float>(1.0 / boundary_scale);
    reference_boundary_units_.push_back(*transform(to_unit, point));
  }
}
void DigitTemplateMatcher::setCameraModel(const cv::Mat & K, const cv::Mat & D, cv::Size size)
{
  if (
    K.rows != 3 || K.cols != 3 || K.channels() != 1 ||
    (K.depth() != CV_64F && K.depth() != CV_32F) || size.width <= 0 || size.height <= 0 ||
    size.width > 32768 || size.height > 32768 ||
    (!D.empty() &&
     (D.channels() != 1 || (D.depth() != CV_64F && D.depth() != CV_32F) ||
      (D.total() != 4 && D.total() != 5 && D.total() != 8 && D.total() != 12 && D.total() != 14))))
    throw std::invalid_argument("Invalid template matcher camera model");
  cv::Mat camera, distortion;
  K.convertTo(camera, CV_64F);
  if (!D.empty()) D.clone().reshape(1, 1).convertTo(distortion, CV_64F);
  if (
    !cv::checkRange(camera) || (!distortion.empty() && !cv::checkRange(distortion)) ||
    camera.at<double>(0, 0) <= 0 || camera.at<double>(1, 1) <= 0 ||
    std::abs(camera.at<double>(0, 1)) > 1e-9 || std::abs(camera.at<double>(1, 0)) > 1e-9 ||
    std::abs(camera.at<double>(2, 0)) > 1e-9 || std::abs(camera.at<double>(2, 1)) > 1e-9 ||
    std::abs(camera.at<double>(2, 2) - 1) > 1e-9)
    throw std::invalid_argument("Invalid template matcher calibration values");
  camera_matrix_ = std::move(camera);
  distortion_ = std::move(distortion);
  original_size_ = size;
}
std::optional<GlyphMatch> DigitTemplateMatcher::match(
  const cv::Mat & component, cv::Point origin, const SemanticQuad & seed_original) const
{
  if (
    component.empty() || component.type() != CV_8UC1 || component.total() > 8U * 1024 * 1024 ||
    component.cols > 8192 || component.rows > 8192 || origin.x < 0 || origin.y < 0 ||
    origin.x > 100000 || origin.y > 100000 || !validQuad(seed_original))
    return std::nullopt;
  if (
    !camera_matrix_.empty() && (origin.x + component.cols > original_size_.width ||
                                origin.y + component.rows > original_size_.height))
    return std::nullopt;
  const int observed_area = cv::countNonZero(component);
  if (observed_area < 20 || observed_area == static_cast<int>(component.total()))
    return std::nullopt;
  try {
    const auto undistort = [&](const std::vector<cv::Point2f> & points) {
      std::vector<cv::Point2f> output = points;
      if (!camera_matrix_.empty())
        cv::undistortPoints(
          points, output, camera_matrix_, distortion_, cv::noArray(), camera_matrix_);
      return output;
    };
    const auto distort = [&](const std::vector<cv::Point2f> & points) {
      if (camera_matrix_.empty()) return points;
      std::vector<cv::Point3f> rays;
      rays.reserve(points.size());
      const double fx = camera_matrix_.at<double>(0, 0), fy = camera_matrix_.at<double>(1, 1);
      const double cx = camera_matrix_.at<double>(0, 2), cy = camera_matrix_.at<double>(1, 2);
      std::transform(points.begin(), points.end(), std::back_inserter(rays), [&](const auto & p) {
        return cv::Point3f(
          static_cast<float>((p.x - cx) / fx), static_cast<float>((p.y - cy) / fy), 1);
      });
      std::vector<cv::Point2f> output;
      cv::projectPoints(
        rays, cv::Vec3d::all(0), cv::Vec3d::all(0), camera_matrix_, distortion_, output);
      return output;
    };
    const auto seed_vector = undistort({seed_original.begin(), seed_original.end()});
    SemanticQuad seed;
    std::copy(seed_vector.begin(), seed_vector.end(), seed.begin());
    if (!validQuad(seed)) return std::nullopt;
    const cv::Matx33d seed_to_undistorted =
      matrix(cv::getPerspectiveTransform(template_corners_.data(), seed.data()));
    const auto undistorted_to_seed = seed_to_undistorted.inv(cv::DECOMP_SVD);
    // Include the entire source ROI, including negative space, in the checked patch.
    std::vector<cv::Point2f> boundary;
    for (int i = 0; i <= 8; ++i) {
      const float x = static_cast<float>(origin.x + (component.cols - 1) * i / 8.0);
      const float y = static_cast<float>(origin.y + (component.rows - 1) * i / 8.0);
      boundary.emplace_back(x, origin.y);
      boundary.emplace_back(x, origin.y + component.rows - 1);
      boundary.emplace_back(origin.x, y);
      boundary.emplace_back(origin.x + component.cols - 1, y);
    }
    float xmin = 0, ymin = 0;
    float xmax = template_image_.cols - 1, ymax = template_image_.rows - 1;
    for (const auto & p : undistort(boundary)) {
      const auto q = transform(undistorted_to_seed, p);
      if (!q) return std::nullopt;
      xmin = std::min(xmin, q->x);
      ymin = std::min(ymin, q->y);
      xmax = std::max(xmax, q->x);
      ymax = std::max(ymax, q->y);
    }
    xmin -= 3;
    ymin -= 3;
    xmax += 3;
    ymax += 3;
    if (xmax - xmin > 8 * options_.max_working_side || ymax - ymin > 8 * options_.max_working_side)
      return std::nullopt;
    const double scale = (options_.max_working_side - 1.0) / std::max(xmax - xmin, ymax - ymin);
    const cv::Matx33d seed_to_scene(scale, 0, -scale * xmin, 0, scale, -scale * ymin, 0, 0, 1);
    const cv::Matx33d scene_to_undistorted = seed_to_undistorted * seed_to_scene.inv();
    const cv::Size scene_size(
      std::max(8, cvRound((xmax - xmin) * scale) + 1),
      std::max(8, cvRound((ymax - ymin) * scale) + 1));
    std::vector<cv::Point2f> sample_points;
    sample_points.reserve(scene_size.area());
    for (int row = 0; row < scene_size.height; ++row)
      for (int col = 0; col < scene_size.width; ++col) {
        const auto p =
          transform(scene_to_undistorted, {static_cast<float>(col), static_cast<float>(row)});
        if (!p) return std::nullopt;
        sample_points.push_back(*p);
      }
    const auto raw_points = distort(sample_points);
    cv::Mat map_x(scene_size, CV_32F), map_y(scene_size, CV_32F);
    for (int row = 0; row < scene_size.height; ++row)
      for (int col = 0; col < scene_size.width; ++col) {
        const auto & p = raw_points[row * scene_size.width + col];
        if (!finite(p)) return std::nullopt;
        map_x.at<float>(row, col) = p.x - origin.x;
        map_y.at<float>(row, col) = p.y - origin.y;
      }
    cv::Mat scene;
    cv::remap(component, scene, map_x, map_y, cv::INTER_LINEAR, cv::BORDER_CONSTANT, 0);
    cv::Mat warp;
    cv::Mat(seed_to_scene).convertTo(warp, CV_32F);
    double ecc = 0;
    for (int level = 1; level >= 0; --level) {
      const double factor = level ? 0.5 : 1.0;
      const cv::Matx33d S(factor, 0, 0, 0, factor, 0, 0, 0, 1);
      cv::Mat level_warp;
      cv::Mat(S * matrix(warp) * S.inv()).convertTo(level_warp, CV_32F);
      cv::Mat template_level, scene_level;
      cv::resize(template_image_, template_level, {}, factor, factor, cv::INTER_AREA);
      cv::resize(scene, scene_level, {}, factor, factor, cv::INTER_AREA);
      const cv::TermCriteria criteria(
        cv::TermCriteria::COUNT | cv::TermCriteria::EPS, options_.iterations, 1e-4);
      if (level) {
        cv::Mat affine = level_warp.rowRange(0, 2).clone();
        cv::findTransformECC(
          template_level, scene_level, affine, cv::MOTION_AFFINE, criteria, cv::noArray(), 5);
        affine.copyTo(level_warp.rowRange(0, 2));
      }
      ecc = cv::findTransformECC(
        template_level, scene_level, level_warp, cv::MOTION_HOMOGRAPHY, criteria, cv::noArray(), 5);
      if (!std::isfinite(ecc) || !cv::checkRange(level_warp)) return std::nullopt;
      cv::Mat(S.inv() * matrix(level_warp) * S).convertTo(warp, CV_32F);
    }
    if (ecc < options_.min_ecc) return std::nullopt;
    const auto fitted = matrix(warp);
    SemanticQuad fitted_scene, fitted_undistorted;
    if (
      !projectQuad(fitted, template_corners_, fitted_scene) ||
      !projectQuad(scene_to_undistorted * fitted, template_corners_, fitted_undistorted))
      return std::nullopt;
    // Never improve overlap by letting the comparison canvas clip the template.
    if (std::any_of(fitted_scene.begin(), fitted_scene.end(), [&](const auto & p) {
          return p.x < 0 || p.y < 0 || p.x > scene_size.width - 1 || p.y > scene_size.height - 1;
        }))
      return std::nullopt;
    const double seed_area = cv::contourArea(std::vector<cv::Point2f>(seed.begin(), seed.end()));
    const double fitted_area = cv::contourArea(
      std::vector<cv::Point2f>(fitted_undistorted.begin(), fitted_undistorted.end()));
    if (fitted_area < 0.25 * seed_area || fitted_area > 4 * seed_area) return std::nullopt;
    const double diagonal = std::max(cv::norm(seed[0] - seed[2]), cv::norm(seed[1] - seed[3]));
    for (size_t i = 0; i < seed.size(); ++i)
      if (cv::norm(fitted_undistorted[i] - seed[i]) > 0.65 * diagonal) return std::nullopt;
    const auto reference_to_undistorted = scene_to_undistorted * fitted * reference_to_work_;
    std::vector<cv::Point2f> reference_boundary_undistorted;
    reference_boundary_undistorted.reserve(reference_boundary_.size());
    for (const auto & point : reference_boundary_) {
      const auto projected = transform(reference_to_undistorted, point);
      if (!projected) return std::nullopt;
      reference_boundary_undistorted.push_back(*projected);
    }
    // Check actual projected glyph support, not virtual rectangle corners. A synthetic
    // padded canvas must not make absent pixels outside the source ROI look observed.
    const auto reference_boundary_original = distort(reference_boundary_undistorted);
    if (std::any_of(
          reference_boundary_original.begin(), reference_boundary_original.end(),
          [&](const auto & point) {
            return !finite(point) || point.x < origin.x - 2.0 || point.y < origin.y - 2.0 ||
                   point.x > origin.x + component.cols - 1 + 2.0 ||
                   point.y > origin.y + component.rows - 1 + 2.0;
          }))
      return std::nullopt;
    cv::Mat predicted, observed, intersection, united;
    cv::warpPerspective(template_image_, predicted, warp, scene_size, cv::INTER_NEAREST);
    cv::threshold(scene, observed, 127, 255, cv::THRESH_BINARY);
    cv::bitwise_and(predicted, observed, intersection);
    cv::bitwise_or(predicted, observed, united);
    const double predicted_area = cv::countNonZero(predicted),
                 measured_area = cv::countNonZero(observed);
    if (predicted_area < 20 || measured_area < 20) return std::nullopt;
    const double overlap = cv::countNonZero(intersection);
    GlyphMatch result;
    result.ecc = ecc;
    result.iou = overlap / cv::countNonZero(united);
    result.foreground_precision = overlap / predicted_area;
    result.foreground_recall = overlap / measured_area;
    if (
      result.iou < options_.min_iou ||
      result.foreground_precision < options_.min_foreground_precision ||
      result.foreground_recall < options_.min_foreground_recall)
      return std::nullopt;
    const auto predicted_edges_scene = contourSamples(predicted);
    const auto observed_edges_scene = contourSamples(observed);
    std::vector<cv::Point2f> predicted_edges, observed_edges;
    for (const auto & p : predicted_edges_scene) {
      const auto q = transform(scene_to_undistorted, p);
      if (!q) return std::nullopt;
      predicted_edges.push_back(*q);
    }
    for (const auto & p : observed_edges_scene) {
      const auto q = transform(scene_to_undistorted, p);
      if (!q) return std::nullopt;
      observed_edges.push_back(*q);
    }
    if (predicted_edges.empty() || observed_edges.empty()) return std::nullopt;
    const auto forward = nearestDistances(predicted_edges, observed_edges);
    const auto backward = nearestDistances(observed_edges, predicted_edges);
    double short_edge = std::numeric_limits<double>::infinity();
    for (size_t i = 0; i < fitted_undistorted.size(); ++i)
      short_edge =
        std::min(short_edge, cv::norm(fitted_undistorted[i] - fitted_undistorted[(i + 1) % 4]));
    const double tolerance = std::max(2.0, options_.max_contour_distance_fraction * short_edge);
    result.contour_p90_px = std::max(percentile90(forward), percentile90(backward));
    if (result.contour_p90_px > tolerance) return std::nullopt;
    // Small missing extrema can affect less than 10% of the full contour while
    // moving a semantic corner substantially. Check each canonical extremity itself.
    const auto reference_distances =
      nearestDistances(reference_boundary_undistorted, observed_edges);
    std::array<std::vector<double>, 4> extremities;
    for (size_t i = 0; i < reference_distances.size(); ++i) {
      const auto & point = reference_boundary_units_[i];
      if (point.x < 0.1) extremities[0].push_back(reference_distances[i]);
      if (point.x > 0.9) extremities[1].push_back(reference_distances[i]);
      if (point.y < 0.1) extremities[2].push_back(reference_distances[i]);
      if (point.y > 0.9) extremities[3].push_back(reference_distances[i]);
    }
    if (std::any_of(extremities.begin(), extremities.end(), [&](const auto & distances) {
          return distances.size() >= 4 && percentile90(distances) > tolerance;
        }))
      return std::nullopt;
    const auto inverse_fit = fitted.inv(cv::DECOMP_SVD);
    const auto center = referenceCenter(template_corners_);
    std::array<int, 4> counts{}, supported{};
    for (size_t i = 0; i < predicted_edges_scene.size(); ++i) {
      const auto p = transform(inverse_fit, predicted_edges_scene[i]);
      if (!p) return std::nullopt;
      const int quadrant = (p->x >= center.x ? 1 : 0) + (p->y >= center.y ? 2 : 0);
      ++counts[quadrant];
      if (forward[i] <= tolerance) ++supported[quadrant];
    }
    for (size_t i = 0; i < counts.size(); ++i)
      if (counts[i] >= 4 && supported[i] < options_.min_quadrant_support * counts[i])
        return std::nullopt;
    const auto raw_corners = distort({fitted_undistorted.begin(), fitted_undistorted.end()});
    std::copy(raw_corners.begin(), raw_corners.end(), result.corners_original.begin());
    if (!validQuad(result.corners_original)) return std::nullopt;
    if (
      !camera_matrix_.empty() &&
      std::any_of(
        result.corners_original.begin(), result.corners_original.end(), [&](const auto & p) {
          return p.x < 0 || p.y < 0 || p.x >= original_size_.width || p.y >= original_size_.height;
        }))
      return std::nullopt;
    result.template_to_undistorted = reference_to_undistorted;
    const auto center_undistorted =
      transform(result.template_to_undistorted, referenceCenter(reference_.reference_corners));
    if (!center_undistorted) return std::nullopt;
    result.center_original = distort({*center_undistorted}).front();
    return finite(result.center_original) ? std::optional<GlyphMatch>(result) : std::nullopt;
  } catch (const cv::Exception &) {
    return std::nullopt;
  }
}
}  // namespace fyt::auto_aim
