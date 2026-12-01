// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_CORNER_GATE_HPP_
#define ARMOR_DETECTOR_CORNER_GATE_HPP_

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "armor_detector/rotation_compensation.hpp"
#include "armor_detector/types.hpp"

namespace fyt::auto_aim
{
// 角点质量门（阶段1）：识别链输出之后的只读质量评估，不修改 Armor、不参与
// 检测/分类/二维选择。单帧检查几何合法性；按轨检查时序异常（单角离群、
// 边长/面积跳变、中心跳变）。INVALID/SUSPECT 由节点层按策略决定是否跳过
// 本次 PnP 测量（skip）或原样透传做对照（pass）。
struct CornerGateOptions
{
  bool enabled = true;
  std::string suspect_policy = "skip";  // skip=跳过测量; pass=透传原始四角做对照
  double min_edge_px = 8.0;
  double min_area_px = 400.0;
  // 带横滚角时完整目标外包矩形的虚拟角点可能轻微超出画幅边（像素）；0=严格在图内。
  double border_tolerance_px = 0.0;
  // 超过该间隔视为新轨（不做时序检查），单位秒。
  double max_dt_s = 0.12;
  // 轨迹历史保留时间，单位秒。
  double history_timeout_s = 0.25;
  // 单角离群：最大残差相对框对角线的比例，以及相对其余角点中位数的倍数。
  double max_single_corner_residual_ratio = 0.10;
  double single_corner_median_multiplier = 3.0;
  // 边长/面积相对变化率上限（允许正常透视梯形变形，不做矩形化）。
  double max_edge_change_ratio = 0.35;
  double max_area_change_ratio = 0.45;
  double center_gate_px = 16.0;
  double center_gate_scale = 0.8;
  double ambiguity_margin = 0.10;
  // 安全阀：同一目标连续被拒达到该帧数后强制放行本帧原始四角并重建历史。
  // 0 = 对所有时序异常放行（只统计）；1 = 最多连拒 1 帧；默认 2 = 最多连拒 2 帧。
  int max_consecutive_rejections = 2;
  void validate() const;
};

enum class CornerGateStatus : uint8_t { VALID = 0, SUSPECT = 1, INVALID = 2 };
const char * cornerGateStatusName(CornerGateStatus status);

namespace CornerGateReason
{
constexpr uint32_t NO_HISTORY = 1u << 0;       // 首帧/新轨/超时，无时序比较
constexpr uint32_t AMBIGUOUS_MATCH = 1u << 1;  // 关联歧义，保守地不做时序拒绝
constexpr uint32_t NOT_FINITE = 1u << 2;
constexpr uint32_t OUT_OF_IMAGE = 1u << 3;
constexpr uint32_t NON_CONVEX = 1u << 4;
constexpr uint32_t DEGENERATE = 1u << 5;  // 面积/边长不足或点序错误
constexpr uint32_t SINGLE_CORNER_OUTLIER = 1u << 6;
constexpr uint32_t EDGE_JUMP = 1u << 7;
constexpr uint32_t AREA_JUMP = 1u << 8;
constexpr uint32_t FORCED_PASS = 1u << 9;  // 安全阀强制放行并重建历史
constexpr size_t REASON_COUNT = 10;
}  // namespace CornerGateReason

struct CornerGateResult
{
  CornerGateStatus status = CornerGateStatus::VALID;
  uint32_t reason_bits = 0;
  bool history_used = false;
  bool ambiguous = false;
  bool forced_pass = false;
  double track_age = 0;
  double corner_residual_ratio = 0;
  double edge_change_ratio = 0;
  double area_change_ratio = 0;
  double center_error = 0;
};

struct CornerGateDiagnostic
{
  uint32_t valid = 0, suspect = 0, invalid = 0;
  uint32_t no_history = 0, ambiguous = 0;
  uint32_t reset_count = 0;
  std::array<uint32_t, CornerGateReason::REASON_COUNT> reason_counts{};
};

class CornerGate
{
public:
  explicit CornerGate(const CornerGateOptions & options = {});

  // 只读评估；不修改入参 Armor，不改变识别链输出。结果与输入顺序一一对应。
  std::vector<CornerGateResult> evaluate(
    const std::vector<Armor> & armors, double stamp_seconds, cv::Size image_size,
    const std::string & frame_id, const CameraRotationContext & camera_rotation = {});

  // 提交历史：仅 VALID 且非歧义匹配的观测更新轨迹；SUSPECT/INVALID 不更新。
  void commit(
    const std::vector<Armor> & armors, const std::vector<CornerGateResult> & results,
    double stamp_seconds);

  void reset();
  const CornerGateDiagnostic & diagnostic() const { return diagnostic_; }
  const CornerGateOptions & options() const { return options_; }

  // 节点层纯函数：按策略返回可进入 PnP 的输入索引（INVALID 永不进入）。
  static std::vector<size_t> poseInputIndices(
    const std::vector<CornerGateResult> & results, const std::string & suspect_policy);

private:
  struct Track
  {
    uint64_t id = 0;
    std::string number;
    std::array<cv::Point2f, 4> corners{};
    cv::Point2f center{};
    double diagonal = 0;
    double stamp = 0;
    int consecutive_rejections = 0;
    bool has_rotation = false;
    cv::Matx33d r_world_cam = cv::Matx33d::eye();
  };
  void resetContext();
  void expireTracks(double stamp_seconds);
  int matchTrack(const std::string & number, const cv::Point2f & center, double diagonal) const;
  void storeTrack(int index, const Armor & armor, double stamp_seconds);

  CornerGateOptions options_;
  std::vector<Track> tracks_;
  std::vector<int> associations_;
  uint64_t next_id_ = 1;
  bool has_context_ = false;
  double last_stamp_ = 0;
  cv::Size image_size_;
  std::string frame_id_;
  CameraRotationContext last_camera_rotation_;
  CornerGateDiagnostic diagnostic_;
};
}  // namespace fyt::auto_aim
#endif  // ARMOR_DETECTOR_CORNER_GATE_HPP_
