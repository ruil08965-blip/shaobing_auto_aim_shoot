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

#ifndef ARMOR_DETECTOR_DETECTOR_NODE_HPP_
#define ARMOR_DETECTOR_DETECTOR_NODE_HPP_

// ros2
#include <tf2_ros/buffer.h>
#include <tf2_ros/buffer_interface.h>
#include <tf2_ros/transform_broadcaster.h>
#include <tf2_ros/transform_listener.h>

#include <geometry_msgs/msg/transform_stamped.hpp>
#include <image_transport/image_transport.hpp>
#include <image_transport/publisher.hpp>
#include <image_transport/subscriber_filter.hpp>
#include <rcl_interfaces/msg/set_parameters_result.hpp>
#include <rclcpp/publisher.hpp>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <visualization_msgs/msg/marker_array.hpp>
// std
#include <memory>
#include <string>
#include <vector>
// project
#include "armor_detector/armor_detector.hpp"
#include "armor_detector/armor_pose_estimator.hpp"
#include "armor_detector/corner_gate.hpp"
#include "armor_detector/corner_stabilizer.hpp"
#include "armor_detector/digit_tracker.hpp"
#include "armor_detector/latest_frame_worker.hpp"
#include "armor_detector/multi_target_selector.hpp"
#include "armor_detector/number_classifier.hpp"
#include "armor_detector/pose_continuity.hpp"
#include "armor_detector/preview_image.hpp"
#include "armor_detector/rotation_compensation.hpp"
#include "armor_detector/single_target_selector.hpp"
#include "rm_interfaces/msg/armors.hpp"
#include "rm_interfaces/msg/debug_stabilization.hpp"
#include "rm_interfaces/msg/pipeline_timing.hpp"
#include "rm_interfaces/msg/target.hpp"
#include "rm_interfaces/srv/set_mode.hpp"
#include "rm_utils/heartbeat.hpp"
#include "rm_utils/logger/log.hpp"
#include "rm_utils/performance/stage_timings.hpp"

namespace fyt::auto_aim
{

// Armor Detector Node
// Subscribe to the image topic, run the armor detection alogorithm and publish
// the detected armors
class ArmorDetectorNode : public rclcpp::Node
{
public:
  ArmorDetectorNode(const rclcpp::NodeOptions & options);
  ~ArmorDetectorNode() override;

private:
  void imageCallback(const sensor_msgs::msg::Image::ConstSharedPtr img_msg);
  // void targetCallback(const rm_interfaces::msg::Target::SharedPtr
  // target_msg);

  std::unique_ptr<Detector> initDetector();
  void initDigitStabilization(const rcl_interfaces::msg::ParameterDescriptor & descriptor);
  void initStabilization();
  void resetDigitTracking();

  // 阶段1：角点质量门与 PnP 位姿连续性诊断（有订阅者才发布）。
  void publishStabilizationDebug(
    const std::vector<Armor> & armors, const std::vector<CornerGateResult> & gate_results,
    const std::vector<bool> & used, const std::vector<StabilizedArmor> & stabilized,
    const std::vector<int> & stabilized_index, uint32_t continuity_rejected, uint32_t pnp_inputs,
    uint32_t pnp_outputs, const std_msgs::msg::Header & header);

  std::vector<Armor> detectArmors(
    const sensor_msgs::msg::Image::ConstSharedPtr & img_msg,
    const CameraRotationContext & camera_rotation);

  void createDebugPublishers() noexcept;
  void destroyDebugPublishers() noexcept;

  struct PreviewJob
  {
    sensor_msgs::msg::Image::ConstSharedPtr image;
    std::vector<Armor> armors;
    // 被角点质量门跳过的原始检测：仅用于灰色对照显示，不参与 PnP。
    std::vector<Armor> skipped_armors;
    std::vector<std::string> skipped_labels;
    // 阶段3：与绿框同目标的原始检测四角（灰框对照），仅显示。
    std::vector<Armor> raw_armors;
    bool show_raw_corners = true;
    // 是否对绿框做预览端重新找边拟合；默认关闭，使绿框=实际送 PnP 的四角。
    bool refine_used_corners = false;
    rm_interfaces::msg::Armors poses;
    std::vector<ArmorOrientation> orientations;
    std::vector<TrackedDigit> measured_tracks, predicted_tracks;
    cv::Mat binary;
    std::vector<cv::Mat> numbers;
    cv::Point2f camera_center;
    double enqueued_seconds = 0;
    double result_age_ms = 0;
  };
  void renderPreview(PreviewJob job);
  void recordTiming(
    performance::StageTimings & timings, const std::vector<double> & values,
    const std_msgs::msg::Header & header, uint8_t stage,
    const rclcpp::Publisher<rm_interfaces::msg::PipelineTiming>::SharedPtr & publisher,
    uint64_t replaced_frames = 0);

