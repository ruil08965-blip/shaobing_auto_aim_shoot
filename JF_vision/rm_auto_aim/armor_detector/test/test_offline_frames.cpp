// Copyright 2026. Licensed under the Apache License, Version 2.0.
//
// 离线帧回放基线（手动诊断工具，不属于默认每帧路径）。
//
// 当环境变量 AIM_REPLAY_DIR 指向一个图片目录时，按文件名排序依次调用现有
// Detector（生产参数：彩色分割 + lenet_led.onnx + 0.75 门限）检测每帧，
// 输出：
//   <AIM_REPLAY_OUT>/replay-corner-samples.csv   每次检测的原始四角与置信度
//   <AIM_REPLAY_OUT>/replay-summary.json         帧数、检出率、四角均值/标准差、
//                                                相邻帧四角位移与调试计数均值
// 未设置 AIM_REPLAY_DIR 时整测试跳过，常规 CTest 不受影响。
//
// 统计口径：单目标帧（每帧恰好 1 个装甲板）的四角坐标用于均值/标准差；
// 相邻单目标帧（同数字）平均角位移用于帧间跳变参考。输出只反映识别原始
// 输出，不含 PnP、滤波或稳定化，改造前后用同一命令即可做 A/B。
//
// 环境变量：
//   AIM_REPLAY_DIR      图片目录（png/jpg/jpeg/bmp/tif/tiff）
//   AIM_REPLAY_OUT      输出目录，缺省与 AIM_REPLAY_DIR 相同
//   AIM_REPLAY_COLOR    0=红 1=蓝，缺省 1（与当前生产配置一致）
//   AIM_REPLAY_MAX_FRAMES  最多读取帧数，缺省 0（全部）

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "armor_detector/armor_detector.hpp"
#include "armor_detector/types.hpp"
#include "rm_utils/url_resolver.hpp"

namespace fyt::auto_aim
{
namespace
{
// 与 rm_bringup/config/node_params/armor_detector_params.yaml 的生产识别参数一致。
// 本工具只做基线统计，不读取 YAML，避免引入额外运行时依赖。
DigitParams productionParams()
{
  DigitParams params;
  params.foreground_mode = "color";
  params.value_min = 160;
  params.saturation_max = 90;
  params.color_difference_min = 25;
  params.color_close_kernel = 7;
  params.color_seed_ratio = 0.98;
  params.min_area = 200;
  params.min_side = 8;
  params.max_candidates = 64;
  params.max_area_fraction = 0.60;
  params.max_aspect_ratio = 5.0;
  params.allowed_numbers = {"1", "3", "7"};
  params.min_fill_ratio = 0.15;
  params.max_fill_ratio = 0.90;
  params.min_number_aspect_ratio = 0.20;
  params.min_number_1_aspect_ratio = 0.145;
  params.max_number_aspect_ratio = 1.88;
  params.max_number_7_aspect_ratio = 2.40;
  return params;
}

std::string environment(const char * name)
{
  const char * value = std::getenv(name);
  return value == nullptr ? std::string() : std::string(value);
}

int environmentInt(const char * name, int fallback)
{
  const std::string text = environment(name);
  if (text.empty()) return fallback;
  try {
    return std::stoi(text);
  } catch (const std::exception &) {
    return fallback;
  }
}

std::vector<std::filesystem::path> listImages(const std::filesystem::path & directory)
{
  std::vector<std::filesystem::path> images;
  std::error_code error;
  for (const auto & entry : std::filesystem::directory_iterator(directory, error)) {
    if (!entry.is_regular_file()) continue;
    std::string extension = entry.path().extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) {
      return static_cast<char>(std::tolower(c));
    });
    if (
      extension == ".png" || extension == ".jpg" || extension == ".jpeg" || extension == ".bmp" ||
      extension == ".tif" || extension == ".tiff")
      images.push_back(entry.path());
  }
  if (error) throw std::runtime_error("无法遍历回放目录: " + error.message());
  std::sort(images.begin(), images.end());
  return images;
}

struct Detection
{
  size_t frame = 0;
  std::string file;
  std::string number;
  float confidence = 0;
  cv::Point2f center;
  std::array<cv::Point2f, 4> corners{};
};

double meanOf(const std::vector<double> & values)
{
  if (values.empty()) return 0.0;
  return std::accumulate(values.begin(), values.end(), 0.0) / static_cast<double>(values.size());
}

