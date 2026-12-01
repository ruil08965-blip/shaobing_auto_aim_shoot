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
#include "armor_detector/types.hpp"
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
  pose_options_.max_reprojection_error_px =
    pose_parameter("max_reprojection_error_px", pose_options_.max_reprojection_error_px);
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

  const auto model_parameter = [this, &pose_descriptor](const std::string & name, double value) {
    return declare_parameter("geometry." + name, value, pose_descriptor);
  };
  geometry_.board_width = model_parameter("board_width", geometry_.board_width);
  geometry_.board_height = model_parameter("board_height", geometry_.board_height);
  geometry_.digit_width = model_parameter("digit_width", geometry_.digit_width);
  geometry_.digit_height = model_parameter("digit_height", geometry_.digit_height);
  geometry_.margin_left = model_parameter("margin_left", geometry_.margin_left);
  geometry_.margin_right = model_parameter("margin_right", geometry_.margin_right);
  geometry_.margin_top = model_parameter("margin_top", geometry_.margin_top);
  geometry_.margin_bottom = model_parameter("margin_bottom", geometry_.margin_bottom);
  geometry_.validate();
  pose_options_.model_number_ids =
    declare_parameter("geometry.number_ids", std::vector<std::string>{"3"}, pose_descriptor);
  initDigitStabilization(pose_descriptor);
  FYT_WARN(
    "armor_detector",
    "Experimental digit {} PnP; verify physical accuracy, 2D temporal tracking {}",
    detector_->template_matcher ? "template" : "envelope",
    tracking_enabled_ ? "enabled" : "disabled");

  // Armors Publisher
  armors_pub_ = this->create_publisher<rm_interfaces::msg::Armors>(
    "armor_detector/armors", rclcpp::SensorDataQoS());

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

void ArmorDetectorNode::imageCallback(const sensor_msgs::msg::Image::ConstSharedPtr img_msg)
{
  // Get the transform from odom to gimbal
  try {
    rclcpp::Time target_time = img_msg->header.stamp;
    auto odom_to_gimbal = tf2_buffer_->lookupTransform(
      odom_frame_, img_msg->header.frame_id, target_time, rclcpp::Duration::from_seconds(0.01));
    auto msg_q = odom_to_gimbal.transform.rotation;
    tf2::Quaternion tf_q;
    tf2::fromMsg(msg_q, tf_q);
    tf2::Matrix3x3 tf2_matrix = tf2::Matrix3x3(tf_q);
    imu_to_camera_ << tf2_matrix.getRow(0)[0], tf2_matrix.getRow(0)[1], tf2_matrix.getRow(0)[2],
      tf2_matrix.getRow(1)[0], tf2_matrix.getRow(1)[1], tf2_matrix.getRow(1)[2],
      tf2_matrix.getRow(2)[0], tf2_matrix.getRow(2)[1], tf2_matrix.getRow(2)[2];
    camera_position_ << odom_to_gimbal.transform.translation.x,
      odom_to_gimbal.transform.translation.y, odom_to_gimbal.transform.translation.z;
  } catch (...) {
    FYT_ERROR("armor_detector", "Something Wrong when lookUpTransform");
    return;
  }

  // Detect armors
  std::vector<Armor> armors;
  try {
    armors = detectArmors(img_msg);
  } catch (const std::exception & error) {
    FYT_ERROR("armor_detector", "Invalid image: {}", error.what());
    return;
  }

  // Init message
  armors_msg_.header = img_msg->header;
  armors_msg_.armors.clear();

  // Extract armor poses
  if (
    armor_pose_estimator_ != nullptr && cam_info_ && img_msg->width == cam_info_->width &&
    img_msg->height == cam_info_->height) {
    armors_msg_.armors = armor_pose_estimator_->extractArmorPoses(
      armors, imu_to_camera_, camera_position_, rclcpp::Time(img_msg->header.stamp).seconds());

    // std::string path =
    //   fmt::format("/home/zcf/fyt2024-log/images/{}/{}.jpg",
    //   armor_msg.number, now().seconds());
    // cv::imwrite(path, armor.number_img);
  } else {
    RCLCPP_WARN_THROTTLE(
      get_logger(), *get_clock(), 2000,
      "PnP unavailable: check CameraInfo and original image dimensions");
  }

  // Publishing marker
  if (debug_) {
    marker_array_.markers.clear();
    armor_marker_.id = 0;
    text_marker_.id = 0;
    armor_marker_.header = text_marker_.header = armors_msg_.header;
    // Fill the markers
    for (size_t i = 0; i < armors_msg_.armors.size(); ++i) {
      const auto & armor = armors_msg_.armors[i];
      armor_marker_.pose = armor.pose;
      armor_marker_.id++;
      text_marker_.pose.position = armor.pose.position;
      text_marker_.id++;
      text_marker_.pose.position.y -= 0.1;
      text_marker_.text = armor.number;
      // Display LEFT/RIGHT orientation, angle and confidence.
      if (armor_pose_estimator_ && i < armor_pose_estimator_->orientations().size()) {
        const auto & orientation = armor_pose_estimator_->orientations()[i];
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
        if (!debug_result_image_.empty() && orientation.source_index < armors.size()) {
          const auto center = armors[orientation.source_index].center;
          const cv::Point origin(
            std::clamp(
              static_cast<int>(center.x) - 90, 0, std::max(0, debug_result_image_.cols - 320)),
            std::clamp(
              static_cast<int>(center.y) + 45, 20, std::max(20, debug_result_image_.rows - 5)));
          const cv::Scalar color = orientation.direction == ArmorDirection::UNKNOWN
                                     ? cv::Scalar(255, 180, 0)
                                     : cv::Scalar(0, 255, 0);
          cv::putText(
            debug_result_image_, label.str(), origin, cv::FONT_HERSHEY_SIMPLEX, 0.55, color, 2);
        }
      }
      marker_array_.markers.emplace_back(armor_marker_);
      marker_array_.markers.emplace_back(text_marker_);
    }
    publishMarkers();
    if (!debug_result_image_.empty()) {
      const auto preview = letterboxPreview(debug_result_image_, {preview_width_, preview_height_});
      result_img_pub_.publish(cv_bridge::CvImage(img_msg->header, "rgb8", preview).toImageMsg());
    }
  }

  // Publishing detected armors
  armors_pub_->publish(armors_msg_);
}

