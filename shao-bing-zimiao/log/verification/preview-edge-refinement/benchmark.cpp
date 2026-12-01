#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

#include "armor_detector/preview_overlay.hpp"
#include "baseline_preview_overlay.hpp"

namespace preview = fyt::auto_aim;
namespace baseline = fyt::auto_aim::baseline;
using Clock = std::chrono::steady_clock;
const cv::Size canvas{1280, 720};
const cv::Size native_size{1440, 1080};
const preview::PreviewTransform transform(native_size, canvas);

struct Scene
{
  const char * name;
  cv::Mat frame{native_size, CV_8UC3, cv::Scalar::all(20)};
  std::vector<preview::Armor> boxes;
};

void drawDigit(Scene & scene, cv::Point origin, int height)
{
  cv::Mat glyph = cv::Mat::zeros(300, 280, CV_8UC1);
  cv::putText(glyph, "3", {12, 246}, cv::FONT_HERSHEY_DUPLEX, 10, 220, 16, cv::LINE_AA);
  const auto glyph_bounds = cv::boundingRect(glyph);
  cv::Mat crop;
  cv::resize(
    glyph(glyph_bounds), crop, {cvRound(glyph_bounds.width * height / double(glyph_bounds.height)),
                               height});
  const auto bounds = cv::boundingRect(crop > 100);
  cv::Mat rgb;
  crop += 20;
  cv::cvtColor(crop, rgb, cv::COLOR_GRAY2RGB);
  rgb.copyTo(scene.frame(cv::Rect(origin, rgb.size())));

  const float left = bounds.x + origin.x, top = bounds.y + origin.y;
  const float right = left + bounds.width - 1, bottom = top + bounds.height - 1;
  preview::Armor box;
  box.corners = {{{left, bottom}, {left, top}, {right, top}, {right, bottom}}};
  box.center = {(left + right) / 2, (top + bottom) / 2};
  box.classfication_result = "3";
  scene.boxes.push_back(box);
}

cv::Mat render(const Scene & scene, bool refined)
{
  if (refined) {
    auto frame = preview::letterboxPreview(scene.frame, canvas);
    preview::drawPreviewResults(frame, scene.boxes, transform);
    return frame;
  }
  auto frame = baseline::letterboxPreview(scene.frame, canvas);
  baseline::drawPreviewResults(
    frame, scene.boxes, baseline::PreviewTransform(native_size, canvas));
  return frame;
}

double cpuMs()
{
  timespec stamp{};
  clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &stamp);
  return stamp.tv_sec * 1000.0 + stamp.tv_nsec / 1e6;
}

int main()
{
  cv::setUseOptimized(true);
  std::cerr << "OpenCV " << cv::getVersionString() << ", threads " << cv::getNumThreads() << "\n";
  Scene empty{"empty", {native_size, CV_8UC3, cv::Scalar::all(20)}, {}};
  Scene single{"single", empty.frame.clone(), {}};
  drawDigit(single, {512, 332}, 130);
  Scene three{"three", single.frame.clone(), single.boxes};
  drawDigit(three, {251, 471}, 66);
  drawDigit(three, {877, 337}, 340);
  Scene blurred{"blurred", three.frame.clone(), three.boxes};
  cv::GaussianBlur(blurred.frame, blurred.frame, {}, 5.0);

  const auto preview_content = cv::Rect(transform.offset, transform.content);
  for (const auto * scene : {&empty, &single, &three, &blurred}) {
    const auto new_preview = preview::letterboxPreview(scene->frame, canvas);
    const auto old_preview = baseline::letterboxPreview(scene->frame, canvas);
    if (cv::norm(new_preview, old_preview, cv::NORM_INF) != 0)
      throw std::runtime_error("Letterbox pixels differ");
    int fitted = 0;
    double before_squared = 0, after_squared = 0;
    for (const auto & box : scene->boxes) {
      preview::preview_detail::Quad mapped;
      std::transform(box.corners.begin(), box.corners.end(), mapped.begin(),
                     [](const auto & p) { return transform.map(p); });
      auto reference = mapped;
      preview::preview_detail::refineCorners(new_preview, preview_content, reference);
      fitted += reference != mapped;
      // The image remains static while the measured rectangle width changes.
      for (const float width_change : {-1.25f, -0.5f, 0.5f, 1.25f}) {
        auto noisy = mapped;
        for (size_t i = 0; i < noisy.size(); ++i)
          noisy[i].x += i < 2 ? -width_change : width_change;
        before_squared += 4 * width_change * width_change;
        preview::preview_detail::refineCorners(new_preview, preview_content, noisy);
        for (size_t i = 0; i < noisy.size(); ++i) {
          const auto residual = noisy[i] - reference[i];
          after_squared += residual.dot(residual);
        }
      }
    }
    const auto corner_samples = std::max<size_t>(1, scene->boxes.size() * 16);
    std::cerr << scene->name << ": " << fitted << '/' << scene->boxes.size()
              << " boxes refined; corner RMS before/after "
              << std::sqrt(before_squared / corner_samples) << " / "
              << std::sqrt(after_squared / corner_samples) << " display px\n";
  }

  std::mt19937 random(20914);
  std::cout << "scene,round,refined,wall_ms,cpu_ms\n" << std::fixed << std::setprecision(6);
  for (const auto * scene : {&empty, &single, &three, &blurred}) {
    for (int round = -40; round < 400; ++round) {
      const bool first = random() % 2;
      for (const bool refined : {first, !first}) {
        const double cpu_start = cpuMs();
        const auto start = Clock::now();
        const auto frame = render(*scene, refined);
        const auto done = Clock::now();
        const double cpu_elapsed = cpuMs() - cpu_start;
        if (frame.size() != canvas) throw std::runtime_error("Incorrect preview size");
        if (round >= 0)
          std::cout << scene->name << ',' << round << ',' << refined << ','
                    << std::chrono::duration<double, std::milli>(done - start).count() << ','
                    << cpu_elapsed << '\n';
      }
    }
  }
}