double stdOf(const std::vector<double> & values)
{
  if (values.size() < 2) return 0.0;
  const double mean = meanOf(values);
  double squared = 0.0;
  for (const double value : values) squared += (value - mean) * (value - mean);
  return std::sqrt(squared / static_cast<double>(values.size()));
}

std::string summarize(const std::vector<double> & values)
{
  if (values.empty()) return "null";
  std::ostringstream stream;
  stream << std::fixed << std::setprecision(4) << "{\"n\":" << values.size()
         << ",\"mean\":" << meanOf(values) << ",\"std\":" << stdOf(values)
         << ",\"max\":" << *std::max_element(values.begin(), values.end()) << "}";
  return stream.str();
}

void writeSamples(const std::filesystem::path & path, const std::vector<Detection> & detections)
{
  std::ofstream stream(path);
  if (!stream) throw std::runtime_error("无法写入 " + path.string());
  stream << "frame,file,number,confidence,center_x,center_y"
         << ",p0_x,p0_y,p1_x,p1_y,p2_x,p2_y,p3_x,p3_y\n";
  stream << std::fixed << std::setprecision(3);
  for (const auto & detection : detections) {
    stream << detection.frame << ',' << detection.file << ',' << detection.number << ','
           << detection.confidence << ',' << detection.center.x << ',' << detection.center.y;
    for (const auto & corner : detection.corners) stream << ',' << corner.x << ',' << corner.y;
    stream << '\n';
  }
}
}  // namespace

