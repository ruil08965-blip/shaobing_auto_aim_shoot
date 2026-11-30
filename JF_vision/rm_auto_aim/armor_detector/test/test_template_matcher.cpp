// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <limits>
#include <opencv2/calib3d.hpp>
#include <opencv2/imgproc.hpp>
#include <stdexcept>

#include "armor_detector/digit_template_matcher.hpp"

namespace fyt::auto_aim
{
namespace
{
GlyphReference reference()
{
  cv::Mat text = cv::Mat::zeros(180, 160, CV_8UC1);
  cv::putText(text, "3", {8, 145}, cv::FONT_HERSHEY_DUPLEX, 5, 255, 14);
  std::vector<cv::Point> foreground;
  cv::findNonZero(text, foreground);
  cv::Mat mask = cv::Mat::zeros(180, 120, CV_8UC1);
  cv::resize(
    text(cv::boundingRect(foreground)), mask(cv::Rect(10, 10, 100, 160)), {100, 160}, 0, 0,
    cv::INTER_NEAREST);
  return {mask, {{{10, 169}, {10, 10}, {109, 10}, {109, 169}}}};
}

struct Scene
{
  cv::Mat component;
  cv::Point origin;
};

Scene render(const GlyphReference & glyph, const SemanticQuad & truth, cv::Size size = {500, 440})
{
  const auto H = cv::getPerspectiveTransform(glyph.reference_corners.data(), truth.data());
  cv::Mat image;
  cv::warpPerspective(glyph.mask, image, H, size, cv::INTER_NEAREST);
  std::vector<cv::Point> foreground;
  cv::findNonZero(image, foreground);
  const auto bounds = cv::boundingRect(foreground);
  return {image(bounds).clone(), bounds.tl()};
}

std::vector<cv::Point2f> distort(
  const std::vector<cv::Point2f> & undistorted, const cv::Mat & K, const cv::Mat & D)
{
  std::vector<cv::Point3f> rays;
  std::transform(
    undistorted.begin(), undistorted.end(), std::back_inserter(rays), [&](const auto & p) {
      return cv::Point3f(
        (p.x - K.at<double>(0, 2)) / K.at<double>(0, 0),
        (p.y - K.at<double>(1, 2)) / K.at<double>(1, 1), 1);
    });
  std::vector<cv::Point2f> result;
  cv::projectPoints(rays, cv::Vec3d::all(0), cv::Vec3d::all(0), K, D, result);
  return result;
}

TEST(DigitTemplateMatcher, RecoversPerspectiveCornersInFixedTargetOrder)
{
  const auto glyph = reference();
  const SemanticQuad truth{{{102, 324}, {140, 81}, {293, 113}, {337, 289}}};
  const auto scene = render(glyph, truth);
  // A bounding parallelogram is deliberately only an approximate initializer.
  const SemanticQuad initial{{{98, 325}, {110, 83}, {321, 94}, {333, 336}}};
  DigitTemplateMatcher matcher(glyph);
  const auto result = matcher.match(scene.component, scene.origin, initial);
  ASSERT_TRUE(result.has_value());
  for (size_t i = 0; i < truth.size(); ++i)
    EXPECT_LT(cv::norm(result->corners_original[i] - truth[i]), 2.0) << "corner " << i;
  EXPECT_GT(result->iou, 0.90);
  const auto H = cv::getPerspectiveTransform(glyph.reference_corners.data(), truth.data());
  std::vector<cv::Point2f> expected_center;
  cv::perspectiveTransform(std::vector<cv::Point2f>{{59.5f, 89.5f}}, expected_center, H);
  EXPECT_LT(cv::norm(result->center_original - expected_center.front()), 1.5);
}

TEST(DigitTemplateMatcher, QuarterTurnsNeverReorderByScreenPosition)
{
  const auto glyph = reference();
  const std::vector<SemanticQuad> cases{
    {{{146, 72}, {389, 110}, {357, 263}, {181, 307}}},
    {{{398, 116}, {360, 359}, {207, 327}, {163, 151}}},
    {{{354, 368}, {111, 330}, {143, 177}, {319, 133}}},
    {{{337, 333}, {97, 282}, {141, 113}, {316, 73}}}};
  DigitTemplateMatcher matcher(glyph);
  for (size_t index = 0; index < cases.size(); ++index) {
    SCOPED_TRACE(index);
    const auto & truth = cases[index];
    auto initial = truth;
    initial[0] += cv::Point2f(3, -4);
    initial[2] += cv::Point2f(-4, 3);
    const auto scene = render(glyph, truth);
    const auto result = matcher.match(scene.component, scene.origin, initial);
    ASSERT_TRUE(result);
    for (size_t i = 0; i < truth.size(); ++i)
      EXPECT_LT(cv::norm(result->corners_original[i] - truth[i]), 2.0) << i;
  }
}

TEST(DigitTemplateMatcher, RejectsMirrorsWrongShapesAndHeavyOcclusionWithLowEccGate)
{
  const auto glyph = reference();
  const SemanticQuad truth{{{102, 324}, {140, 81}, {293, 113}, {337, 289}}};
  MatcherOptions options;
  options.min_ecc = 0.10;  // Independent shape gates must still reject these forms.
  DigitTemplateMatcher matcher(glyph, options);
  std::vector<cv::Mat> forms;
  cv::Mat mirrored;
  cv::flip(glyph.mask, mirrored, 1);
  forms.push_back(mirrored);
  cv::Mat wrong = cv::Mat::zeros(glyph.mask.size(), CV_8UC1);
  cv::rectangle(wrong, {10, 10, 100, 160}, 255, 15);
  forms.push_back(wrong);
  auto occluded = glyph.mask.clone();
  occluded(cv::Rect(0, 0, occluded.cols, 87)).setTo(0);
  forms.push_back(occluded);
  for (size_t i = 0; i < forms.size(); ++i) {
    SCOPED_TRACE(i);
    auto bad = glyph;
    bad.mask = forms[i];
    const auto scene = render(bad, truth);
    EXPECT_FALSE(matcher.match(scene.component, scene.origin, truth));
  }
}

TEST(DigitTemplateMatcher, CalibrationRestoresOriginalPixelsAndNonzeroRoiExactlyOnce)
{
  const auto glyph = reference();
  const cv::Size size(960, 720);
  const cv::Mat K = (cv::Mat_<double>(3, 3) << 700, 0, 480, 0, 695, 360, 0, 0, 1);
  const cv::Mat D = (cv::Mat_<double>(1, 5) << 0.22, -0.07, 0.005, -0.004, 0.02);
  const SemanticQuad undistorted{{{540, 620}, {580, 250}, {780, 280}, {850, 580}}};
  const auto H = cv::getPerspectiveTransform(glyph.reference_corners.data(), undistorted.data());
  cv::Mat image;
  cv::warpPerspective(glyph.mask, image, H, size, cv::INTER_NEAREST);
  std::vector<cv::Point2f> raw_pixels;
  raw_pixels.reserve(size.area());
  for (int y = 0; y < size.height; ++y)
    for (int x = 0; x < size.width; ++x) raw_pixels.emplace_back(x, y);
  std::vector<cv::Point2f> undistorted_pixels;
  cv::undistortPoints(raw_pixels, undistorted_pixels, K, D, cv::noArray(), K);
  cv::Mat map_x(size, CV_32F), map_y(size, CV_32F);
  for (int y = 0; y < size.height; ++y)
    for (int x = 0; x < size.width; ++x) {
      map_x.at<float>(y, x) = undistorted_pixels[y * size.width + x].x;
      map_y.at<float>(y, x) = undistorted_pixels[y * size.width + x].y;
    }
  cv::Mat raw;
  cv::remap(image, raw, map_x, map_y, cv::INTER_NEAREST);
  std::vector<cv::Point> foreground;
  cv::findNonZero(raw, foreground);
  const auto bounds = cv::boundingRect(foreground);
  ASSERT_GT(bounds.x, 0);
  ASSERT_GT(bounds.y, 0);
  const auto truth = distort({undistorted.begin(), undistorted.end()}, K, D);
  SemanticQuad initial;
  std::copy(truth.begin(), truth.end(), initial.begin());
  initial[0] += cv::Point2f(3, -4);
  initial[2] += cv::Point2f(-3, 4);
  DigitTemplateMatcher matcher(glyph);
  matcher.setCameraModel(K, D, size);
  const auto result = matcher.match(raw(bounds), bounds.tl(), initial);
  ASSERT_TRUE(result);
  for (size_t i = 0; i < truth.size(); ++i)
    EXPECT_LT(cv::norm(result->corners_original[i] - truth[i]), 2.0) << i;
  std::vector<cv::Point2f> projected;
  cv::perspectiveTransform(
    std::vector<cv::Point2f>(glyph.reference_corners.begin(), glyph.reference_corners.end()),
    projected, cv::Mat(result->template_to_undistorted));
  for (size_t i = 0; i < undistorted.size(); ++i)
    EXPECT_LT(cv::norm(projected[i] - undistorted[i]), 2.0) << i;
  std::vector<cv::Point2f> center;
  cv::perspectiveTransform(std::vector<cv::Point2f>{{59.5f, 89.5f}}, center, H);
  EXPECT_LT(cv::norm(result->center_original - distort(center, K, D).front()), 1.5);
}

TEST(DigitTemplateMatcher, RejectsDegenerateInputsWithoutStaleResult)
{
  const auto glyph = reference();
  const SemanticQuad truth{{{102, 324}, {140, 81}, {293, 113}, {337, 289}}};
  const auto scene = render(glyph, truth);
  DigitTemplateMatcher matcher(glyph);
  ASSERT_TRUE(matcher.match(scene.component, scene.origin, truth));
  EXPECT_FALSE(matcher.match({}, scene.origin, truth));
  EXPECT_FALSE(matcher.match(cv::Mat::zeros(100, 100, CV_8UC1), {0, 0}, truth));
  EXPECT_FALSE(matcher.match(cv::Mat(100, 100, CV_8UC1, cv::Scalar(255)), {0, 0}, truth));
  EXPECT_FALSE(matcher.match(scene.component, {-1, 2}, truth));
  auto bad = truth;
  bad[0].x = std::numeric_limits<float>::quiet_NaN();
  EXPECT_FALSE(matcher.match(scene.component, scene.origin, bad));
  bad = truth;
  std::swap(bad[0], bad[2]);
  EXPECT_FALSE(matcher.match(scene.component, scene.origin, bad));
  EXPECT_FALSE(matcher.match(scene.component, scene.origin, {}));
  EXPECT_THROW(
    matcher.setCameraModel(cv::Mat::eye(2, 2, CV_64F), {}, {500, 440}), std::invalid_argument);
  auto invalid_reference = glyph;
  invalid_reference.reference_corners[0] = invalid_reference.reference_corners[1];
  EXPECT_THROW(DigitTemplateMatcher invalid(invalid_reference), std::invalid_argument);
}

TEST(DigitTemplateMatcher, OwnsReferenceWithoutChangingCallersPixels)
{
  auto glyph = reference();
  glyph.mask.setTo(73, glyph.mask);
  const auto before = glyph.mask.clone();
  static_cast<void>(DigitTemplateMatcher(glyph));
  EXPECT_EQ(cv::norm(glyph.mask, before, cv::NORM_INF), 0);
}

TEST(DigitTemplateMatcher, EmptyDistortionRepresentsPinholeCamera)
{
  const auto glyph = reference();
  const SemanticQuad truth{{{102, 324}, {140, 81}, {293, 113}, {337, 289}}};
  const auto scene = render(glyph, truth);
  const cv::Mat K = (cv::Mat_<double>(3, 3) << 600, 0, 250, 0, 600, 220, 0, 0, 1);
  DigitTemplateMatcher matcher(glyph);
  ASSERT_NO_THROW(matcher.setCameraModel(K, {}, {500, 440}));
  EXPECT_TRUE(matcher.match(scene.component, scene.origin, truth));
}

TEST(DigitTemplateMatcher, ReferenceRectangleCannotOmitPartOfTheGlyph)
{
  auto glyph = reference();
  glyph.reference_corners = {{{40, 140}, {40, 40}, {100, 40}, {100, 140}}};
  EXPECT_THROW(DigitTemplateMatcher matcher(glyph), std::invalid_argument);
}

TEST(DigitTemplateMatcher, SlightThresholdAndBlurChangesKeepMeasuredCorners)
{
  const auto glyph = reference();
  const SemanticQuad truth{{{102, 324}, {140, 81}, {293, 113}, {337, 289}}};
  const auto rendered = render(glyph, truth);
  cv::Mat measured;
  cv::copyMakeBorder(rendered.component, measured, 4, 4, 4, 4, cv::BORDER_CONSTANT, 0);
  cv::GaussianBlur(measured, measured, {5, 5}, 1.0);
  cv::threshold(measured, measured, 110, 255, cv::THRESH_BINARY);
  DigitTemplateMatcher matcher(glyph);
  const auto match = matcher.match(measured, rendered.origin - cv::Point(4, 4), truth);
  ASSERT_TRUE(match);
  for (size_t i = 0; i < truth.size(); ++i)
    EXPECT_LT(cv::norm(match->corners_original[i] - truth[i]), 2.0) << i;
}

TEST(DigitTemplateMatcher, RejectsCroppedExtremitiesInsteadOfDeformingReference)
{
  const auto glyph = reference();
  const SemanticQuad truth{{{102, 324}, {140, 81}, {293, 113}, {337, 289}}};
  const auto scene = render(glyph, truth);
  DigitTemplateMatcher matcher(glyph);
  // All four virtual corners need not lie in the tight foreground bounding box.
  ASSERT_TRUE(matcher.match(scene.component, scene.origin, truth));
  EXPECT_TRUE(std::any_of(truth.begin(), truth.end(), [&](const auto & p) {
    return p.x < scene.origin.x || p.y < scene.origin.y ||
           p.x >= scene.origin.x + scene.component.cols ||
           p.y >= scene.origin.y + scene.component.rows;
  }));
  const std::vector<cv::Rect> crops{
    {cvRound(scene.component.cols * 0.20), 0,
     scene.component.cols - cvRound(scene.component.cols * 0.20), scene.component.rows},
    {0, cvRound(scene.component.rows * 0.05), scene.component.cols,
     scene.component.rows - cvRound(scene.component.rows * 0.05)},
    {0, 0, scene.component.cols - cvRound(scene.component.cols * 0.10), scene.component.rows},
    {0, 0, scene.component.cols, scene.component.rows - cvRound(scene.component.rows * 0.10)}};
  for (size_t i = 0; i < crops.size(); ++i) {
    SCOPED_TRACE(i);
    EXPECT_FALSE(matcher.match(scene.component(crops[i]), scene.origin + crops[i].tl(), truth));
    cv::Mat masked = cv::Mat::zeros(scene.component.size(), CV_8UC1);
    scene.component(crops[i]).copyTo(masked(crops[i]));
    EXPECT_FALSE(matcher.match(masked, scene.origin, truth));
  }
}
}  // namespace
}  // namespace fyt::auto_aim
