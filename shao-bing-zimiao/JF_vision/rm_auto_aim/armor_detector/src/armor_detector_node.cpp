// Copyright Chen Jun 2023. Licensed under the MIT License.
//
// Additional modifications and features by Chengfu Zou, Labor. Licensed under
// Apache License 2.0.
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

// std
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <string>
#include <vector>
// ros2
#include <cv_bridge/cv_bridge.h>
#include <tf2/LinearMath/Matrix3x3.h>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2/convert.h>
#include <tf2/time.h>
#include <tf2_ros/buffer.h>
#include <tf2_ros/create_timer_ros.h>

#include <image_transport/image_transport.hpp>
#include <rclcpp/qos.hpp>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
// third party
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
// project
#include <chrono>

#include "armor_detector/armor_detector_node.hpp"
#include "armor_detector/ba_solver.hpp"
#include "armor_detector/preview_overlay.hpp"
#include "armor_detector/types.hpp"
#include "rm_interfaces/msg/stabilization_target.hpp"
#include "rm_utils/assert.hpp"
#include "rm_utils/common.hpp"
#include "rm_utils/logger/log.hpp"
#include "rm_utils/math/pnp_solver.hpp"
#include "rm_utils/math/utils.hpp"
#include "rm_utils/url_resolver.hpp"