TEST(OfflineFrames, RawCornerBaseline)
{
  const std::string directory_text = environment("AIM_REPLAY_DIR");
  if (directory_text.empty()) {
    GTEST_SKIP() << "AIM_REPLAY_DIR 未设置；离线帧回放为手动诊断，默认跳过";
  }
  const std::filesystem::path directory(directory_text);
  ASSERT_TRUE(std::filesystem::is_directory(directory))
    << "AIM_REPLAY_DIR 不是目录: " << directory_text;
  const auto images = listImages(directory);
  if (images.empty()) GTEST_SKIP() << "回放目录中没有图片: " << directory_text;

  const int color = environmentInt("AIM_REPLAY_COLOR", 1);
  const int max_frames = std::max(0, environmentInt("AIM_REPLAY_MAX_FRAMES", 0));
  const size_t limit =
    max_frames > 0 ? std::min(images.size(), static_cast<size_t>(max_frames)) : images.size();

  auto classifier = std::make_unique<NumberClassifier>(
    utils::URLResolver::getResolvedPath("package://armor_detector/model/lenet_led.onnx").string(),
    utils::URLResolver::getResolvedPath("package://armor_detector/model/label_led.txt").string(),
    0.75, std::vector<std::string>{"negative"}, 3);
  classifier->deskew_enabled = true;

  Detector detector(productionParams(), color == 0 ? EnemyColor::RED : EnemyColor::BLUE);
  detector.classifier = std::move(classifier);
  detector.angle_rescue_enabled = true;

  std::vector<Detection> detections;
  std::vector<size_t> per_frame_counts;
  std::vector<double> foreground_components, classified, filtered;
  size_t readable = 0, unreadable = 0;
  std::vector<const Detection *> single_target;

  for (size_t index = 0; index < limit; ++index) {
    cv::Mat bgr = cv::imread(images[index].string(), cv::IMREAD_COLOR);
    if (bgr.empty()) {
      ++unreadable;
      continue;
    }
    cv::Mat rgb;
    cv::cvtColor(bgr, rgb, cv::COLOR_BGR2RGB);
    ++readable;
    const auto armors = detector.detect(rgb);
    per_frame_counts.push_back(armors.size());
    foreground_components.push_back(
      static_cast<double>(detector.debug_armors.foreground_components));
    classified.push_back(static_cast<double>(detector.debug_armors.classified_candidates));
    filtered.push_back(static_cast<double>(detector.debug_armors.filtered_candidates));
    for (const auto & armor : armors) {
      Detection detection;
      detection.frame = index;
      detection.file = images[index].filename().string();
      detection.number = armor.number;
      detection.confidence = armor.confidence;
      detection.center = armor.center;
      detection.corners = armor.corners;
      detections.push_back(detection);
    }
  }

  std::array<std::vector<double>, 4> corner_x, corner_y;
  std::vector<double> inter_frame_steps;
  const Detection * previous_single = nullptr;
  for (const auto & detection : detections) {
    if (detection.number.empty()) continue;
    single_target.push_back(&detection);
  }
  // 只统计"每帧恰好一个装甲板"的帧，避免多目标把四角统计混在一起。
  std::vector<const Detection *> isolated;
  for (size_t frame = 0; frame < per_frame_counts.size(); ++frame) {
    std::vector<const Detection *> in_frame;
    for (const auto * detection : single_target)
      if (detection->frame == frame) in_frame.push_back(detection);
    if (in_frame.size() != 1) continue;
    const auto * detection = in_frame.front();
    isolated.push_back(detection);
    for (size_t corner = 0; corner < 4; ++corner) {
      corner_x[corner].push_back(detection->corners[corner].x);
      corner_y[corner].push_back(detection->corners[corner].y);
    }
    if (previous_single != nullptr && previous_single->number == detection->number) {
      double step = 0.0;
      for (size_t corner = 0; corner < 4; ++corner)
        step += static_cast<double>(
          cv::norm(detection->corners[corner] - previous_single->corners[corner]));
      inter_frame_steps.push_back(step / 4.0);
    }
    previous_single = detection;
  }

  const std::filesystem::path output_text = environment("AIM_REPLAY_OUT");
  const std::filesystem::path output_directory = output_text.empty() ? directory : output_text;
  std::filesystem::create_directories(output_directory);
  writeSamples(output_directory / "replay-corner-samples.csv", detections);

  std::ofstream summary(output_directory / "replay-summary.json");
  ASSERT_TRUE(static_cast<bool>(summary)) << "无法写入 replay-summary.json";
  summary << "{\n  \"directory\": \"" << directory.string() << "\",\n"
          << "  \"color\": " << color << ",\n"
          << "  \"frames_total\": " << limit << ",\n"
          << "  \"frames_readable\": " << readable << ",\n"
          << "  \"frames_unreadable\": " << unreadable << ",\n"
          << "  \"frames_with_detection\": "
          << std::count_if(
               per_frame_counts.begin(), per_frame_counts.end(), [](size_t n) { return n > 0; })
          << ",\n  \"detections_total\": " << detections.size() << ",\n"
          << "  \"detections_per_frame\": " << summarize([&per_frame_counts]() {
               std::vector<double> counts;
               for (const size_t count : per_frame_counts)
                 counts.push_back(static_cast<double>(count));
               return counts;
             }())
          << ",\n  \"single_target_frames\": " << isolated.size() << ",\n"
          << "  \"inter_frame_corner_step_px\": " << summarize(inter_frame_steps) << ",\n"
          << "  \"corner_x\": {";
  for (size_t corner = 0; corner < 4; ++corner)
    summary << "\n    \"p" << corner << "\": " << summarize(corner_x[corner])
            << (corner == 3 ? "\n" : ",");
  summary << "  },\n  \"corner_y\": {";
  for (size_t corner = 0; corner < 4; ++corner)
    summary << "\n    \"p" << corner << "\": " << summarize(corner_y[corner])
            << (corner == 3 ? "\n" : ",");
  summary
    << "  },\n  \"debug_averages\": {\n"
    << "    \"foreground_components\": " << meanOf(foreground_components) << ",\n"
    << "    \"classified_candidates\": " << meanOf(classified) << ",\n"
    << "    \"filtered_candidates\": " << meanOf(filtered) << "\n  },\n"
    << "  \"notes\": [\n"
    << "    \"统计来自现有 Detector 原始输出，不含 PnP、滤波或稳定化。\",\n"
    << "    \"四角均值/标准差只使用每帧恰好一个装甲板的帧；帧间位移仅用于相邻单目标帧同数字。\",\n"
    << "    \"回放图片若来自屏幕录制而非原相机帧，数值不代表真实相机像素尺度。\"\n"
    << "  ]\n}\n";
  summary.close();

  std::cout << "[offline-frames] 帧数=" << limit << " 可读=" << readable << " 有检测="
            << std::count_if(
                 per_frame_counts.begin(), per_frame_counts.end(), [](size_t n) { return n > 0; })
            << " 单目标帧=" << isolated.size() << " 检测数=" << detections.size()
            << " 帧间四角位移均值=" << meanOf(inter_frame_steps) << "px\n";
  std::cout << "[offline-frames] 输出: " << output_directory.string() << '\n';

  EXPECT_GT(readable, 0U) << "回放目录中的图片都不可读";
  for (size_t corner = 0; corner < 4; ++corner) {
    EXPECT_TRUE(std::isfinite(meanOf(corner_x[corner])));
    EXPECT_TRUE(std::isfinite(stdOf(corner_y[corner])));
  }
}
}  // namespace fyt::auto_aim