std::unique_ptr<Detector> ArmorDetectorNode::initDetector()
{
  DigitParams params;
  params.foreground_mode = declare_parameter("digit.foreground_mode", params.foreground_mode);
  params.value_min = declare_parameter("digit.value_min", params.value_min);
  params.saturation_max = declare_parameter("digit.saturation_max", params.saturation_max);
  params.color_difference_min =
    declare_parameter("digit.color_difference_min", params.color_difference_min);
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
  params.max_number_aspect_ratio =
    declare_parameter("digit.max_number_aspect_ratio", params.max_number_aspect_ratio);
  const int color = declare_parameter("detect_color", 1);
  auto detector =
    std::make_unique<Detector>(params, color == 0 ? EnemyColor::RED : EnemyColor::BLUE);

  // Init classifier
  namespace fs = std::filesystem;
  fs::path model_path =
    utils::URLResolver::getResolvedPath("package://armor_detector/model/lenet.onnx");
  fs::path label_path =
    utils::URLResolver::getResolvedPath("package://armor_detector/model/label.txt");
  FYT_ASSERT_MSG(
    fs::exists(model_path) && fs::exists(label_path), model_path.string() + " Not Found!");

  double threshold = this->declare_parameter("classifier_threshold", 0.85);
  if (!std::isfinite(threshold) || threshold < 0 || threshold > 1)
    throw std::invalid_argument("Classifier threshold must be in [0,1]");
  std::vector<std::string> ignore_classes =
    this->declare_parameter("ignore_classes", std::vector<std::string>{"negative"});
  detector->classifier =
    std::make_unique<NumberClassifier>(model_path, label_path, threshold, ignore_classes);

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
  if (
    preview_width_ < 128 || preview_height_ < 128 || preview_width_ > 3840 ||
    preview_height_ > 2160 || !std::isfinite(preview_max_fps_) || preview_max_fps_ < 1 ||
    preview_max_fps_ > 120)
    throw std::invalid_argument("Invalid preview dimensions or frame rate");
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
  target_selector_ = std::make_unique<SingleTargetSelector>(selection);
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

void ArmorDetectorNode::resetDigitTracking()
{
  if (digit_tracker_) digit_tracker_->reset();
  if (target_selector_) target_selector_->reset();
  measured_digit_tracks_.clear();
  predicted_digit_tracks_.clear();
  last_full_search_stamp_ = previous_image_stamp_ = 0;
  previous_image_size_ = {};
  previous_image_frame_.clear();
}

std::vector<Armor> ArmorDetectorNode::detectArmors(
  const sensor_msgs::msg::Image::ConstSharedPtr & img_msg)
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
  if (selection_enabled_)
    armors = target_selector_->select(
      armors, rclcpp::Time(img_msg->header.stamp).seconds(), img.size(), img_msg->header.frame_id);
  debug_result_image_.release();

  auto final_time = this->now();
  auto latency = (final_time - img_msg->header.stamp).seconds() * 1000;

  // Publish debug info
  if (debug_) {
    if (binary_img_pub_.getNumSubscribers() > 0 && !detector_->binary_img.empty())
      binary_img_pub_.publish(
        cv_bridge::CvImage(img_msg->header, "mono8", detector_->binary_img).toImageMsg());

    armors_data_pub_->publish(detector_->debug_armors);

    if (!armors.empty() && number_img_pub_.getNumSubscribers() > 0) {
      auto all_num_img = detector_->getAllNumbersImage();
      number_img_pub_.publish(
        *cv_bridge::CvImage(img_msg->header, "mono8", all_num_img).toImageMsg());
    }

    // Keep the incoming image intact and publish once, after pose labels are ready.
    const double steady_seconds =
      std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    if (
      result_img_pub_.getNumSubscribers() == 0 ||
      !preview_limiter_.ready(steady_seconds, preview_max_fps_))
      return armors;
    debug_result_image_ = img.clone();
    auto & result_image = debug_result_image_;
    detector_->drawResults(result_image, armors);
    for (const auto & prediction : predicted_digit_tracks_) {
      if (
        !prediction.confirmed ||
        std::any_of(
          measured_digit_tracks_.begin(), measured_digit_tracks_.end(),
          [&](const TrackedDigit & measured) { return measured.track_id == prediction.track_id; }))
        continue;
      const auto & predicted = prediction.armor;
      for (int edge = 0; edge < 4; ++edge) {
        const auto a = predicted.corners[edge], b = predicted.corners[(edge + 1) % 4];
        const double length = cv::norm(b - a);
        if (length < 1) continue;
        for (double distance = 0; distance < length; distance += 16)
          cv::line(
            result_image, a + (b - a) * static_cast<float>(distance / length),
            a + (b - a) * static_cast<float>(std::min(distance + 8, length) / length),
            {255, 200, 0}, 1);
      }
      cv::putText(
        result_image, "PREDICTED T" + std::to_string(prediction.track_id), predicted.center,
        cv::FONT_HERSHEY_SIMPLEX, 0.55, {255, 200, 0}, 1);
    }

    // Draw camera center
    cv::circle(result_image, cam_center_, 5, cv::Scalar(255, 0, 0), 2);
    // Draw latency
    std::stringstream latency_ss;
    latency_ss << "Latency: " << std::fixed << std::setprecision(2) << latency << "ms";
    auto latency_s = latency_ss.str();
    cv::putText(
      result_image, latency_s, cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX, 1.0,
      cv::Scalar(0, 255, 0), 2);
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
  auto color = detector_->detect_color;
  bool reset_tracking = false;
  try {
    for (const auto & param : parameters) {
      const auto & name = param.get_name();
      if (name.rfind("digit.", 0) == 0 || name == "detect_color" || name == "classifier_threshold")
        reset_tracking = true;
      if (name == "detect_color") {
        const auto value = param.as_int();
        if (value != 0 && value != 1) throw std::invalid_argument("detect_color must be 0 or 1");
        color = value == 0 ? EnemyColor::RED : EnemyColor::BLUE;
      } else if (name == "classifier_threshold")
        threshold = param.as_double();
      else if (name == "digit.foreground_mode")
        updated.foreground_mode = param.as_string();
      else if (name == "digit.value_min")
        updated.value_min = checkedInteger(param);
      else if (name == "digit.saturation_max")
        updated.saturation_max = checkedInteger(param);
      else if (name == "digit.color_difference_min")
        updated.color_difference_min = checkedInteger(param);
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
      else if (name == "digit.max_number_aspect_ratio")
        updated.max_number_aspect_ratio = param.as_double();
    }
    updated.validate();
    if (!std::isfinite(threshold) || threshold < 0 || threshold > 1)
      throw std::invalid_argument("Classifier threshold must be in [0,1]");
    detector_->digit_params = updated;
    detector_->detect_color = color;
    detector_->classifier->threshold = threshold;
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
  armors_data_pub_ =
    this->create_publisher<rm_interfaces::msg::DebugArmors>("armor_detector/debug_armors", 10);
  if (!this->has_parameter("armor_detector.result_img.jpeg_quality"))
    this->declare_parameter("armor_detector.result_img.jpeg_quality", 50);
  if (!this->has_parameter("armor_detector.binary_img.jpeg_quality"))
    this->declare_parameter("armor_detector.binary_img.jpeg_quality", 50);
  binary_img_pub_ = image_transport::create_publisher(this, "armor_detector/binary_img");
  number_img_pub_ = image_transport::create_publisher(this, "armor_detector/number_img");
  result_img_pub_ = image_transport::create_publisher(this, "armor_detector/result_img");
}

void ArmorDetectorNode::destroyDebugPublishers() noexcept
{
  armors_data_pub_.reset();

  binary_img_pub_.shutdown();
  number_img_pub_.shutdown();
  result_img_pub_.shutdown();
}

void ArmorDetectorNode::publishMarkers() noexcept
{
  using Marker = visualization_msgs::msg::Marker;
  armor_marker_.action = armors_msg_.armors.empty() ? Marker::DELETEALL : Marker::ADD;
  marker_array_.markers.emplace_back(armor_marker_);
  marker_pub_->publish(marker_array_);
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
