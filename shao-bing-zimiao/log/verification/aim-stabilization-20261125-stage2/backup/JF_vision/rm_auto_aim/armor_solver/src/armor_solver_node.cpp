// Copyright Chen Jun 2023. Licensed under the MIT License.
//
// Additional modifications and features by Chengfu Zou, Labor. Licensed under Apache License 2.0.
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

#include "armor_solver/armor_solver_node.hpp"

// std
#include <cmath>
#include <memory>
#include <stdexcept>
#include <vector>
// project
#include "armor_solver/motion_model.hpp"
#include "rm_utils/common.hpp"
#include "rm_utils/heartbeat.hpp"

namespace fyt::auto_aim
{
ArmorSolverNode::ArmorSolverNode(const rclcpp::NodeOptions & options)
: Node("armor_solver", options), solver_(nullptr)
{
  // Register logger
  FYT_REGISTER_LOGGER("armor_solver", "~/fyt2024-log", INFO);
  FYT_INFO("armor_solver", "Starting ArmorSolverNode!");

  debug_mode_ = this->declare_parameter("debug", true);

  // Tracker
  double max_match_distance = this->declare_parameter("tracker.max_match_distance", 0.2);
  double max_match_yaw_diff = this->declare_parameter("tracker.max_match_yaw_diff", 1.0);
  tracker_ = std::make_unique<Tracker>(max_match_distance, max_match_yaw_diff);
  tracker_->tracking_thres = this->declare_parameter("tracker.tracking_thres", 5);
  lost_time_thres_ = this->declare_parameter("tracker.lost_time_thres", 0.3);
  tracker_->lost_time_thres = lost_time_thres_;
  tracker_->max_prediction_gap = declare_parameter("tracker.max_prediction_gap", 0.25);
  if (
    !std::isfinite(lost_time_thres_) || lost_time_thres_ <= 0 ||
    !std::isfinite(tracker_->max_prediction_gap) || tracker_->max_prediction_gap <= 0 ||
    tracker_->tracking_thres < 0 || !std::isfinite(max_match_distance) || max_match_distance <= 0 ||
    !std::isfinite(max_match_yaw_diff) || max_match_yaw_diff <= 0)
    throw std::invalid_argument("Invalid armor tracker thresholds");

  // EKF
  // xa = x_armor, xc = x_robot_center
  // state: xc, v_xc, yc, v_yc, zc, v_zc, yaw, v_yaw, r, d_zc
  // measurement: p, y, d, yaw
  // f - Process function
  auto f = Predict(0.005);
  // h - Observation function
  auto h = Measure();
  // update_Q - process noise covariance matrix
  s2qx_ = declare_parameter("ekf.sigma2_q_x", 20.0);
  s2qy_ = declare_parameter("ekf.sigma2_q_y", 20.0);
  s2qz_ = declare_parameter("ekf.sigma2_q_z", 20.0);
  s2qyaw_ = declare_parameter("ekf.sigma2_q_yaw", 100.0);
  s2qr_ = declare_parameter("ekf.sigma2_q_r", 800.0);
  s2qd_zc_ = declare_parameter("ekf.sigma2_q_d_zc", 800.0);

  auto u_q = [this]() {
    return processNoise(tracker_->prediction_dt(), s2qx_, s2qy_, s2qz_, s2qyaw_, s2qr_, s2qd_zc_);
  };
  // update_R - measurement noise covariance matrix
  r_x_ = declare_parameter("ekf.r_x", 0.05);
  r_y_ = declare_parameter("ekf.r_y", 0.05);
  r_z_ = declare_parameter("ekf.r_z", 0.05);
  r_yaw_ = declare_parameter("ekf.r_yaw", 0.02);
  auto u_r = [this](const Eigen::Matrix<double, Z_N, 1> & z) {
    Eigen::Matrix<double, Z_N, Z_N> r;
    // clang-format off
    r << std::max(1e-9, r_x_ * std::abs(z[0])), 0, 0, 0,
         0, std::max(1e-9, r_y_ * std::abs(z[1])), 0, 0,
         0, 0, std::max(1e-9, r_z_ * std::abs(z[2])), 0,
         0, 0, 0, r_yaw_;
    // clang-format on
    return r;
  };
  for (const double noise : {s2qx_, s2qy_, s2qz_, s2qyaw_, s2qr_, s2qd_zc_})
    if (!std::isfinite(noise) || noise < 0)
      throw std::invalid_argument("Process noise must be finite and nonnegative");
  for (const double noise : {r_x_, r_y_, r_z_, r_yaw_})
    if (!std::isfinite(noise) || noise <= 0)
      throw std::invalid_argument("Measurement noise must be finite and positive");
  // P - error estimate covariance matrix
  Eigen::DiagonalMatrix<double, X_N> p0;
  p0.setIdentity();
  tracker_->ekf = std::make_unique<RobotStateEKF>(f, h, u_q, u_r, p0);

  // Subscriber with tf2 message_filter
  // tf2 relevant
  tf2_buffer_ = std::make_shared<tf2_ros::Buffer>(this->get_clock());
  // Create the timer interface before call to waitForTransform,
  // to avoid a tf2_ros::CreateTimerInterfaceException exception
  auto timer_interface = std::make_shared<tf2_ros::CreateTimerROS>(
    this->get_node_base_interface(), this->get_node_timers_interface());
  tf2_buffer_->setCreateTimerInterface(timer_interface);
  tf2_listener_ = std::make_shared<tf2_ros::TransformListener>(*tf2_buffer_);
  // subscriber and filter
  // target_sub_ = this->create_subscription<rm_interfaces::msg::Target>(
  //       "another_target", rclcpp::SystemDefaultsQoS(),
  //       std::bind(&ArmorSolverNode::TargetCallback, this, std::placeholders::_1));

  armors_sub_.subscribe(this, "armor_detector/armors", rmw_qos_profile_sensor_data);
  target_frame_ = this->declare_parameter("target_frame", "odom");
  tf2_filter_ = std::make_shared<tf2_filter>(
    armors_sub_, *tf2_buffer_, target_frame_, 10, this->get_node_logging_interface(),
    this->get_node_clock_interface(), std::chrono::duration<int>(1));
  // Register a callback with tf2_ros::MessageFilter to be called when
  // transforms are available
  tf2_filter_->registerCallback(&ArmorSolverNode::armorsCallback, this);

  // Measurement publisher (for debug usage)
  measure_pub_ = this->create_publisher<rm_interfaces::msg::Measurement>(
    "armor_solver/measurement", rclcpp::SensorDataQoS());

  diagnostic_pub_ = this->create_publisher<rm_interfaces::msg::TrackerDiagnostics>(
    "armor_solver/debug_tracking", rclcpp::SensorDataQoS());

  // Publisher
  target_pub_ = this->create_publisher<rm_interfaces::msg::Target>(
    "armor_solver/target", rclcpp::SensorDataQoS());
  gimbal_pub_ = this->create_publisher<rm_interfaces::msg::GimbalCmd>(
    "armor_solver/cmd_gimbal", rclcpp::SensorDataQoS());
  // Timer 250 Hz
  pub_timer_ = this->create_wall_timer(
    std::chrono::milliseconds(4), std::bind(&ArmorSolverNode::timerCallback, this));
  armor_target_.header.frame_id = "";
  another_target_.tracking = 0;

  // Enable/Disable Armor Solver
  enable_ = true;
  set_mode_srv_ = this->create_service<rm_interfaces::srv::SetMode>(
    "armor_solver/set_mode",
    std::bind(
      &ArmorSolverNode::setModeCallback, this, std::placeholders::_1, std::placeholders::_2));

  if (debug_mode_) {
    initMarkers();
  }

  // Heartbeat
  heartbeat_ = HeartBeatPublisher::create(this);
}

void ArmorSolverNode::timerCallback()
{
  if (solver_ == nullptr) {
    return;
  }

  if (!enable_) {
    return;
  }

  // Stop extrapolating if images stop arriving altogether.
  if (
    armor_target_.tracking &&
    std::chrono::duration<double>(std::chrono::steady_clock::now() - last_match_wall_).count() >
      lost_time_thres_) {
    armor_target_.tracking = false;
    target_pub_->publish(armor_target_);
  }

  // Init message
  rm_interfaces::msg::GimbalCmd control_msg;

  // If target never detected
  if (armor_target_.header.frame_id.empty()) {
    control_msg.yaw_diff = 0;
    control_msg.pitch_diff = 0;
    control_msg.distance = -1;
    control_msg.pitch = 0;
    control_msg.yaw = 0;
    control_msg.fire_advice = false;
    gimbal_pub_->publish(control_msg);
    solver_->set_interrupted();
    return;
  }
  /*
  if (armor_target_.tracking) {
    // try {
      control_msg = solver_->solve(armor_target_, this->now(), tf2_buffer_);
    // } catch (...) {
    //   FYT_ERROR("armor_solver", "Something went wrong in solver!");
      // control_msg.yaw_diff = 0;
      // control_msg.pitch_diff = 0;
      // control_msg.distance = -1;
      // control_msg.fire_advice = false;
    // }
  } 
  else if (another_target_.tracking) {
    // try {
      control_msg = solver_->solve(another_target_, this->now(), tf2_buffer_);
    // } catch (...) {
    //   FYT_ERROR("armor_solver", "Something went wrong in solver!");
    //   control_msg.yaw_diff = 0;
    //   control_msg.pitch_diff = 0;
    //   control_msg.distance = -1;
    //   control_msg.fire_advice = false;
    // }
  } 
  else {
    control_msg.yaw_diff = 0;
    control_msg.pitch_diff = 0;
    control_msg.distance = -1;
    control_msg.fire_advice = false;
  }
  gimbal_pub_->publish(control_msg);
*/

  try {
    // 判断目标状态并解决

    if (armor_target_.tracking) {
      // std::cout<<"armor_target is tracking"<<std::endl;
      control_msg = solver_->solve(armor_target_, this->now(), tf2_buffer_);
    } else if (another_target_.tracking) {
      control_msg = solver_->solve(another_target_, this->now(), tf2_buffer_);
      std::cout << "another_target is tracking" << std::endl;
    } else {
      // 无目标时的默认值
      control_msg.yaw_diff = 0;
      control_msg.pitch_diff = 0;
      control_msg.distance = -1;
      control_msg.fire_advice = false;
    }
  } catch (const std::exception & e) {
    // 捕获并记录具体异常信息
    FYT_ERROR("armor_solver", "Solver encountered an error: {}", e.what());
    control_msg.yaw_diff = 0;
    control_msg.pitch_diff = 0;
    control_msg.distance = -1;
    control_msg.fire_advice = false;
  } catch (...) {
    // 捕获其他未知异常
    FYT_ERROR("armor_solver", "An unknown error occurred in solver!");
    control_msg.yaw_diff = 0;
    control_msg.pitch_diff = 0;
    control_msg.distance = -1;
    control_msg.fire_advice = false;
  }

  // 发布控制消息
  gimbal_pub_->publish(control_msg);

  if (debug_mode_) {
    publishMarkers(armor_target_, control_msg);
  }
}

void ArmorSolverNode::initMarkers() noexcept
{
  // Visualization Marker Publisher
  // See http://wiki.ros.org/rviz/DisplayTypes/Marker
  position_marker_.ns = "position";
  position_marker_.type = visualization_msgs::msg::Marker::SPHERE;
  position_marker_.scale.x = position_marker_.scale.y = position_marker_.scale.z = 0.1;
  position_marker_.color.a = 1.0;
  position_marker_.color.g = 1.0;
  linear_v_marker_.type = visualization_msgs::msg::Marker::ARROW;
  linear_v_marker_.ns = "linear_v";
  linear_v_marker_.scale.x = 0.03;
  linear_v_marker_.scale.y = 0.05;
  linear_v_marker_.color.a = 1.0;
  linear_v_marker_.color.r = 1.0;
  linear_v_marker_.color.g = 1.0;
  angular_v_marker_.type = visualization_msgs::msg::Marker::ARROW;
  angular_v_marker_.ns = "angular_v";
  angular_v_marker_.scale.x = 0.03;
  angular_v_marker_.scale.y = 0.05;
  angular_v_marker_.color.a = 1.0;
  angular_v_marker_.color.b = 1.0;
  angular_v_marker_.color.g = 1.0;
  armors_marker_.ns = "filtered_armors";
  armors_marker_.type = visualization_msgs::msg::Marker::CUBE;
  armors_marker_.scale.x = 0.03;
  armors_marker_.scale.z = 0.125;
  armors_marker_.color.a = 1.0;
  armors_marker_.color.b = 1.0;
  selection_marker_.ns = "selection";
  selection_marker_.type = visualization_msgs::msg::Marker::SPHERE;
  selection_marker_.scale.x = selection_marker_.scale.y = selection_marker_.scale.z = 0.1;
  selection_marker_.color.a = 1.0;
  selection_marker_.color.g = 1.0;
  selection_marker_.color.r = 1.0;
  trajectory_marker_.ns = "trajectory";
  trajectory_marker_.type = visualization_msgs::msg::Marker::POINTS;
  trajectory_marker_.scale.x = 0.01;
  trajectory_marker_.scale.y = 0.01;
  trajectory_marker_.color.a = 1.0;
  trajectory_marker_.color.r = 1.0;
  trajectory_marker_.color.g = 0.75;
  trajectory_marker_.color.b = 0.79;
  trajectory_marker_.points.clear();

  marker_pub_ =
    this->create_publisher<visualization_msgs::msg::MarkerArray>("armor_solver/marker", 10);
}

void ArmorSolverNode::TargetCallback(const rm_interfaces::msg::Target & msg)
{
  const static std::map<std::string, uint8_t> id_unit8_map{
    {"", 0},  {"outpost", 0}, {"1", 1}, {"1", 1},     {"2", 2},
    {"3", 3}, {"4", 4},       {"5", 5}, {"guard", 6}, {"base", 7}};

  rm_interfaces::msg::Target target;
  target.tracking = msg.tracking;
  target.id = id_unit8_map.at(msg.id);
  target.armors_num = msg.armors_num;
  // 三维空间中的位置
  target.position.x = msg.position.x;
  target.position.y = msg.position.y;
  target.position.z = msg.position.z;
  target.yaw = msg.yaw;
  // 三维空间中的速度
  target.velocity.x = msg.velocity.x;
  target.velocity.y = msg.velocity.y;
  target.velocity.z = msg.velocity.z;
  target.v_yaw = msg.v_yaw;
  target.radius_1 = msg.radius_1;
  target.radius_2 = msg.radius_2;
  target.d_za = msg.d_za;
  target.d_zc = msg.d_zc;
  target.yaw_diff = msg.yaw_diff;
  target.position_diff = msg.position_diff;

  RCLCPP_INFO(this->get_logger(), "target_cmd_pub_  send");
  another_target_ = target;
  target_pub_->publish(target);
}

void ArmorSolverNode::armorsCallback(const rm_interfaces::msg::Armors::SharedPtr armors_msg)
{
  using Diagnostic = rm_interfaces::msg::TrackerDiagnostics;
  if (solver_ == nullptr) solver_ = std::make_unique<Solver>(weak_from_this());
  Diagnostic input;
  input.header = armors_msg->header;
  input.input_armors = armors_msg->armors.size();
  auto & armors = armors_msg->armors;
  armors.erase(
    std::remove_if(
      armors.begin(), armors.end(),
      [&](const auto & armor) {
        if (armor.type != "small") {
          ++input.rejected_type;
          return true;
        }
        const auto & p = armor.pose.position;
        const auto & q = armor.pose.orientation;
        const double norm = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
        if (
          !std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z) ||
          !std::isfinite(norm) || norm <= 1e-12 || armor.number.empty()) {
          ++input.rejected_invalid;
          return true;
        }
        return false;
      }),
    armors.end());
  for (auto & armor : armors) {
    geometry_msgs::msg::PoseStamped ps;
    ps.header = armors_msg->header;
    ps.pose = armor.pose;
    try {
      armor.pose = tf2_buffer_->transform(ps, target_frame_).pose;
    } catch (const tf2::TransformException & ex) {
      FYT_ERROR("armor_solver", "Transform error: {}", ex.what());
      input.reason = Diagnostic::TF_ERROR;
      input.state = tracker_->tracker_state;
      input.position_residual = input.yaw_residual = -1;
      if (diagnostic_pub_->get_subscription_count()) diagnostic_pub_->publish(input);
      return;
    }
  }
  armors.erase(
    std::remove_if(
      armors.begin(), armors.end(),
      [&](const auto & armor) {
        if (std::abs(armor.pose.position.z) > 2) {
          ++input.rejected_height;
          return true;
        }
        return false;
      }),
    armors.end());
  input.valid_armors = armors.size();
  if (tracker_->tracker_state == Tracker::LOST)
    tracker_->init(armors_msg);
  else
    tracker_->update(armors_msg);
  auto diagnostic = tracker_->diagnostic;
  diagnostic.input_armors = input.input_armors;
  diagnostic.valid_armors = input.valid_armors;
  diagnostic.rejected_type = input.rejected_type;
  diagnostic.rejected_height = input.rejected_height;
  diagnostic.rejected_invalid = input.rejected_invalid;
  if (diagnostic.reason == Diagnostic::NO_INPUT && input.input_armors > 0 && !input.valid_armors)
    diagnostic.reason = Diagnostic::INPUT_FILTERED;
  if (diagnostic.measurement_matched) {
    last_match_wall_ = std::chrono::steady_clock::now();
    rm_interfaces::msg::Measurement measure;
    measure.x = tracker_->measurement(0);
    measure.y = tracker_->measurement(1);
    measure.z = tracker_->measurement(2);
    measure.yaw = tracker_->measurement(3);
    measure_pub_->publish(measure);
  }
  rm_interfaces::msg::Target target;
  target.header.stamp = armors_msg->header.stamp;
  target.header.frame_id = target_frame_;
  target.tracking =
    tracker_->tracker_state == Tracker::TRACKING || tracker_->tracker_state == Tracker::TEMP_LOST;
  if (target.tracking) {
    const auto & state = tracker_->target_state;
    target.id = tracker_->tracked_id;
    target.armors_num = static_cast<int>(tracker_->tracked_armors_num);
    target.position.x = state(0);
    target.velocity.x = state(1);
    target.position.y = state(2);
    target.velocity.y = state(3);
    target.position.z = state(4);
    target.velocity.z = state(5);
    target.yaw = state(6);
    target.v_yaw = state(7);
    target.radius_1 = state(8);
    target.radius_2 = tracker_->another_r;
    target.d_zc = state(9);
    target.d_za = tracker_->d_za;
  }
  armor_target_ = target;
  target_pub_->publish(target);
  if (diagnostic_pub_->get_subscription_count()) diagnostic_pub_->publish(diagnostic);
}

