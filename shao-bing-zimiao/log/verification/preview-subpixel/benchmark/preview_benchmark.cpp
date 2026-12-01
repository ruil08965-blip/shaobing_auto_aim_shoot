#include <opencv2/core/ocl.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include "armor_detector/armor_detector.hpp"
#include "armor_detector/preview_overlay.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using namespace fyt::auto_aim;
using Clock = std::chrono::steady_clock;
constexpr int W = 1440, H = 1080;
const cv::Size target{1280, 720};
double ms(Clock::time_point a, Clock::time_point b)
{
  return std::chrono::duration<double, std::milli>(b - a).count();
}
cv::Mat background()
{
  cv::Mat result(H, W, CV_8UC3);
  for (int y = 0; y < H; ++y) {
    for (int x = 0; x < W; ++x) {
      result.at<cv::Vec3b>(y, x) = cv::Vec3b(
        25 + (x / 24 + y / 36) % 25, 27 + (x / 48 + y / 19) % 22,
        24 + (x / 29 + y / 41) % 25);
    }
  }
  for (int x = 0; x < W; x += 120) cv::line(result, {x, 0}, {x, H - 1}, {52, 52, 52});
  for (int y = 0; y < H; y += 120) cv::line(result, {0, y}, {W - 1, y}, {52, 52, 52});
  cv::putText(result, "1440 x 1080 deterministic synthetic background", {45, 65},
    cv::FONT_HERSHEY_SIMPLEX, 0.8, {105, 105, 105}, 1, cv::LINE_AA);
  return result;
}
std::vector<Armor> observations(int count, float motion)
{
  std::vector<Armor> result;
  for (int i = 0; i < count; ++i) {
    Armor a;
    const float x = 350.0f + 340.0f * i + motion;
    const float y = 480.0f + 30.0f * i + motion;
    a.corners = {{{x - 65, y + 100}, {x - 70, y - 100},
      {x + 65, y - 96}, {x + 70, y + 103}}};
    a.center = {x, y};
    a.number = "3";
    a.classfication_result = "3: 0.97";
    result.push_back(a);
  }
  return result;
}
struct Sample
{
  double clone_ms = 0, letterbox_ms = 0, overlay_ms = 0, total_ms = 0;
  cv::Mat result;
};
Sample render(const cv::Mat & original, const std::vector<Armor> & armors, bool current)
{
  Sample s;
  const auto start = Clock::now();
  if (current) {
    const PreviewTransform transform(original.size(), target);
    s.result = letterboxPreview(original, target);
    const auto resized = Clock::now();
    drawPreviewResults(s.result, armors, transform);
    const auto done = Clock::now();
    s.letterbox_ms = ms(start, resized);
    s.overlay_ms = ms(resized, done);
    s.total_ms = ms(start, done);
  } else {
    cv::Mat full = original.clone();
    const auto cloned = Clock::now();
    Detector::drawResults(full, armors);
    const auto drawn = Clock::now();
    s.result = letterboxPreview(full, target);
    const auto done = Clock::now();
    s.clone_ms = ms(start, cloned);
    s.overlay_ms = ms(cloned, drawn);
    s.letterbox_ms = ms(drawn, done);
    s.total_ms = ms(start, done);
  }
  return s;
}
double percentile(std::vector<double> values, double p)
{
  std::sort(values.begin(), values.end());
  return values.at(std::min(values.size() - 1, size_t(std::ceil(p * values.size()) - 1)));
}
void visual(const cv::Mat & original, const std::string & out)
{
  const auto before = observations(3, 0.0f), after = observations(3, 0.25f);
  std::array<cv::Mat, 4> images{
    render(original, before, false).result, render(original, before, true).result,
    render(original, after, false).result, render(original, after, true).result};
  const std::array<std::string, 4> names{
    "old_native0", "new_native0", "old_native025", "new_native025"};
  const std::array<std::string, 4> labels{
    "OLD: original overlay, then resize | native motion 0 px",
    "CURRENT: resize, then subpixel overlay | native motion 0 px",
    "OLD: original overlay, then resize | native motion +0.25 px x/y",
    "CURRENT: resize, then subpixel overlay | native motion +0.25 px x/y"};
  constexpr int title_h = 44;
  cv::Mat montage(2 * (target.height + title_h), 2 * target.width, CV_8UC3, cv::Scalar(18, 18, 18));
  // Native-size preview crop, enlarged only for inspecting the existing renderer pixels.
  const cv::Rect crop(295, 215, 180, 225);
  cv::Mat zoom(2 * (crop.height * 3 + title_h), 2 * crop.width * 3,
    CV_8UC3, cv::Scalar(18, 18, 18));
  for (int i = 0; i < 4; ++i) {
    cv::imwrite(out + "/" + names[i] + ".png", images[i]);
    const int x = (i % 2) * target.width, y = (i / 2) * (target.height + title_h);
    images[i].copyTo(montage(cv::Rect(x, y + title_h, target.width, target.height)));
    cv::putText(montage, labels[i], {x + 12, y + 28}, cv::FONT_HERSHEY_SIMPLEX,
      0.65, {235, 235, 235}, 1, cv::LINE_AA);
    cv::Mat enlarged;
    cv::resize(images[i](crop), enlarged, {crop.width * 3, crop.height * 3}, 0, 0, cv::INTER_NEAREST);
    const int zx = (i % 2) * enlarged.cols, zy = (i / 2) * (enlarged.rows + title_h);
    enlarged.copyTo(zoom(cv::Rect(zx, zy + title_h, enlarged.cols, enlarged.rows)));
    cv::putText(zoom, std::string(i % 2 ? "CURRENT" : "OLD") +
      (i / 2 ? " +0.25 native px" : " 0 native px"), {zx + 12, zy + 28},
      cv::FONT_HERSHEY_SIMPLEX, 0.65, {235, 235, 235}, 1, cv::LINE_AA);
  }
  cv::imwrite(out + "/before_after.png", montage);
  cv::imwrite(out + "/before_after_zoom.png", zoom);
  std::ofstream motion(out + "/motion.json");
  motion << std::setprecision(12) << "{\n  \"native_motion_x_y_px\": 0.25,\n"
    << "  \"preview_motion_x_y_px\": " << PreviewTransform(original.size(), target).scale_x * .25
    << ",\n  \"old_all_rounded_corners_unchanged\": ";
  bool rounded_same = true;
  for (size_t i = 0; i < before.size(); ++i) {
    for (int j = 0; j < 4; ++j) rounded_same &= cv::Point(before[i].corners[j]) == cv::Point(after[i].corners[j]);
    rounded_same &= cv::Point(before[i].center) == cv::Point(after[i].center);
  }
  motion << (rounded_same ? "true" : "false");
  for (int kind = 0; kind < 2; ++kind) {
    cv::Mat diff, gray;
    cv::absdiff(images[kind], images[kind + 2], diff);
    cv::cvtColor(diff, gray, cv::COLOR_BGR2GRAY);
    const auto sum = cv::sum(diff);
    motion << ",\n  \"" << (kind ? "current" : "old") << "_changed_pixels\": "
      << cv::countNonZero(gray) << ",\n  \"" << (kind ? "current" : "old")
      << "_absolute_channel_difference_sum\": " << sum[0] + sum[1] + sum[2];
  }
  motion << "\n}\n";
}
int main(int argc, char ** argv)
{
  if (argc < 2) return 2;
  const std::string out = argv[1];
  const int samples = argc > 2 ? std::stoi(argv[2]) : 500;
  constexpr int warmups = 40;
  const int default_threads = cv::getNumThreads();
  cv::ocl::setUseOpenCL(false);
  const cv::Mat original = background();
  visual(original, out);
  std::ofstream raw(out + "/samples.csv");
  raw << "thread_mode,threads,armors,round,order,path,clone_ms,letterbox_ms,overlay_ms,total_ms\n";
  std::cout << std::setprecision(10);
  std::cout << "{\"type\":\"metadata\",\"opencv_headers\":\"" << CV_VERSION
    << "\",\"opencv_runtime\":\"" << cv::getVersionString()
    << "\",\"default_threads\":" << default_threads << ",\"opencl_enabled\":"
    << (cv::ocl::useOpenCL() ? "true" : "false") << ",\"optimized\":"
    << (cv::useOptimized() ? "true" : "false") << ",\"samples_per_path_case\":"
    << samples << ",\"warmups_per_path_case\":" << warmups
    << ",\"rng_seed\":170017,\"source\":[1440,1080],\"target\":[1280,720],"
    << "\"type_name\":\"CV_8UC3\",\"scope\":\"preview_allocation_resize_overlay_only\"}" << std::endl;
  std::mt19937 rng(170017);
  volatile uint64_t checksum = 0;
  for (int mode = 0; mode < 2; ++mode) {
    cv::setNumThreads(mode ? 1 : default_threads);
    for (int count : {1, 3}) {
      // Noninteger coordinates represent detector output; movement is not rounded here.
      const auto armors = observations(count, 0.125f);
      for (int i = 0; i < warmups; ++i) {
        for (bool current : {false, true}) {
          auto s = render(original, armors, current);
          checksum += s.result.at<cv::Vec3b>(320, 390)[1];
        }
      }
      std::array<std::array<std::vector<double>, 4>, 2> times;
      for (int round = 0; round < samples; ++round) {
        std::array<int, 2> order{0, 1};
        std::shuffle(order.begin(), order.end(), rng);
        for (int position = 0; position < 2; ++position) {
          const int current = order[position];
          const auto s = render(original, armors, current);
          checksum += s.result.at<cv::Vec3b>(320, 390)[1];
          const std::array<double, 4> values{s.clone_ms, s.letterbox_ms, s.overlay_ms, s.total_ms};
          for (int j = 0; j < 4; ++j) times[current][j].push_back(values[j]);
          raw << (mode ? "one" : "default") << ',' << cv::getNumThreads() << ',' << count
            << ',' << round << ',' << position << ',' << (current ? "current" : "old") << ','
            << std::setprecision(10) << s.clone_ms << ',' << s.letterbox_ms << ','
            << s.overlay_ms << ',' << s.total_ms << '\n';
        }
      }
      for (int current = 0; current < 2; ++current) {
        std::cout << "{\"type\":\"timing\",\"thread_mode\":\"" << (mode ? "one" : "default")
          << "\",\"threads\":" << cv::getNumThreads() << ",\"armors\":" << count
          << ",\"path\":\"" << (current ? "current" : "old") << "\",\"samples\":" << samples;
        const std::array<std::string, 4> names{"clone", "letterbox", "overlay", "total"};
        for (int j = 0; j < 4; ++j) {
          std::cout << ",\"" << names[j] << "_median_ms\":" << percentile(times[current][j], .5)
            << ",\"" << names[j] << "_p95_ms\":" << percentile(times[current][j], .95);
        }
        std::cout << "}" << std::endl;
      }
    }
  }
  std::cout << "{\"type\":\"checksum\",\"value\":" << checksum << "}" << std::endl;
}