  void setModeCallback(
    const std::shared_ptr<rm_interfaces::srv::SetMode::Request> request,
    std::shared_ptr<rm_interfaces::srv::SetMode::Response> response);

  // Dynamic Parameter
  rcl_interfaces::msg::SetParametersResult onSetParameters(
    std::vector<rclcpp::Parameter> parameters);
  rclcpp::Node::OnSetParametersCallbackHandle::SharedPtr on_set_parameters_callback_handle_;

  // Heartbeat
  HeartBeatPublisher::SharedPtr heartbeat_;

  // Armor Detector
  std::unique_ptr<Detector> detector_;
  std::unique_ptr<DigitTracker> digit_tracker_;
  bool tracking_enabled_ = false;
  bool selection_enabled_ = true;
  std::unique_ptr<MultiTargetSelector> target_selector_;
  std::vector<TrackedDigit> measured_digit_tracks_, predicted_digit_tracks_;
  double search_padding_ = 2.0, full_search_interval_ = 0.25;
  double last_full_search_stamp_ = 0, previous_image_stamp_ = 0;
  cv::Size previous_image_size_;
  std::string previous_image_frame_;
  int active_mode_ = -1;

  // Pose Solver
  bool use_ba_;
  PoseEstimatorOptions pose_options_;
  TargetGeometry geometry_;
  std::unique_ptr<ArmorPoseEstimator> armor_pose_estimator_;

  // Stabilization (stage1): corner quality gate + PnP pose continuity.
  // 只作用于识别链输出之后；不修改检测/分类/选择/PnP 内部逻辑。
  std::unique_ptr<CornerGate> corner_gate_;
  std::unique_ptr<CornerStabilizer> corner_stabilizer_;
  std::unique_ptr<PoseContinuityGate> pose_continuity_;
  bool show_raw_corners_ = true;
  bool preview_refine_used_corners_ = false;
  rclcpp::Publisher<rm_interfaces::msg::DebugStabilization>::SharedPtr stabilization_pub_;

  // Detected armors publisher
  rm_interfaces::msg::Armors armors_msg_;
  rclcpp::Publisher<rm_interfaces::msg::Armors>::SharedPtr armors_pub_;

  // Visualization marker publisher
  visualization_msgs::msg::Marker armor_marker_;
  visualization_msgs::msg::Marker text_marker_;
  visualization_msgs::msg::MarkerArray marker_array_;
  rclcpp::Publisher<visualization_msgs::msg::MarkerArray>::SharedPtr marker_pub_;

  // Camera info part
  rclcpp::Subscription<sensor_msgs::msg::CameraInfo>::SharedPtr cam_info_sub_;
  cv::Point2f cam_center_;
  std::shared_ptr<sensor_msgs::msg::CameraInfo> cam_info_;

  // Image subscription
  rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr img_sub_;

  // Target subscription
  // rclcpp::Subscription<rm_interfaces::msg::Target>::SharedPtr target_sub_;
  // rm_interfaces::msg::Target::SharedPtr tracked_target_;
  std::deque<Armor> tracked_armors_;

  // ReceiveData subscripiton
  std::string odom_frame_;
  Eigen::Matrix3d imu_to_camera_;
  Eigen::Vector3d camera_position_ = Eigen::Vector3d::Zero();
  std::shared_ptr<tf2_ros::Buffer> tf2_buffer_;
  std::shared_ptr<tf2_ros::TransformListener> tf2_listener_;

  // Enable/Disable Armor Detector
  rclcpp::Service<rm_interfaces::srv::SetMode>::SharedPtr set_mode_srv_;

  // Debug information
  bool debug_;
  int preview_width_ = 1280, preview_height_ = 720;
  double preview_max_fps_ = 75.0;  // Preview only; detection runs independently.
  std::unique_ptr<LatestFrameWorker<PreviewJob>> preview_worker_;
  bool timing_enabled_ = true;
  double timing_interval_ = 2.0;
  std::unique_ptr<performance::StageTimings> detector_timings_, preview_timings_;
  rclcpp::Publisher<rm_interfaces::msg::PipelineTiming>::SharedPtr timing_pub_, preview_timing_pub_;
  std::shared_ptr<rclcpp::ParameterEventHandler> debug_param_sub_;
  std::shared_ptr<rclcpp::ParameterCallbackHandle> debug_cb_handle_;
  rclcpp::Publisher<rm_interfaces::msg::DebugArmors>::SharedPtr armors_data_pub_;
  image_transport::Publisher binary_img_pub_;
  image_transport::Publisher number_img_pub_;
  image_transport::Publisher result_img_pub_;
};

}  // namespace fyt::auto_aim

#endif  // ARMOR_DETECTOR_DETECTOR_NODE_HPP_