void ArmorSolverNode::publishMarkers(
  const rm_interfaces::msg::Target & target_msg,
  const rm_interfaces::msg::GimbalCmd & gimbal_cmd) noexcept
{
  position_marker_.header = target_msg.header;
  linear_v_marker_.header = target_msg.header;
  angular_v_marker_.header = target_msg.header;
  armors_marker_.header = target_msg.header;
  selection_marker_.header = target_msg.header;
  trajectory_marker_.header = target_msg.header;

  visualization_msgs::msg::MarkerArray marker_array;

  if (target_msg.tracking) {
    double yaw = target_msg.yaw, r1 = target_msg.radius_1, r2 = target_msg.radius_2;
    double xc = target_msg.position.x, yc = target_msg.position.y, zc = target_msg.position.z;
    double vx = target_msg.velocity.x, vy = target_msg.velocity.y, vz = target_msg.velocity.z;
    double d_za = target_msg.d_za, d_zc = target_msg.d_zc;
    position_marker_.action = visualization_msgs::msg::Marker::ADD;
    position_marker_.pose.position.x = xc;
    position_marker_.pose.position.y = yc;
    position_marker_.pose.position.z = zc;

    linear_v_marker_.action = visualization_msgs::msg::Marker::ADD;
    linear_v_marker_.points.clear();
    linear_v_marker_.points.emplace_back(position_marker_.pose.position);
    geometry_msgs::msg::Point arrow_end = position_marker_.pose.position;
    arrow_end.x += vx;
    arrow_end.y += vy;
    arrow_end.z += vz;
    linear_v_marker_.points.emplace_back(arrow_end);

    angular_v_marker_.action = visualization_msgs::msg::Marker::ADD;
    angular_v_marker_.points.clear();
    angular_v_marker_.points.emplace_back(position_marker_.pose.position);
    arrow_end = position_marker_.pose.position;
    arrow_end.z += target_msg.v_yaw / M_PI;
    angular_v_marker_.points.emplace_back(arrow_end);

    armors_marker_.action = visualization_msgs::msg::Marker::ADD;
    armors_marker_.scale.y = 0.135;
    // Draw armors
    bool is_current_pair = true;
    size_t a_n = target_msg.armors_num;
    geometry_msgs::msg::Point p_a;
    double r = 0;
    for (size_t i = 0; i < a_n; i++) {
      double tmp_yaw = yaw + i * (2 * M_PI / a_n);
      // Only 4 armors has 2 radius and height
      if (a_n == 4) {
        r = is_current_pair ? r1 : r2;
        p_a.z = zc + d_zc + (is_current_pair ? 0 : d_za);
        is_current_pair = !is_current_pair;
      } else {
        r = r1;
        p_a.z = zc;
      }
      p_a.x = xc - r * cos(tmp_yaw);
      p_a.y = yc - r * sin(tmp_yaw);

      armors_marker_.id = i;
      armors_marker_.pose.position = p_a;
      tf2::Quaternion q;
      q.setRPY(0, target_msg.id == "outpost" ? -0.2618 : 0.2618, tmp_yaw);
      armors_marker_.pose.orientation = tf2::toMsg(q);
      marker_array.markers.emplace_back(armors_marker_);
    }

    selection_marker_.action = visualization_msgs::msg::Marker::ADD;
    selection_marker_.points.clear();
    selection_marker_.pose.position.y = gimbal_cmd.distance * sin(gimbal_cmd.yaw * M_PI / 180);
    selection_marker_.pose.position.x = gimbal_cmd.distance * cos(gimbal_cmd.yaw * M_PI / 180);
    selection_marker_.pose.position.z = gimbal_cmd.distance * sin(gimbal_cmd.pitch * M_PI / 180);

    trajectory_marker_.action = visualization_msgs::msg::Marker::ADD;
    trajectory_marker_.points.clear();
    trajectory_marker_.header.frame_id = "aim_link";
    for (const auto & point : solver_->getTrajectory()) {
      geometry_msgs::msg::Point p;
      p.x = point.first;
      p.z = point.second;
      trajectory_marker_.points.emplace_back(p);
    }
    if (gimbal_cmd.fire_advice) {
      trajectory_marker_.color.r = 0;
      trajectory_marker_.color.g = 1;
      trajectory_marker_.color.b = 0;
    } else {
      trajectory_marker_.color.r = 1;
      trajectory_marker_.color.g = 1;
      trajectory_marker_.color.b = 1;
    }

  } else {
    position_marker_.action = visualization_msgs::msg::Marker::DELETE;
    linear_v_marker_.action = visualization_msgs::msg::Marker::DELETE;
    angular_v_marker_.action = visualization_msgs::msg::Marker::DELETE;
    armors_marker_.action = visualization_msgs::msg::Marker::DELETE;
    trajectory_marker_.action = visualization_msgs::msg::Marker::DELETE;
    selection_marker_.action = visualization_msgs::msg::Marker::DELETE;
  }

  marker_array.markers.emplace_back(position_marker_);
  marker_array.markers.emplace_back(trajectory_marker_);
  marker_array.markers.emplace_back(linear_v_marker_);
  marker_array.markers.emplace_back(angular_v_marker_);
  marker_array.markers.emplace_back(armors_marker_);
  marker_array.markers.emplace_back(selection_marker_);
  marker_pub_->publish(marker_array);
}

void ArmorSolverNode::setModeCallback(
  const std::shared_ptr<rm_interfaces::srv::SetMode::Request> request,
  std::shared_ptr<rm_interfaces::srv::SetMode::Response> response)
{
  response->success = true;

  VisionMode mode = static_cast<VisionMode>(request->mode);
  std::string mode_name = visionModeToString(mode);
  if (mode_name == "UNKNOWN") {
    FYT_ERROR("armor_solver", "Invalid mode: {}", request->mode);
    return;
  }

  switch (mode) {
    case VisionMode::AUTO_AIM_RED:
    case VisionMode::AUTO_AIM_BLUE: {
      enable_ = true;
      break;
    }
    default: {
      enable_ = false;
      break;
    }
  }

  FYT_WARN("armor_solver", "Set Mode to {}", visionModeToString(mode));
}

}  // namespace fyt::auto_aim

#include "rclcpp_components/register_node_macro.hpp"

// Register the component with class_loader.
// This acts as a sort of entry point, allowing the component to be discoverable
// when its library is being loaded into a running process.
RCLCPP_COMPONENTS_REGISTER_NODE(fyt::auto_aim::ArmorSolverNode)
