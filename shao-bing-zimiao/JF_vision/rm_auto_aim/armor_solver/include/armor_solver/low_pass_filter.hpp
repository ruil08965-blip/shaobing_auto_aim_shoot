#ifndef LOW_PASS_FILTER_HPP
#define LOW_PASS_FILTER_HPP

#include <cmath>

class LowPassFilter
{
private:
  float alpha;  // 滤波系数
  float yaw_filtered;
  float pitch_filtered;
  bool interrupted = false;  // 中断状态标志

public:
  // 原 250Hz 标定步长（4ms），用于按真实时间间隔 dt 折算保持等效物理时间常数。
  static constexpr double kNominalDtSec = 0.004;

  // 将角度规范到 [-180, 180) 度，避免在 ±180 度边界处跨 0 度甩头
  static float wrapDegrees(float deg) noexcept
  {
    float wrapped = std::fmod(deg + 180.0f, 360.0f);
    if (wrapped < 0.0f) wrapped += 360.0f;
    return wrapped - 180.0f;
  }

  // 构造函数
  explicit LowPassFilter(float alpha, float initial_yaw = 0.0f, float initial_pitch = 0.0f)
  : alpha(alpha), yaw_filtered(wrapDegrees(initial_yaw)), pitch_filtered(initial_pitch)
  {
  }

  // 更新滤波器（yaw 沿最短角路径滤波，pitch 线性滤波；dt_sec 有效时按原 250Hz 物理时间常数折算 alpha）
  void update(float new_yaw, float new_pitch, double dt_sec = kNominalDtSec)
  {
    const float wrapped_yaw = wrapDegrees(new_yaw);
    if (interrupted) {
      // 如果中断，直接同步当前值
      yaw_filtered = wrapped_yaw;
      pitch_filtered = new_pitch;
      interrupted = false;  // 自动退出中断状态
    } else {
      float effective_alpha = alpha;
      if (std::isfinite(dt_sec) && dt_sec > 1e-4 && dt_sec < 0.25 && alpha > 0.0f && alpha < 1.0f) {
        effective_alpha = static_cast<float>(
          1.0 - std::pow(1.0 - static_cast<double>(alpha), dt_sec / kNominalDtSec));
        if (!std::isfinite(effective_alpha)) {
          effective_alpha = alpha;
        } else if (effective_alpha < 0.0f) {
          effective_alpha = 0.0f;
        } else if (effective_alpha > 1.0f) {
          effective_alpha = 1.0f;
        }
      }
      const float yaw_delta = wrapDegrees(wrapped_yaw - yaw_filtered);
      yaw_filtered = wrapDegrees(yaw_filtered + effective_alpha * yaw_delta);
      pitch_filtered = effective_alpha * new_pitch + (1.0f - effective_alpha) * pitch_filtered;
    }
  }

  // 手动初始化滤波器（可选）
  void initialize(float init_yaw, float init_pitch)
  {
    yaw_filtered = wrapDegrees(init_yaw);
    pitch_filtered = init_pitch;
  }

  // 设置是否中断
  void setInterrupted(bool state) { interrupted = state; }

  // 获取当前滤波后的值
  float getFilteredYaw() const { return yaw_filtered; }

  float getFilteredPitch() const { return pitch_filtered; }
};

#endif  // LOW_PASS_FILTER_HPP