namespace fyt::auto_aim
{
namespace
{
using SteadyClock = std::chrono::steady_clock;
double steadySeconds()
{
  return std::chrono::duration<double>(SteadyClock::now().time_since_epoch()).count();
}
double milliseconds(SteadyClock::time_point first, SteadyClock::time_point last)
{
  return std::chrono::duration<double, std::milli>(last - first).count();
}
int checkedInteger(const rclcpp::Parameter & parameter)
{
  const auto value = parameter.as_int();
  if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
    throw std::invalid_argument("Integer parameter is outside supported range");
  return static_cast<int>(value);
}
}  // namespace

ArmorDetectorNode::ArmorDetectorNode(const rclcpp::NodeOptions & options)
: Node("armor_detector", options)
{
  FYT_REGISTER_LOGGER("armor_detector", "~/fyt2024-log", INFO);
  FYT_INFO("armor_detector", "Starting ArmorDetectorNode!");
  // Detector
  detector_ = initDetector();

  // Tricks to make pose more accurate
  rcl_interfaces::msg::ParameterDescriptor pose_descriptor;
  pose_descriptor.read_only = true;
  pose_descriptor.description =
    "Model/registration/tracking option; change YAML and restart detector";
  use_ba_ = declare_parameter("use_ba", false, pose_descriptor);
  const auto pose_parameter = [this, &pose_descriptor](const std::string & name, double value) {
    return this->declare_parameter("pose." + name, value, pose_descriptor);
  };
  pose_options_.armor_pitch_deg = pose_parameter("armor_pitch_deg", pose_options_.armor_pitch_deg);
  pose_options_.outpost_pitch_deg =
    pose_parameter("outpost_pitch_deg", pose_options_.outpost_pitch_deg);
  pose_options_.max_roll_deg = pose_parameter("max_roll_deg", pose_options_.max_roll_deg);
  pose_options_.max_valid_roll_deg =
    pose_parameter("max_valid_roll_deg", pose_options_.max_valid_roll_deg);
  pose_options_.max_valid_pitch_deg =
    pose_parameter("max_valid_pitch_deg", pose_options_.max_valid_pitch_deg);
  pose_options_.min_distance_m = pose_parameter("min_distance_m", pose_options_.min_distance_m);
  pose_options_.max_distance_m = pose_parameter("max_distance_m", pose_options_.max_distance_m);
  pose_options_.max_reprojection_error_px =
    pose_parameter("max_reprojection_error_px", pose_options_.max_reprojection_error_px);
  pose_options_.max_reprojection_error_ratio =
    pose_parameter("max_reprojection_error_ratio", pose_options_.max_reprojection_error_ratio);
  pose_options_.pixel_noise_std = pose_parameter("pixel_noise_std", pose_options_.pixel_noise_std);
  pose_options_.max_yaw_std_deg = pose_parameter("max_yaw_std_deg", pose_options_.max_yaw_std_deg);
  pose_options_.min_error_gap_px =
    pose_parameter("min_error_gap_px", pose_options_.min_error_gap_px);
  pose_options_.min_relative_error_gap =
    pose_parameter("min_relative_error_gap", pose_options_.min_relative_error_gap);
  pose_options_.front_threshold_deg =
    pose_parameter("front_threshold_deg", pose_options_.front_threshold_deg);
  pose_options_.min_edge_length_px =
    pose_parameter("min_edge_length_px", pose_options_.min_edge_length_px);
  pose_options_.history_timeout = pose_parameter("history_timeout", pose_options_.history_timeout);
  pose_options_.association_distance =
    pose_parameter("association_distance", pose_options_.association_distance);
  pose_options_.history_max_error_increase_px =
    pose_parameter("history_max_error_increase_px", pose_options_.history_max_error_increase_px);
  pose_options_.history_max_yaw_delta_deg =
    pose_parameter("history_max_yaw_delta_deg", pose_options_.history_max_yaw_delta_deg);
  pose_options_.yaw_display_sign =
    pose_parameter("yaw_display_sign", pose_options_.yaw_display_sign);
  pose_options_.refinement_iterations = this->declare_parameter(
    "pose.refinement_iterations", pose_options_.refinement_iterations, pose_descriptor);

  const auto load_geometry = [this, &pose_descriptor](
                               const std::string & prefix, TargetGeometry & geometry) {
    const auto parameter = [this, &pose_descriptor, &prefix](
                             const std::string & name, double value) {
      return declare_parameter(prefix + "." + name, value, pose_descriptor);
    };
    geometry.board_width = parameter("board_width", geometry.board_width);
    geometry.board_height = parameter("board_height", geometry.board_height);
    geometry.digit_width = parameter("digit_width", geometry.digit_width);
    geometry.digit_height = parameter("digit_height", geometry.digit_height);
    geometry.margin_left = parameter("margin_left", geometry.margin_left);
    geometry.margin_right = parameter("margin_right", geometry.margin_right);
    geometry.margin_top = parameter("margin_top", geometry.margin_top);
    geometry.margin_bottom = parameter("margin_bottom", geometry.margin_bottom);
    geometry.validate();
  };
  load_geometry("geometry", geometry_);
  load_geometry("geometry.digit_1", pose_options_.number_geometries.at("1"));
  load_geometry("geometry.digit_7", pose_options_.number_geometries.at("7"));
  pose_options_.model_number_ids =
    declare_parameter("geometry.number_ids", pose_options_.model_number_ids, pose_descriptor);
  initDigitStabilization(pose_descriptor);
  initStabilization();
  FYT_WARN(
    "armor_detector",
    "Experimental digit {} PnP; verify physical accuracy, 2D temporal tracking {}",
    detector_->template_matcher ? "template" : "envelope",
    tracking_enabled_ ? "enabled" : "disabled");

  // Armors Publisher
  armors_pub_ = this->create_publisher<rm_interfaces::msg::Armors>(
    "armor_detector/armors", rclcpp::SensorDataQoS());
  timing_pub_ = this->create_publisher<rm_interfaces::msg::PipelineTiming>(
    "armor_detector/timing", rclcpp::SensorDataQoS().keep_last(1));
  preview_timing_pub_ = this->create_publisher<rm_interfaces::msg::PipelineTiming>(
    "armor_detector/preview_timing", rclcpp::SensorDataQoS().keep_last(1));

  // Transform initialize
  odom_frame_ = this->declare_parameter("target_frame", "odom");
  imu_to_camera_ = Eigen::Matrix3d::Identity();

  // Visualization Marker Publisher
  // See http://wiki.ros.org/rviz/DisplayTypes/Marker
  armor_marker_.ns = "armors";
  armor_marker_.action = visualization_msgs::msg::Marker::ADD;
  armor_marker_.type = visualization_msgs::msg::Marker::CUBE;
  armor_marker_.scale.x = 0.03;
  armor_marker_.scale.y = geometry_.board_width;
  armor_marker_.scale.z = geometry_.board_height;
  armor_marker_.color.a = 1.0;
  armor_marker_.color.r = 1.0;
  armor_marker_.lifetime = rclcpp::Duration::from_seconds(0.1);

  text_marker_.ns = "classification";
  text_marker_.action = visualization_msgs::msg::Marker::ADD;
  text_marker_.type = visualization_msgs::msg::Marker::TEXT_VIEW_FACING;
  text_marker_.scale.z = 0.1;
  text_marker_.color.a = 1.0;
  text_marker_.color.r = 1.0;
  text_marker_.color.g = 1.0;
  text_marker_.color.b = 1.0;
  text_marker_.lifetime = rclcpp::Duration::from_seconds(0.1);

  marker_pub_ =
    this->create_publisher<visualization_msgs::msg::MarkerArray>("armor_detector/marker", 10);

  // Debug Publishers
  debug_ = this->declare_parameter("debug", true);
  if (debug_) {
    createDebugPublishers();
  }
  // Debug param change moniter
  debug_param_sub_ = std::make_shared<rclcpp::ParameterEventHandler>(this);
  debug_cb_handle_ =
    debug_param_sub_->add_parameter_callback("debug", [this](const rclcpp::Parameter & p) {
      debug_ = p.as_bool();
      debug_ ? createDebugPublishers() : destroyDebugPublishers();
    });

  cam_info_sub_ = this->create_subscription<sensor_msgs::msg::CameraInfo>(
    "camera_info", rclcpp::SensorDataQoS(),
    [this](sensor_msgs::msg::CameraInfo::SharedPtr camera_info) {
      try {
        auto estimator = std::make_unique<ArmorPoseEstimator>(camera_info, geometry_);
        estimator->setOptions(pose_options_);
        estimator->enableBA(use_ba_);
        cv::Mat intrinsic(3, 3, CV_64F, camera_info->k.data());
        const cv::Mat distortion =
          camera_info->d.empty() ? cv::Mat()
                                 : cv::Mat(1, camera_info->d.size(), CV_64F, camera_info->d.data());
        if (detector_->template_matcher)
          detector_->template_matcher->setCameraModel(
            intrinsic, distortion,
            {static_cast<int>(camera_info->width), static_cast<int>(camera_info->height)});
        resetDigitTracking();
        cam_center_ = cv::Point2f(camera_info->k[2], camera_info->k[5]);
        cam_info_ = std::make_shared<sensor_msgs::msg::CameraInfo>(*camera_info);
        armor_pose_estimator_ = std::move(estimator);
        cam_info_sub_.reset();
      } catch (const std::exception & error) {
        FYT_ERROR("armor_detector", "Invalid camera/pose configuration: {}", error.what());
      }
    });

  img_sub_ = this->create_subscription<sensor_msgs::msg::Image>(
    "image_raw", rclcpp::SensorDataQoS().keep_last(1),
    std::bind(&ArmorDetectorNode::imageCallback, this, std::placeholders::_1));

  // target_sub_ = this->create_subscription<rm_interfaces::msg::Target>(
  //   "armor_solver/target",
  //   rclcpp::SensorDataQoS(),
  //   std::bind(&ArmorDetectorNode::targetCallback, this,
  //   std::placeholders::_1));

  tf2_buffer_ = std::make_shared<tf2_ros::Buffer>(this->get_clock());
  auto timer_interface = std::make_shared<tf2_ros::CreateTimerROS>(
    this->get_node_base_interface(), this->get_node_timers_interface());
  tf2_buffer_->setCreateTimerInterface(timer_interface);
  tf2_listener_ = std::make_shared<tf2_ros::TransformListener>(*tf2_buffer_);

  set_mode_srv_ = this->create_service<rm_interfaces::srv::SetMode>(
    "armor_detector/set_mode",
    std::bind(
      &ArmorDetectorNode::setModeCallback, this, std::placeholders::_1, std::placeholders::_2));

  heartbeat_ = HeartBeatPublisher::create(this);
}

ArmorDetectorNode::~ArmorDetectorNode()
{
  // Join before any image publisher, estimator or node state is destroyed.
  destroyDebugPublishers();
}

void ArmorDetectorNode::imageCallback(const sensor_msgs::msg::Image::ConstSharedPtr img_msg)
{
  const auto callback_start = SteadyClock::now();
  try {
    auto transform = tf2_buffer_->lookupTransform(
      odom_frame_, img_msg->header.frame_id, rclcpp::Time(img_msg->header.stamp),
      rclcpp::Duration::from_seconds(0.01));
    tf2::Quaternion quaternion;
    tf2::fromMsg(transform.transform.rotation, quaternion);
    const tf2::Matrix3x3 rotation(quaternion);
    for (int row = 0; row < 3; ++row)
      for (int column = 0; column < 3; ++column)
        imu_to_camera_(row, column) = rotation[row][column];
    camera_position_ << transform.transform.translation.x, transform.transform.translation.y,
      transform.transform.translation.z;
    detector_->setImageUp(
      {static_cast<float>(imu_to_camera_(2, 0)), static_cast<float>(imu_to_camera_(2, 1))});
  } catch (const tf2::TransformException & error) {
    RCLCPP_WARN_THROTTLE(
      get_logger(), *get_clock(), 2000, "Image TF unavailable: %s", error.what());
    return;
  }
  const auto tf_done = SteadyClock::now();
  CameraRotationContext camera_rotation;
  if (cam_info_ && img_msg->width == cam_info_->width && img_msg->height == cam_info_->height) {
    cv::Matx33d r_world_cam;
    for (int row = 0; row < 3; ++row)
      for (int column = 0; column < 3; ++column)
        r_world_cam(row, column) = imu_to_camera_(row, column);
    camera_rotation = makeCameraRotationContext(cam_info_->k, r_world_cam);
  }
  std::vector<Armor> armors;
  try {
    armors = detectArmors(img_msg, camera_rotation);
  } catch (const std::exception & error) {
    FYT_ERROR("armor_detector", "Invalid image: {}", error.what());
    return;
  }
  const auto detection_done = SteadyClock::now();
  const double stamp_seconds = rclcpp::Time(img_msg->header.stamp).seconds();
  // 阶段1：角点质量门（只读评估，识别链输出不变）；按策略生成 PnP 输入。
  std::vector<CornerGateResult> gate_results;
  std::vector<bool> gate_used;
  std::vector<Armor> pose_armors;
  std::vector<Armor> skipped_armors;
  std::vector<std::string> skipped_labels;
  if (corner_gate_) {
    gate_results = corner_gate_->evaluate(
      armors, stamp_seconds, {static_cast<int>(img_msg->width), static_cast<int>(img_msg->height)},
      img_msg->header.frame_id, camera_rotation);
    corner_gate_->commit(armors, gate_results, stamp_seconds);
    const auto indices =
      CornerGate::poseInputIndices(gate_results, corner_gate_->options().suspect_policy);
    gate_used.assign(armors.size(), false);
    pose_armors.reserve(indices.size());
    for (const size_t index : indices) {
      gate_used[index] = true;
      pose_armors.push_back(armors[index]);
    }
    for (size_t index = 0; index < armors.size(); ++index) {
      if (gate_used[index]) continue;
      skipped_armors.push_back(armors[index]);
      skipped_labels.emplace_back(cornerGateStatusName(gate_results[index].status));
    }
  } else {
    pose_armors = armors;
    gate_used.assign(armors.size(), true);
  }
  const auto gate_done = SteadyClock::now();

  // 阶段3：低延迟角点滤波。只对将要进 PnP 的 VALID 观测逐帧处理、用真实 dt，
  // 不等待未来帧、不做多帧窗口；绿框画滤波后四角，灰框画同帧原始四角。
  std::vector<Armor> raw_compare_armors;
  std::vector<int> stabilized_index;
  std::vector<StabilizedArmor> stabilized;
  if (corner_stabilizer_) {
    std::vector<size_t> pose_raw_index;
    pose_raw_index.reserve(pose_armors.size());
    for (size_t raw_index = 0; raw_index < armors.size(); ++raw_index) {
      if (gate_used[raw_index]) pose_raw_index.push_back(raw_index);
    }
    std::vector<bool> reset_flags(pose_armors.size(), false);
    for (size_t pose_index = 0; pose_index < pose_raw_index.size(); ++pose_index) {
      const size_t raw_index = pose_raw_index[pose_index];
      if (raw_index < gate_results.size() && gate_results[raw_index].forced_pass)
        reset_flags[pose_index] = true;
    }
    stabilized = corner_stabilizer_->update(
      pose_armors, reset_flags, stamp_seconds,
      {static_cast<int>(img_msg->width), static_cast<int>(img_msg->height)},
      img_msg->header.frame_id, camera_rotation);
    stabilized_index.assign(armors.size(), -1);
    for (size_t pose_index = 0; pose_index < stabilized.size(); ++pose_index) {
      raw_compare_armors.push_back(stabilized[pose_index].raw);
      if (pose_index < pose_raw_index.size())
        stabilized_index[pose_raw_index[pose_index]] = static_cast<int>(pose_index);
      pose_armors[pose_index] = stabilized[pose_index].armor;
    }
  } else {
    raw_compare_armors = pose_armors;
  }
  const auto filter_done = SteadyClock::now();

  armors_msg_.header = img_msg->header;
  armors_msg_.armors.clear();
  std::vector<ArmorOrientation> orientations;
  if (
    armor_pose_estimator_ && cam_info_ && img_msg->width == cam_info_->width &&
    img_msg->height == cam_info_->height) {
    detector_->debug_armors.pose_available = true;
    armors_msg_.armors = armor_pose_estimator_->extractArmorPoses(
      pose_armors, imu_to_camera_, camera_position_, stamp_seconds);
    orientations = armor_pose_estimator_->orientations();
  } else {
    RCLCPP_WARN_THROTTLE(
      get_logger(), *get_clock(), 2000,
      "PnP unavailable: check CameraInfo and original image dimensions");
  }
  const auto pnp_done = SteadyClock::now();

  // 阶段1：PnP 位姿连续性（只拦物理不可能的跳解，不修改 PnP 内部逻辑）。
  uint32_t continuity_rejected = 0;
  std::vector<uint8_t> pose_status(pose_armors.size(), 0);  // 0=PNP拒, 1=CONT拒, 2=实际发布
  for (const auto & orientation : orientations) {
    if (orientation.source_index < pose_status.size()) pose_status[orientation.source_index] = 1;
  }
  if (pose_continuity_ && !armors_msg_.armors.empty()) {
    const auto keep =
      pose_continuity_->filter(armors_msg_.armors, stamp_seconds, imu_to_camera_, camera_position_);
    if (keep.size() == armors_msg_.armors.size()) {
      rm_interfaces::msg::Armors filtered;
      filtered.header = armors_msg_.header;
      std::vector<ArmorOrientation> filtered_orientations;
      filtered_orientations.reserve(orientations.size());
      for (size_t index = 0; index < keep.size(); ++index) {
        if (!keep[index]) {
          ++continuity_rejected;
          continue;
        }
        filtered.armors.push_back(armors_msg_.armors[index]);
        if (index < orientations.size()) filtered_orientations.push_back(orientations[index]);
      }
      armors_msg_ = std::move(filtered);
      orientations = std::move(filtered_orientations);
    }
  }
  std::vector<Armor> published_pose_armors;
  published_pose_armors.reserve(orientations.size());
  for (auto & orientation : orientations) {
    if (orientation.source_index < pose_armors.size()) {
      pose_status[orientation.source_index] = 2;
      const size_t new_index = published_pose_armors.size();
      published_pose_armors.push_back(pose_armors[orientation.source_index]);
      orientation.source_index = new_index;
    }
  }
  for (size_t pose_index = 0; pose_index < pose_armors.size(); ++pose_index) {
    if (pose_status[pose_index] == 2) continue;
    skipped_armors.push_back(pose_armors[pose_index]);
    skipped_labels.emplace_back(pose_status[pose_index] == 0 ? "PNP" : "CONT");
  }
  const auto pose_done = SteadyClock::now();

  if (
    stabilization_pub_ && stabilization_pub_->get_subscription_count() > 0 &&
    (corner_gate_ || pose_continuity_ || corner_stabilizer_)) {
    publishStabilizationDebug(
      armors, gate_results, gate_used, stabilized, stabilized_index, continuity_rejected,
      static_cast<uint32_t>(pose_armors.size()), static_cast<uint32_t>(armors_msg_.armors.size()),
      img_msg->header);
  }

  // The control path completes before any drawing, resize, image encoding or markers.
  armors_pub_->publish(armors_msg_);
  const auto result_done = SteadyClock::now();
  const double result_age_ms =
    std::max(0.0, (this->now() - rclcpp::Time(img_msg->header.stamp)).seconds() * 1000);
  if (debug_ && armors_data_pub_ && armors_data_pub_->get_subscription_count() > 0) {
    auto & diagnostic = detector_->debug_armors;
    diagnostic.header = img_msg->header;
    diagnostic.selected_candidates = armors.size();
    diagnostic.pose_outputs = armors_msg_.armors.size();
    armors_data_pub_->publish(diagnostic);
  }
  if (timing_enabled_) {
    recordTiming(
      *detector_timings_,
      {milliseconds(callback_start, tf_done), milliseconds(tf_done, detection_done),
       milliseconds(detection_done, gate_done), milliseconds(gate_done, filter_done),
       milliseconds(filter_done, pnp_done), milliseconds(pnp_done, pose_done),
       milliseconds(pose_done, result_done), milliseconds(callback_start, result_done),
       result_age_ms},
      img_msg->header, rm_interfaces::msg::PipelineTiming::DETECTOR, timing_pub_);
  }

  if (!debug_ || !preview_worker_) return;
  const bool result_requested = result_img_pub_.getNumSubscribers() > 0;
  const bool binary_requested = binary_img_pub_.getNumSubscribers() > 0;
  const bool numbers_requested = number_img_pub_.getNumSubscribers() > 0;
  const bool markers_requested = marker_pub_->get_subscription_count() > 0;
  if (!result_requested && !binary_requested && !numbers_requested && !markers_requested) return;
  PreviewJob job;
  job.image = img_msg;
  // 预览绿框严格只画同时通过 PnP 与位姿连续性门、实际发布给下游 solver 的目标。
  job.armors = std::move(published_pose_armors);
  job.raw_armors = std::move(raw_compare_armors);
  job.show_raw_corners = show_raw_corners_;
  job.refine_used_corners = preview_refine_used_corners_;
  job.skipped_armors = std::move(skipped_armors);
  job.skipped_labels = std::move(skipped_labels);
  job.poses = armors_msg_;
  // Snapshot only immutable, same-frame data. The worker never reads detector/estimator state.
  job.orientations = orientations;
  job.camera_center = cam_center_;
  job.measured_tracks = measured_digit_tracks_;
  job.predicted_tracks = predicted_digit_tracks_;
  if (binary_requested) job.binary = detector_->binary_img;
  if (numbers_requested && !armors.empty()) job.numbers = detector_->numberImages();
  job.result_age_ms = result_age_ms;
  job.enqueued_seconds = steadySeconds();
  preview_worker_->submit(std::move(job));
}

void ArmorDetectorNode::recordTiming(
  performance::StageTimings & timings, const std::vector<double> & values,
  const std_msgs::msg::Header & header, uint8_t stage,
  const rclcpp::Publisher<rm_interfaces::msg::PipelineTiming>::SharedPtr & publisher,
  uint64_t replaced_frames)
{
  if (!timings.add(values) || !timings.ready(steadySeconds())) return;
  const auto snapshot = timings.take(steadySeconds());
  rm_interfaces::msg::PipelineTiming message;
  message.header = header;
  message.stage = stage;
  message.sample_count = snapshot.sample_count;
  message.window_seconds = snapshot.window_seconds;
  message.labels = snapshot.labels;
  message.mean_ms = snapshot.mean_ms;
  message.p95_ms = snapshot.p95_ms;
  message.max_ms = snapshot.max_ms;
  message.replaced_frames = replaced_frames;
  if (publisher) publisher->publish(message);
  std::ostringstream summary;
  for (size_t i = 0; i < snapshot.labels.size(); ++i)
    summary << snapshot.labels[i] << "=" << std::fixed << std::setprecision(2)
            << snapshot.mean_ms[i] << "/" << snapshot.p95_ms[i] << "ms ";
  RCLCPP_INFO(
    get_logger(), "%s timing n=%u mean/p95: %s(replaced=%llu)",
    stage == rm_interfaces::msg::PipelineTiming::PREVIEW ? "preview" : "detector",
    snapshot.sample_count, summary.str().c_str(), static_cast<unsigned long long>(replaced_frames));
}

void ArmorDetectorNode::renderPreview(PreviewJob job)
{
  if (!job.image || !samePreviewFrame(job.image->header, job.poses.header)) {
    RCLCPP_WARN_THROTTLE(
      get_logger(), *get_clock(), 2000, "Skipping preview with mismatched image/result headers");
    return;
  }
  const auto started = SteadyClock::now();
  const double queue_wait_ms = std::max(0.0, (steadySeconds() - job.enqueued_seconds) * 1000);
  const PreviewTransform transform(
    {static_cast<int>(job.image->width), static_cast<int>(job.image->height)},
    {preview_width_, preview_height_});
  cv::Mat result, binary, numbers;
  if (result_img_pub_.getNumSubscribers() > 0) {
    const auto original = cv_bridge::toCvShare(job.image, "rgb8");
    result = letterboxPreview(original->image, {preview_width_, preview_height_});
    if (result.data == original->image.data) result = result.clone();
    drawPreviewResults(result, job.armors, transform, job.refine_used_corners);
    if (job.show_raw_corners && !job.raw_armors.empty())
      drawSkippedCorners(result, job.raw_armors, {}, transform, "RAW");
    if (!job.skipped_armors.empty())
      drawSkippedCorners(result, job.skipped_armors, job.skipped_labels, transform);
    for (const auto & prediction : job.predicted_tracks) {
      if (
        !prediction.confirmed ||
        std::any_of(
          job.measured_tracks.begin(), job.measured_tracks.end(),
          [&](const TrackedDigit & measured) { return measured.track_id == prediction.track_id; }))
        continue;
      const auto & predicted = prediction.armor;
      for (int edge = 0; edge < 4; ++edge) {
        const auto a = transform.map(predicted.corners[edge]);
        const auto b = transform.map(predicted.corners[(edge + 1) % 4]);
        const double length = cv::norm(b - a);
        for (double distance = 0; length >= 1 && distance < length; distance += 12)
          drawPreviewLine(
            result, a + (b - a) * static_cast<float>(distance / length),
            a + (b - a) * static_cast<float>(std::min(distance + 6, length) / length),
            {255, 200, 0}, 1);
      }
      cv::putText(
        result, "PREDICTED T" + std::to_string(prediction.track_id),
        transform.map(predicted.center), cv::FONT_HERSHEY_SIMPLEX, 0.4, {255, 200, 0}, 1,
        cv::LINE_AA);
    }
    drawPreviewCircle(result, transform.map(job.camera_center), 3.5f, {255, 0, 0}, 1);
    std::ostringstream age;
    age << "Result age: " << std::fixed << std::setprecision(2) << job.result_age_ms << "ms";
    cv::putText(
      result, age.str(), transform.map({10, 30}), cv::FONT_HERSHEY_SIMPLEX, 0.65, {0, 255, 0}, 1,
      cv::LINE_AA);
  }
  marker_array_.markers.clear();
  armor_marker_.action = visualization_msgs::msg::Marker::ADD;
  text_marker_.action = visualization_msgs::msg::Marker::ADD;
  armor_marker_.id = text_marker_.id = 0;
  armor_marker_.header = text_marker_.header = job.poses.header;
  for (size_t i = 0; i < job.poses.armors.size(); ++i) {
    const auto & armor = job.poses.armors[i];
    armor_marker_.pose = armor.pose;
    ++armor_marker_.id;
    text_marker_.pose.position = armor.pose.position;
    ++text_marker_.id;
    text_marker_.pose.position.y -= 0.1;
    text_marker_.text = armor.number;
    if (i < job.orientations.size()) {
      const auto & orientation = job.orientations[i];
      std::ostringstream label;
      label << armorDirectionName(orientation.direction) << " " << std::showpos << std::fixed
            << std::setprecision(1) << orientation.relative_yaw_deg << "deg q=" << std::noshowpos
            << std::setprecision(2) << orientation.confidence << " range="
            << std::sqrt(
                 armor.pose.position.x * armor.pose.position.x +
                 armor.pose.position.y * armor.pose.position.y +
                 armor.pose.position.z * armor.pose.position.z)
            << "m";
      text_marker_.text += " " + label.str();
      if (!result.empty() && orientation.source_index < job.armors.size()) {
        const auto center = transform.map(job.armors[orientation.source_index].center);
        const cv::Point origin(
          std::clamp(static_cast<int>(center.x) - 60, 0, std::max(0, result.cols - 320)),
          std::clamp(static_cast<int>(center.y) + 30, 20, std::max(20, result.rows - 5)));
        const cv::Scalar color = orientation.direction == ArmorDirection::UNKNOWN
                                   ? cv::Scalar(255, 180, 0)
                                   : cv::Scalar(0, 255, 0);
        cv::putText(
          result, label.str(), origin, cv::FONT_HERSHEY_SIMPLEX, 0.4, color, 1, cv::LINE_AA);
      }
    }
    marker_array_.markers.push_back(armor_marker_);
    marker_array_.markers.push_back(text_marker_);
  }
  if (!job.binary.empty() && binary_img_pub_.getNumSubscribers() > 0) binary = job.binary;
  if (!job.numbers.empty() && number_img_pub_.getNumSubscribers() > 0)
    cv::vconcat(job.numbers, numbers);
  const auto render_done = SteadyClock::now();
  if (!result.empty())
    result_img_pub_.publish(cv_bridge::CvImage(job.image->header, "rgb8", result).toImageMsg());
  if (!binary.empty())
    binary_img_pub_.publish(cv_bridge::CvImage(job.image->header, "mono8", binary).toImageMsg());
  if (!numbers.empty())
    number_img_pub_.publish(cv_bridge::CvImage(job.image->header, "mono8", numbers).toImageMsg());
  if (marker_pub_->get_subscription_count() > 0) {
    using Marker = visualization_msgs::msg::Marker;
    if (job.poses.armors.empty()) {
      armor_marker_.action = Marker::DELETEALL;
      marker_array_.markers.push_back(armor_marker_);
    }
    marker_pub_->publish(marker_array_);
  }
  const auto published = SteadyClock::now();
  if (timing_enabled_) {
    const double frame_age_ms =
      std::max(0.0, (this->now() - rclcpp::Time(job.image->header.stamp)).seconds() * 1000);
    recordTiming(
      *preview_timings_,
      {queue_wait_ms, milliseconds(started, render_done), milliseconds(render_done, published),
       frame_age_ms},
      job.image->header, rm_interfaces::msg::PipelineTiming::PREVIEW, preview_timing_pub_,
      preview_worker_->replaced());
  }
}

std::unique_ptr<Detector> ArmorDetectorNode::initDetector()
{
  DigitParams params;
  params.foreground_mode = declare_parameter("digit.foreground_mode", params.foreground_mode);
  params.value_min = declare_parameter("digit.value_min", params.value_min);
  params.saturation_max = declare_parameter("digit.saturation_max", params.saturation_max);
  params.color_difference_min =
    declare_parameter("digit.color_difference_min", params.color_difference_min);
  params.color_close_kernel =
    declare_parameter("digit.color_close_kernel", params.color_close_kernel);
  params.color_seed_ratio = declare_parameter("digit.color_seed_ratio", params.color_seed_ratio);
  params.local_seed_enabled =
    declare_parameter("digit.local_seed_enabled", params.local_seed_enabled);
  params.local_seed_radius_px =
    declare_parameter("digit.local_seed_radius_px", params.local_seed_radius_px);
  params.gravity_aligned_box = declare_parameter("digit.gravity_aligned_box", true);
  params.min_area = declare_parameter("digit.min_area", params.min_area);
  params.min_side = declare_parameter("digit.min_side", params.min_side);
  params.max_candidates = declare_parameter("digit.max_candidates", params.max_candidates);
  params.max_area_fraction = declare_parameter("digit.max_area_fraction", params.max_area_fraction);
  params.max_aspect_ratio = declare_parameter("digit.max_aspect_ratio", params.max_aspect_ratio);
  params.allowed_numbers = declare_parameter("digit.allowed_numbers", params.allowed_numbers);
  params.min_fill_ratio = declare_parameter("digit.min_fill_ratio", params.min_fill_ratio);
  params.max_fill_ratio = declare_parameter("digit.max_fill_ratio", params.max_fill_ratio);
  params.min_number_aspect_ratio =
    declare_parameter("digit.min_number_aspect_ratio", params.min_number_aspect_ratio);
  params.min_number_1_aspect_ratio =
    declare_parameter("digit.min_number_1_aspect_ratio", params.min_number_1_aspect_ratio);
  params.max_number_aspect_ratio =
    declare_parameter("digit.max_number_aspect_ratio", params.max_number_aspect_ratio);
  params.max_number_7_aspect_ratio =
    declare_parameter("digit.max_number_7_aspect_ratio", params.max_number_7_aspect_ratio);
  params.led_physical_check_enabled = declare_parameter("digit.led_physical_check_enabled", true);
  params.led_core_diff_p75_min =
    declare_parameter("digit.led_core_diff_p75_min", params.led_core_diff_p75_min);
  params.led_border_v_median_max =
    declare_parameter("digit.led_border_v_median_max", params.led_border_v_median_max);
  params.led_min_contrast = declare_parameter("digit.led_min_contrast", params.led_min_contrast);
  const int color = declare_parameter("detect_color", 1);
  auto detector =
    std::make_unique<Detector>(params, color == 0 ? EnemyColor::RED : EnemyColor::BLUE);

  // Init classifier
  namespace fs = std::filesystem;
  rcl_interfaces::msg::ParameterDescriptor classifier_descriptor;
  classifier_descriptor.read_only = true;
  fs::path model_path = utils::URLResolver::getResolvedPath(declare_parameter(
    "classifier_model", "package://armor_detector/model/lenet_led.onnx", classifier_descriptor));
  fs::path label_path = utils::URLResolver::getResolvedPath(declare_parameter(
    "classifier_labels", "package://armor_detector/model/label_led.txt", classifier_descriptor));
  FYT_ASSERT_MSG(
    fs::exists(model_path) && fs::exists(label_path), model_path.string() + " Not Found!");

  double threshold = this->declare_parameter("classifier_threshold", 0.75);
  if (!std::isfinite(threshold) || threshold < 0 || threshold > 1)
    throw std::invalid_argument("Classifier threshold must be in [0,1]");
  std::vector<std::string> ignore_classes =
    this->declare_parameter("ignore_classes", std::vector<std::string>{"negative"});
  const int64_t candidate_batch_size =
    declare_parameter("classifier_batch_size", int64_t{3}, classifier_descriptor);
  if (candidate_batch_size < 1 || candidate_batch_size > 3)
    throw std::invalid_argument("classifier_batch_size must be in [1,3]");
  detector->classifier = std::make_unique<NumberClassifier>(
    model_path, label_path, threshold, ignore_classes, static_cast<size_t>(candidate_batch_size));
  detector->classifier->deskew_enabled =
    declare_parameter("classifier_deskew", true, classifier_descriptor);
  detector->classifier_upright_only = declare_parameter("classifier_upright_only", true);
  detector->angle_rescue_enabled =
    declare_parameter("angle_rescue.enabled", true, classifier_descriptor);

  // Set dynamic parameter callback
  on_set_parameters_callback_handle_ = this->add_on_set_parameters_callback(
    std::bind(&ArmorDetectorNode::onSetParameters, this, std::placeholders::_1));

  return detector;
}

void ArmorDetectorNode::initDigitStabilization(
  const rcl_interfaces::msg::ParameterDescriptor & descriptor)
{
  const auto parameter = [this, &descriptor](const std::string & name, auto value) {
    return declare_parameter(name, value, descriptor);
  };
  const auto integer = [this, &descriptor](const std::string & name, int value) {
    const auto declared = declare_parameter(name, static_cast<int64_t>(value), descriptor);
    if (declared < std::numeric_limits<int>::min() || declared > std::numeric_limits<int>::max())
      throw std::invalid_argument(name + " is outside the supported integer range");
    return static_cast<int>(declared);
  };
  preview_width_ = integer("preview.width", preview_width_);
  preview_height_ = integer("preview.height", preview_height_);
  preview_max_fps_ = parameter("preview.max_fps", preview_max_fps_);
  timing_enabled_ = parameter("timing.enabled", timing_enabled_);
  timing_interval_ = parameter("timing.interval", timing_interval_);
  if (!std::isfinite(timing_interval_) || timing_interval_ < 0.5 || timing_interval_ > 60)
    throw std::invalid_argument("Timing interval must be in [0.5,60] seconds");
  detector_timings_ = std::make_unique<performance::StageTimings>(
    std::vector<std::string>{
      "tf_ms", "detect_ms", "gate_ms", "filter_ms", "pnp_ms", "pnp_guard_ms", "armors_publish_ms",
      "callback_to_result_ms", "result_frame_age_ms"},
    timing_interval_);
  if (
    preview_width_ != 1280 || preview_height_ != 720 || !std::isfinite(preview_max_fps_) ||
    preview_max_fps_ < 0 || (preview_max_fps_ > 0 && preview_max_fps_ < 1) ||
    preview_max_fps_ > 120)
    throw std::invalid_argument("Preview must be 1280x720; frame rate must be 0 or [1,120]");
  const bool registration_enabled = parameter("registration.enabled", false);
  tracking_enabled_ = parameter("tracking.enabled", false);
  selection_enabled_ = parameter("selection.enabled", true);
  SingleTargetOptions selection;
  selection.min_observations = integer("selection.min_observations", selection.min_observations);
  selection.confirm_time = parameter("selection.confirm_time", selection.confirm_time);
  selection.lost_timeout = parameter("selection.lost_timeout", selection.lost_timeout);
  selection.center_gate_scale =
    parameter("selection.center_gate_scale", selection.center_gate_scale);
  selection.center_gate_px = parameter("selection.center_gate_px", selection.center_gate_px);
  selection.max_scale_ratio = parameter("selection.max_scale_ratio", selection.max_scale_ratio);
  selection.ambiguity_margin = parameter("selection.ambiguity_margin", selection.ambiguity_margin);
  selection.motion_enabled = parameter("selection.motion_enabled", selection.motion_enabled);
  selection.prediction_horizon =
    parameter("selection.prediction_horizon", selection.prediction_horizon);
  selection.recovery_timeout = parameter("selection.recovery_timeout", selection.recovery_timeout);
  selection.max_prediction_scale =
    parameter("selection.max_prediction_scale", selection.max_prediction_scale);
  selection.measurement_noise_px =
    parameter("selection.measurement_noise_px", selection.measurement_noise_px);
  selection.acceleration_noise =
    parameter("selection.acceleration_noise", selection.acceleration_noise);
  const int max_targets = integer("selection.max_targets", 3);
  target_selector_ = std::make_unique<MultiTargetSelector>(selection, max_targets);
  detector_->template_number = parameter("registration.number_id", std::string("3"));
  if (
    registration_enabled &&
    std::find(
      pose_options_.model_number_ids.begin(), pose_options_.model_number_ids.end(),
      detector_->template_number) == pose_options_.model_number_ids.end())
    throw std::invalid_argument("registration.number_id must have a configured geometry model");
  const auto template_path = parameter(
    "registration.template_path", std::string("package://armor_detector/docs/digit_3.png"));
  const auto coordinates = parameter(
    "registration.reference_corners", std::vector<double>{0, 356, 0, 0, 219, 0, 219, 356});
  if (registration_enabled && coordinates.size() != 8)
    throw std::invalid_argument(
      "registration.reference_corners must contain BL/TL/TR/BR x,y pairs");
  MatcherOptions matcher;
  matcher.max_working_side = integer("registration.max_working_side", matcher.max_working_side);
  matcher.iterations = integer("registration.iterations", matcher.iterations);
  matcher.min_ecc = parameter("registration.min_ecc", matcher.min_ecc);
  matcher.min_iou = parameter("registration.min_iou", matcher.min_iou);
  matcher.min_foreground_precision =
    parameter("registration.min_foreground_precision", matcher.min_foreground_precision);
  matcher.min_foreground_recall =
    parameter("registration.min_foreground_recall", matcher.min_foreground_recall);
  matcher.max_contour_distance_fraction =
    parameter("registration.max_contour_distance_fraction", matcher.max_contour_distance_fraction);
  matcher.min_quadrant_support =
    parameter("registration.min_quadrant_support", matcher.min_quadrant_support);
  detector_->registration_max_candidates = integer("registration.max_candidates", 8);
  if (detector_->registration_max_candidates < 1 || detector_->registration_max_candidates > 64)
    throw std::invalid_argument("registration.max_candidates must be in [1,64]");
  if (registration_enabled) {
    const auto image = cv::imread(utils::URLResolver::getResolvedPath(template_path).string());
    if (image.empty()) throw std::invalid_argument("Cannot load glyph template: " + template_path);
    cv::Mat rgb;
    cv::cvtColor(image, rgb, cv::COLOR_BGR2RGB);
    // The reference is an upright white glyph, independent of runtime enemy color.
    Detector reference_detector;
    GlyphReference reference;
    reference.mask = reference_detector.preprocessImage(rgb);
    for (int point = 0; point < 4; ++point)
      reference.reference_corners[point] = {
        static_cast<float>(coordinates[2 * point]), static_cast<float>(coordinates[2 * point + 1])};
    detector_->template_matcher = std::make_unique<DigitTemplateMatcher>(reference, matcher);
  }

  DigitTrackOptions tracking;
  tracking.min_observations = integer("tracking.min_observations", tracking.min_observations);
  tracking.confirm_time = parameter("tracking.confirm_time", tracking.confirm_time);
  tracking.loss_timeout = parameter("tracking.loss_timeout", tracking.loss_timeout);
  tracking.reset_gap = parameter("tracking.reset_gap", tracking.reset_gap);
  tracking.center_gate_px = parameter("tracking.center_gate_px", tracking.center_gate_px);
  tracking.center_gate_scale = parameter("tracking.center_gate_scale", tracking.center_gate_scale);
  tracking.max_scale_ratio = parameter("tracking.max_scale_ratio", tracking.max_scale_ratio);
  tracking.corner_gate_scale = parameter("tracking.corner_gate_scale", tracking.corner_gate_scale);
  tracking.ambiguity_margin = parameter("tracking.ambiguity_margin", tracking.ambiguity_margin);
  tracking.prediction_horizon =
    parameter("tracking.prediction_horizon", tracking.prediction_horizon);
  search_padding_ = parameter("tracking.search_padding", search_padding_);
  full_search_interval_ = parameter("tracking.full_search_interval", full_search_interval_);
  if (
    !std::isfinite(search_padding_) || search_padding_ < 1.2 || search_padding_ > 6 ||
    !std::isfinite(full_search_interval_) || full_search_interval_ < 0.03 ||
    full_search_interval_ > 5)
    throw std::invalid_argument("Invalid tracking search padding or full-search interval");
  digit_tracker_ = std::make_unique<DigitTracker>(tracking);
}

void ArmorDetectorNode::initStabilization()
{
  rcl_interfaces::msg::ParameterDescriptor descriptor;
  descriptor.read_only = true;
  descriptor.description =
    "Stage1 corner gate / PnP pose continuity; change YAML and restart detector";
  const auto parameter = [this, &descriptor](const std::string & name, auto value) {
    return declare_parameter("stabilization." + name, value, descriptor);
  };

  CornerGateOptions gate;
  gate.enabled = parameter("corner_gate_enabled", gate.enabled);
  gate.suspect_policy = parameter("suspect_policy", gate.suspect_policy);
  gate.min_edge_px = parameter("gate_min_edge_px", gate.min_edge_px);
  gate.min_area_px = parameter("gate_min_area_px", gate.min_area_px);
  gate.border_tolerance_px = parameter("gate_border_tolerance_px", gate.border_tolerance_px);
  gate.max_dt_s = parameter("gate_max_dt_s", gate.max_dt_s);
  gate.history_timeout_s = parameter("gate_history_timeout_s", gate.history_timeout_s);
  gate.max_single_corner_residual_ratio =
    parameter("gate_max_single_corner_residual_ratio", gate.max_single_corner_residual_ratio);
  gate.single_corner_median_multiplier =
    parameter("gate_single_corner_median_multiplier", gate.single_corner_median_multiplier);
  gate.max_edge_change_ratio = parameter("gate_max_edge_change_ratio", gate.max_edge_change_ratio);
  gate.max_area_change_ratio = parameter("gate_max_area_change_ratio", gate.max_area_change_ratio);
  gate.center_gate_px = parameter("gate_center_gate_px", gate.center_gate_px);
  gate.center_gate_scale = parameter("gate_center_gate_scale", gate.center_gate_scale);
  gate.ambiguity_margin = parameter("gate_ambiguity_margin", gate.ambiguity_margin);
  gate.max_consecutive_rejections = static_cast<int>(parameter(
    "gate_max_consecutive_rejections", static_cast<int64_t>(gate.max_consecutive_rejections)));

  CornerStabilizerOptions filter;
  filter.enabled = parameter("corner_filter_enabled", filter.enabled);
  filter.tau_static_ms = parameter("filter_tau_static_ms", filter.tau_static_ms);
  filter.tau_shape_static_ms = parameter("filter_tau_shape_static_ms", filter.tau_shape_static_ms);
  filter.tau_fast_ms = parameter("filter_tau_fast_ms", filter.tau_fast_ms);
  filter.speed_low_diag_per_s =
    parameter("filter_speed_low_diag_per_s", filter.speed_low_diag_per_s);
  filter.speed_high_diag_per_s =
    parameter("filter_speed_high_diag_per_s", filter.speed_high_diag_per_s);
  filter.reset_gap_s = parameter("filter_reset_gap_s", filter.reset_gap_s);
  filter.max_lag_ratio = parameter("filter_max_lag_ratio", filter.max_lag_ratio);
  filter.rot_ref_rad_s = parameter("filter_rot_ref_rad_s", filter.rot_ref_rad_s);
  filter.scale_ref_per_s = parameter("filter_scale_ref_per_s", filter.scale_ref_per_s);
  filter.aspect_ref_per_s = parameter("filter_aspect_ref_per_s", filter.aspect_ref_per_s);
  filter.motion_filter_tau_ms =
    parameter("filter_motion_filter_tau_ms", filter.motion_filter_tau_ms);
  filter.hold_px = parameter("filter_hold_px", filter.hold_px);
  show_raw_corners_ = parameter("show_raw_corners", show_raw_corners_);
  preview_refine_used_corners_ =
    parameter("preview_refine_used_corners", preview_refine_used_corners_);

  PoseContinuityOptions continuity;
  continuity.enabled = parameter("pnp_continuity_enabled", continuity.enabled);
  continuity.max_dt_s = parameter("pnp_max_dt_s", continuity.max_dt_s);
  continuity.max_position_step_m =
    parameter("pnp_max_position_step_m", continuity.max_position_step_m);
  continuity.max_speed_mps = parameter("pnp_max_speed_mps", continuity.max_speed_mps);
  continuity.max_yaw_step_deg = parameter("pnp_max_yaw_step_deg", continuity.max_yaw_step_deg);
  continuity.max_yaw_rate_deg_s =
    parameter("pnp_max_yaw_rate_deg_s", continuity.max_yaw_rate_deg_s);
  continuity.max_consecutive_rejections = static_cast<int>(parameter(
    "pnp_max_consecutive_rejections", static_cast<int64_t>(continuity.max_consecutive_rejections)));

  gate.validate();
  filter.validate();
  continuity.validate();
  const bool gate_enabled = gate.enabled;
  const bool filter_enabled = filter.enabled;
  const bool continuity_enabled = continuity.enabled;
  corner_gate_ = gate_enabled ? std::make_unique<CornerGate>(gate) : nullptr;
  corner_stabilizer_ = filter_enabled ? std::make_unique<CornerStabilizer>(filter) : nullptr;
  pose_continuity_ =
    continuity_enabled ? std::make_unique<PoseContinuityGate>(continuity) : nullptr;
  stabilization_pub_ = this->create_publisher<rm_interfaces::msg::DebugStabilization>(
    "armor_detector/debug_stabilization", 10);
  FYT_INFO(
    "armor_detector",
    "Stabilization: corner gate {}, corner filter {}, PnP continuity {}; suspect policy {}; "
    "raw corner overlay {}; preview refine {}",
    gate_enabled ? "on" : "off", filter_enabled ? "on" : "off", continuity_enabled ? "on" : "off",
    gate.suspect_policy, show_raw_corners_ ? "on" : "off",
    preview_refine_used_corners_ ? "on" : "off");
}

void ArmorDetectorNode::publishStabilizationDebug(
  const std::vector<Armor> & armors, const std::vector<CornerGateResult> & gate_results,
  const std::vector<bool> & used, const std::vector<StabilizedArmor> & stabilized,
  const std::vector<int> & stabilized_index, uint32_t continuity_rejected, uint32_t pnp_inputs,
  uint32_t pnp_outputs, const std_msgs::msg::Header & header)
{
  rm_interfaces::msg::DebugStabilization message;
  message.header = header;
  message.corner_gate_enabled = corner_gate_ != nullptr;
  message.corner_filter_enabled = corner_stabilizer_ != nullptr;
  message.pnp_continuity_enabled = pose_continuity_ != nullptr;
  message.continuity_rejected = continuity_rejected;
  if (corner_stabilizer_) {
    const auto & diagnostic = corner_stabilizer_->diagnostic();
    message.filter_applied = diagnostic.filtered;
    message.filter_passthrough = diagnostic.passed_through;
    message.filter_reset = diagnostic.reset;
    message.filter_fallback = diagnostic.fallback;
  }
  message.pnp_inputs = pnp_inputs;
  message.pnp_outputs = pnp_outputs;
  if (corner_gate_) {
    const auto & diagnostic = corner_gate_->diagnostic();
    message.gate_valid = diagnostic.valid;
    message.gate_suspect = diagnostic.suspect;
    message.gate_invalid = diagnostic.invalid;
    message.gate_no_history = diagnostic.no_history;
    message.gate_ambiguous = diagnostic.ambiguous;
  }
  message.targets.reserve(armors.size());
  for (size_t index = 0; index < armors.size(); ++index) {
    rm_interfaces::msg::StabilizationTarget target;
    target.number = armors[index].number;
    target.used_in_pose = index < used.size() && used[index];
    if (index < gate_results.size()) {
      const auto & result = gate_results[index];
      target.status = static_cast<uint8_t>(result.status);
      target.reason_bits = result.reason_bits;
      target.history_used = result.history_used;
      target.ambiguous = result.ambiguous;
      target.track_age = result.track_age;
      target.corner_residual_ratio = result.corner_residual_ratio;
      target.edge_change_ratio = result.edge_change_ratio;
      target.area_change_ratio = result.area_change_ratio;
      target.center_error = result.center_error;
    }
    if (
      index < stabilized_index.size() && stabilized_index[index] >= 0 &&
      static_cast<size_t>(stabilized_index[index]) < stabilized.size()) {
      const auto & filtered = stabilized[static_cast<size_t>(stabilized_index[index])];
      target.filtered = filtered.filtered;
      target.filter_reset = filtered.reset;
      target.filter_fallback = filtered.fallback;
      target.filter_alpha = filtered.alpha;
      target.filter_lag_px = filtered.lag_px;
      target.filter_track_age = filtered.track_age;
    }
    for (size_t corner = 0; corner < 4; ++corner) {
      target.raw_corners[2 * corner] = armors[index].corners[corner].x;
      target.raw_corners[2 * corner + 1] = armors[index].corners[corner].y;
    }
    if (
      index < stabilized_index.size() && stabilized_index[index] >= 0 &&
      static_cast<size_t>(stabilized_index[index]) < stabilized.size()) {
      const auto & used = stabilized[static_cast<size_t>(stabilized_index[index])].armor;
      for (size_t corner = 0; corner < 4; ++corner) {
        target.used_corners[2 * corner] = used.corners[corner].x;
        target.used_corners[2 * corner + 1] = used.corners[corner].y;
      }
    }
    message.targets.push_back(std::move(target));
  }
  stabilization_pub_->publish(message);
}

void ArmorDetectorNode::resetDigitTracking()
{
  if (digit_tracker_) digit_tracker_->reset();
  if (target_selector_) target_selector_->reset();
  if (corner_gate_) corner_gate_->reset();
  if (corner_stabilizer_) corner_stabilizer_->reset();
  if (pose_continuity_) pose_continuity_->reset();
  measured_digit_tracks_.clear();
  predicted_digit_tracks_.clear();
  last_full_search_stamp_ = previous_image_stamp_ = 0;
  previous_image_size_ = {};
  previous_image_frame_.clear();
}

std::vector<Armor> ArmorDetectorNode::detectArmors(
  const sensor_msgs::msg::Image::ConstSharedPtr & img_msg,
  const CameraRotationContext & camera_rotation)
{
  // Convert ROS img to cv::Mat
  auto img = cv_bridge::toCvShare(img_msg, "rgb8")->image;

  std::vector<Armor> armors;
  if (!tracking_enabled_) {
    // Previous per-frame route: classify the cropped component, obtain the
    // semantic envelope corners, and send only this frame's measurements on.
    measured_digit_tracks_.clear();
    predicted_digit_tracks_.clear();
    armors = detector_->detect(img);
  } else {
    const double stamp = rclcpp::Time(img_msg->header.stamp).seconds();
    if (
      stamp <= previous_image_stamp_ || previous_image_size_ != img.size() ||
      previous_image_frame_ != img_msg->header.frame_id)
      resetDigitTracking();
    previous_image_stamp_ = stamp;
    previous_image_size_ = img.size();
    previous_image_frame_ = img_msg->header.frame_id;
    auto predictions = digit_tracker_->predictions(stamp);
    std::vector<Armor> seeds;
    for (const auto & prediction : predictions) seeds.push_back(prediction.armor);
    cv::Rect search_region;
    const bool full_search = predictions.empty() || last_full_search_stamp_ <= 0 ||
                             stamp - last_full_search_stamp_ >= full_search_interval_;
    if (full_search) {
      last_full_search_stamp_ = stamp;
    } else {
      // One bounded union keeps candidate coordinates in the original image.
      for (const auto & prediction : predictions) {
        const auto bounds = cv::boundingRect(prediction.armor.landmarks());
        const double dx = std::max(16.0, bounds.width * (search_padding_ - 1) / 2);
        const double dy = std::max(16.0, bounds.height * (search_padding_ - 1) / 2);
        const int left = static_cast<int>(std::max(0.0, std::floor(bounds.x - dx)));
        const int top = static_cast<int>(std::max(0.0, std::floor(bounds.y - dy)));
        const int right =
          static_cast<int>(std::min<double>(img.cols, std::ceil(bounds.br().x + dx)));
        const int bottom =
          static_cast<int>(std::min<double>(img.rows, std::ceil(bounds.br().y + dy)));
        if (right > left && bottom > top) {
          const cv::Rect region(left, top, right - left, bottom - top);
          search_region = search_region.empty() ? region : (search_region | region);
        }
      }
    }
    const auto candidates = detector_->detect(img, search_region, seeds);
    measured_digit_tracks_ =
      digit_tracker_->update(candidates, stamp, img.size(), img_msg->header.frame_id);
    predicted_digit_tracks_ = digit_tracker_->predictions(stamp);
    for (const auto & track : measured_digit_tracks_) {
      armors.push_back(track.armor);
      armors.back().classfication_result += " T" + std::to_string(track.track_id);
    }
  }
  if (selection_enabled_) {
    armors = target_selector_->select(
      armors, rclcpp::Time(img_msg->header.stamp).seconds(), img.size(), img_msg->header.frame_id,
      camera_rotation);
    const auto & selection = target_selector_->diagnostic();
    auto & diagnostic = detector_->debug_armors;
    diagnostic.selection_status = selection.status;
    diagnostic.selection_prediction_used = selection.prediction_used;
    diagnostic.selection_resumed = selection.resumed;
    diagnostic.selection_lock_retained = selection.lock_retained;
    diagnostic.selection_age = selection.age;
    diagnostic.selection_valid_candidates = selection.valid_candidates;
    diagnostic.selection_association_rejections = selection.association_rejections;
  }

  return armors;
}

rcl_interfaces::msg::SetParametersResult ArmorDetectorNode::onSetParameters(
  std::vector<rclcpp::Parameter> parameters)
{
  rcl_interfaces::msg::SetParametersResult result;
  result.successful = true;
  auto updated = detector_->digit_params;
  double threshold = detector_->classifier->threshold;
  bool upright_only = detector_->classifier_upright_only;
  auto color = detector_->detect_color;
  bool reset_tracking = false;
  try {
    for (const auto & param : parameters) {
      const auto & name = param.get_name();
      if (
        name.rfind("digit.", 0) == 0 || name == "detect_color" || name == "classifier_threshold" ||
        name == "classifier_upright_only")
        reset_tracking = true;
      if (name == "detect_color") {
        const auto value = param.as_int();
        if (value != 0 && value != 1) throw std::invalid_argument("detect_color must be 0 or 1");
        color = value == 0 ? EnemyColor::RED : EnemyColor::BLUE;
      } else if (name == "classifier_threshold")
        threshold = param.as_double();
      else if (name == "classifier_upright_only")
        upright_only = param.as_bool();
      else if (name == "digit.foreground_mode")
        updated.foreground_mode = param.as_string();
      else if (name == "digit.value_min")
        updated.value_min = checkedInteger(param);
      else if (name == "digit.saturation_max")
        updated.saturation_max = checkedInteger(param);
      else if (name == "digit.color_difference_min")
        updated.color_difference_min = checkedInteger(param);
      else if (name == "digit.color_close_kernel")
        updated.color_close_kernel = checkedInteger(param);
      else if (name == "digit.color_seed_ratio")
        updated.color_seed_ratio = param.as_double();
      else if (name == "digit.local_seed_enabled")
        updated.local_seed_enabled = param.as_bool();
      else if (name == "digit.local_seed_radius_px")
        updated.local_seed_radius_px = checkedInteger(param);
      else if (name == "digit.gravity_aligned_box")
        updated.gravity_aligned_box = param.as_bool();
      else if (name == "digit.min_area")
        updated.min_area = checkedInteger(param);
      else if (name == "digit.min_side")
        updated.min_side = checkedInteger(param);
      else if (name == "digit.max_candidates")
        updated.max_candidates = checkedInteger(param);
      else if (name == "digit.max_area_fraction")
        updated.max_area_fraction = param.as_double();
      else if (name == "digit.max_aspect_ratio")
        updated.max_aspect_ratio = param.as_double();
      else if (name == "digit.allowed_numbers")
        updated.allowed_numbers = param.as_string_array();
      else if (name == "digit.min_fill_ratio")
        updated.min_fill_ratio = param.as_double();
      else if (name == "digit.max_fill_ratio")
        updated.max_fill_ratio = param.as_double();
      else if (name == "digit.min_number_aspect_ratio")
        updated.min_number_aspect_ratio = param.as_double();
      else if (name == "digit.min_number_1_aspect_ratio")
        updated.min_number_1_aspect_ratio = param.as_double();
      else if (name == "digit.max_number_aspect_ratio")
        updated.max_number_aspect_ratio = param.as_double();
      else if (name == "digit.max_number_7_aspect_ratio")
        updated.max_number_7_aspect_ratio = param.as_double();
      else if (name == "digit.led_physical_check_enabled")
        updated.led_physical_check_enabled = param.as_bool();
      else if (name == "digit.led_core_diff_p75_min")
        updated.led_core_diff_p75_min = checkedInteger(param);
      else if (name == "digit.led_border_v_median_max")
        updated.led_border_v_median_max = checkedInteger(param);
      else if (name == "digit.led_min_contrast")
        updated.led_min_contrast = checkedInteger(param);
    }
    updated.validate();
    if (!std::isfinite(threshold) || threshold < 0 || threshold > 1)
      throw std::invalid_argument("Classifier threshold must be in [0,1]");
    detector_->digit_params = updated;
    detector_->detect_color = color;
    detector_->classifier->threshold = threshold;
    detector_->classifier_upright_only = upright_only;
    if (reset_tracking) resetDigitTracking();
  } catch (const std::exception & error) {
    result.successful = false;
    result.reason = error.what();
  }
  return result;
}

// void ArmorDetectorNode::targetCallback(const
// rm_interfaces::msg::Target::SharedPtr target_msg) {
//   if (target_msg->tracking) {
//     tracked_target_ = target_msg;
//   } else {
//     tracked_target_ = nullptr;
//     if (!tracked_armors_.empty()) {
//       tracked_armors_.clear();
//     }
//   }
// }

void ArmorDetectorNode::createDebugPublishers() noexcept
{
  if (preview_worker_) return;
  armors_data_pub_ =
    this->create_publisher<rm_interfaces::msg::DebugArmors>("armor_detector/debug_armors", 10);
  if (!this->has_parameter("armor_detector.result_img.jpeg_quality"))
    this->declare_parameter("armor_detector.result_img.jpeg_quality", 50);
  if (!this->has_parameter("armor_detector.binary_img.jpeg_quality"))
    this->declare_parameter("armor_detector.binary_img.jpeg_quality", 50);
  auto preview_qos = rmw_qos_profile_default;
  preview_qos.depth = 1;
  binary_img_pub_ =
    image_transport::create_publisher(this, "armor_detector/binary_img", preview_qos);
  number_img_pub_ =
    image_transport::create_publisher(this, "armor_detector/number_img", preview_qos);
  result_img_pub_ =
    image_transport::create_publisher(this, "armor_detector/result_img", preview_qos);
  preview_timings_ = std::make_unique<performance::StageTimings>(
    std::vector<std::string>{
      "queue_wait_ms", "render_ms", "image_publish_ms", "preview_frame_age_ms"},
    timing_interval_);
  preview_worker_ = std::make_unique<LatestFrameWorker<PreviewJob>>(
    [this](PreviewJob job) {
      try {
        renderPreview(std::move(job));
      } catch (const std::exception & error) {
        RCLCPP_WARN_THROTTLE(
          get_logger(), *get_clock(), 2000, "Preview frame discarded: %s", error.what());
        throw;
      }
    },
    preview_max_fps_);
}

void ArmorDetectorNode::destroyDebugPublishers() noexcept
{
  if (preview_worker_) {
    preview_worker_->stop();
    preview_worker_.reset();
  }
  armors_data_pub_.reset();

  binary_img_pub_.shutdown();
  number_img_pub_.shutdown();
  result_img_pub_.shutdown();
}

void ArmorDetectorNode::setModeCallback(
  const std::shared_ptr<rm_interfaces::srv::SetMode::Request> request,
  std::shared_ptr<rm_interfaces::srv::SetMode::Response> response)
{
  response->success = true;
  response->message = "0";

  VisionMode mode = static_cast<VisionMode>(request->mode);
  std::string mode_name = visionModeToString(mode);
  if (mode_name == "UNKNOWN") {
    FYT_ERROR("armor_detector", "Invalid mode: {}", request->mode);
    return;
  }
  const bool effective_color_changes =
    (mode == VisionMode::AUTO_AIM_RED && detector_->detect_color != EnemyColor::RED) ||
    (mode == VisionMode::AUTO_AIM_BLUE && detector_->detect_color != EnemyColor::BLUE);
  if (request->mode != active_mode_ || effective_color_changes) {
    resetDigitTracking();
    active_mode_ = request->mode;
  }

  auto createImageSub = [this]() {
    if (img_sub_ == nullptr) {
      img_sub_ = this->create_subscription<sensor_msgs::msg::Image>(
        "image_raw", rclcpp::SensorDataQoS().keep_last(1),
        std::bind(&ArmorDetectorNode::imageCallback, this, std::placeholders::_1));
    }
  };

  switch (mode) {
    case VisionMode::AUTO_AIM_RED: {
      detector_->detect_color = EnemyColor::RED;
      createImageSub();
      break;
    }
    case VisionMode::AUTO_AIM_BLUE: {
      detector_->detect_color = EnemyColor::BLUE;
      createImageSub();
      break;
    }
    default: {
      img_sub_.reset();
    }
  }

  FYT_WARN("armor_detector", "Set mode to {}", mode_name);
}

}  // namespace fyt::auto_aim

#include "rclcpp_components/register_node_macro.hpp"

// Register the component with class_loader.
// This acts as a sort of entry point, allowing the component to be discoverable
// when its library is being loaded into a running process.
RCLCPP_COMPONENTS_REGISTER_NODE(fyt::auto_aim::ArmorDetectorNode)
