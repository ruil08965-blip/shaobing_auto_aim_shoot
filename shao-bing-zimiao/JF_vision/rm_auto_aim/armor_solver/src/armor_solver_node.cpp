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
  hold_on_temp_lost_ = this->declare_parameter("tracker.hold_on_temp_lost", false);
  immediate_solve_on_measurement_ =
    this->declare_parameter("solver.immediate_solve_on_measurement", true);
  tracker_->lost_time_thres = lost_time_thres_;
  tracker_->max_prediction_gap = declare_parameter("tracker.max_prediction_gap", 0.25);
  tracker_->nis_gate_enabled = declare_parameter("tracker.nis_gate_enabled", false);
  tracker_->nis_threshold = declare_parameter("tracker.nis_threshold", 13.28);
  tracker_->armor_jump_guard = declare_parameter("tracker.armor_jump_guard", true);
  tracker_->max_armor_jump_yaw = declare_parameter("tracker.max_armor_jump_yaw", 2.8274);
  tracker_->max_linear_velocity = declare_parameter("tracker.max_linear_velocity", 6.0);
  tracker_->max_z_velocity = declare_parameter("tracker.max_z_velocity", 3.0);
  tracker_->max_angular_velocity = declare_parameter("tracker.max_angular_velocity", 15.0);
  min_armor_distance_ = declare_parameter("min_armor_distance", 0.25);
  max_armor_distance_ = declare_parameter("max_armor_distance", 10.0);
  if (
    !std::isfinite(lost_time_thres_) || lost_time_thres_ <= 0 ||
    !std::isfinite(tracker_->max_prediction_gap) || tracker_->max_prediction_gap <= 0 ||
    tracker_->tracking_thres < 0 || !std::isfinite(max_match_distance) || max_match_distance <= 0 ||
    !std::isfinite(max_match_yaw_diff) || max_match_yaw_diff <= 0 ||
    !std::isfinite(tracker_->nis_threshold) || tracker_->nis_threshold <= 0 ||
    !std::isfinite(tracker_->max_armor_jump_yaw) || tracker_->max_armor_jump_yaw <= 0 ||
    tracker_->max_armor_jump_yaw > M_PI || !std::isfinite(tracker_->max_linear_velocity) ||
    tracker_->max_linear_velocity <= 0 || !std::isfinite(tracker_->max_z_velocity) ||
    tracker_->max_z_velocity <= 0 || !std::isfinite(tracker_->max_angular_velocity) ||
    tracker_->max_angular_velocity <= 0 || !std::isfinite(min_armor_distance_) ||
    min_armor_distance_ < 0 || !std::isfinite(max_armor_distance_) ||
    max_armor_distance_ <= min_armor_distance_)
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
  r_pos_min_ = declare_parameter("ekf.r_pos_min", 2e-4);
  // 按三维目标距离缩放并设置物理地板方差，杜绝目标过 y≈0 或 z≈0 时方差塌缩到 1e-9 导致速度爆炸与 180° 甩头。
  auto u_r = [this](const Eigen::Matrix<double, Z_N, 1> & z) {
    const double dist = std::max(0.5, z.head<3>().norm());
    Eigen::Matrix<double, Z_N, Z_N> r = Eigen::Matrix<double, Z_N, Z_N>::Zero();
    r(0, 0) = std::max(r_pos_min_, r_x_ * dist);
    r(1, 1) = std::max(r_pos_min_, r_y_ * dist);
    r(2, 2) = std::max(r_pos_min_, r_z_ * dist);
    r(3, 3) = r_yaw_;
    return r;
  };
  for (const double noise : {s2qx_, s2qy_, s2qz_, s2qyaw_, s2qr_, s2qd_zc_})
    if (!std::isfinite(noise) || noise < 0)
      throw std::invalid_argument("Process noise must be finite and nonnegative");
  for (const double noise : {r_x_, r_y_, r_z_, r_yaw_, r_pos_min_})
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
  node_param_cb_handle_ =
    this->add_on_set_parameters_callback([this](const std::vector<rclcpp::Parameter> & params) {
      rcl_interfaces::msg::SetParametersResult result;
      result.successful = true;
      for (const auto & p : params) {
        if (
          p.get_name() == "tracker.hold_on_temp_lost" &&
          p.get_type() == rclcpp::ParameterType::PARAMETER_BOOL) {
          hold_on_temp_lost_ = p.as_bool();
        } else if (
          p.get_name() == "solver.immediate_solve_on_measurement" &&
          p.get_type() == rclcpp::ParameterType::PARAMETER_BOOL) {
          immediate_solve_on_measurement_ = p.as_bool();
        }
      }
      return result;
    });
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

void ArmorSolverNode::fillHoldGimbalCmd(rm_interfaces::msg::GimbalCmd & cmd) noexcept
{
  cmd.header.stamp = this->now();
  cmd.header.frame_id = target_frame_;
  cmd.yaw_diff = 0.0;
  cmd.pitch_diff = 0.0;
  cmd.distance = -1.0;
  cmd.fire_advice = false;
  cmd.yaw = last_hold_yaw_deg_;
  cmd.pitch = last_hold_pitch_deg_;
  if (!tf2_buffer_) return;
  try {
    const auto gimbal_tf =
      tf2_buffer_->lookupTransform(target_frame_, "aim_link", tf2::TimePointZero);
    tf2::Quaternion tf_q;
    tf2::fromMsg(gimbal_tf.transform.rotation, tf_q);
    const double q_norm = std::sqrt(
      tf_q.x() * tf_q.x() + tf_q.y() * tf_q.y() + tf_q.z() * tf_q.z() + tf_q.w() * tf_q.w());
    if (std::isfinite(q_norm) && q_norm > 1e-9) {
      tf_q /= q_norm;
      const tf2::Matrix3x3 rot(tf_q);
      const double fwd_x = rot[0][0];
      const double fwd_y = rot[1][0];
      const double fwd_z = rot[2][0];
      const double fwd_xy = std::hypot(fwd_x, fwd_y);
      // 仅在远离垂直万向节锁时更新保持偏航角；若云台异常冲顶(>84°)，绝不让 yaw 翻转 180°。
      if (std::isfinite(fwd_xy) && fwd_xy >= 0.1) {
        last_hold_yaw_deg_ =
          LowPassFilter::wrapDegrees(static_cast<float>(std::atan2(fwd_y, fwd_x) * 180.0 / M_PI));
        last_hold_pitch_deg_ = std::atan2(fwd_z, fwd_xy) * 180.0 / M_PI;
      } else if (std::isfinite(fwd_z) && std::isfinite(fwd_xy)) {
        last_hold_pitch_deg_ = std::atan2(fwd_z, std::max(1e-6, fwd_xy)) * 180.0 / M_PI;
      }
      cmd.yaw = last_hold_yaw_deg_;
      cmd.pitch = last_hold_pitch_deg_;
    }
  } catch (const tf2::TransformException &) {
    // TF unavailable; keep last valid hold angle with distance=-1.
  }
}

void ArmorSolverNode::timerCallback()
{
  if (solver_ == nullptr || !enable_) {
    return;
  }

  // Stop extrapolating if images stop arriving altogether.
  if (
    armor_target_.tracking &&
    std::chrono::duration<double>(std::chrono::steady_clock::now() - last_match_wall_).count() >
      lost_time_thres_) {
    armor_target_.tracking = false;
    target_is_temp_lost_ = false;
    solver_->set_interrupted();
    target_pub_->publish(armor_target_);
    publishGimbalControl(false);
    return;
  }

  // 视觉帧正常流式到达时（~215Hz / 4.65ms），已由 armorsCallback 零等待直发控制包；
  // 距离上次视觉直发不足 6ms 时跳过本拍定时器，杜绝 0.65ms 贴脸双连发给串口加压。
  // 一旦相机降帧、掉帧或断流超过 6ms，250Hz 定时器自动无缝接管外推与超时刹停。
  static constexpr double kTimerHoldoffAfterMeasurementSec = 0.006;
  if (immediate_solve_on_measurement_ && has_measurement_pub_) {
    const double since_meas_s =
      std::chrono::duration<double>(std::chrono::steady_clock::now() - last_measurement_pub_wall_)
        .count();
    if (since_meas_s >= 0.0 && since_meas_s < kTimerHoldoffAfterMeasurementSec) {
      return;
    }
  }

  publishGimbalControl(false);
}

void ArmorSolverNode::publishGimbalControl(bool from_measurement)
{
  if (solver_ == nullptr || !enable_) {
    return;
  }

  // Init message
  rm_interfaces::msg::GimbalCmd control_msg;

  // If target never detected
  if (armor_target_.header.frame_id.empty()) {
    fillHoldGimbalCmd(control_msg);
    gimbal_pub_->publish(control_msg);
    solver_->set_interrupted();
    if (from_measurement) {
      last_measurement_pub_wall_ = std::chrono::steady_clock::now();
      has_measurement_pub_ = true;
    }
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
      if (hold_on_temp_lost_ && target_is_temp_lost_) {
        // 目标丢失瞬间立刻原地刹停（下发当前真实姿态 + distance=-1 + fire_advice=false），
        // 绝不再按 EKF 速度外推把云台向一侧甩飞；内部仍保留短暂 TEMP_LOST 窗口供目标闪回秒速重锁。
        fillHoldGimbalCmd(control_msg);
        solver_->set_interrupted();
      } else {
        control_msg = solver_->solve(armor_target_, this->now(), tf2_buffer_);
        // TEMP_LOST 纯预测滑行期绝不盲目开火，并同步复位解算器开火滞回记忆。
        if (target_is_temp_lost_) {
          control_msg.fire_advice = false;
          solver_->resetFireAdvice();
        }
      }
    } else if (another_target_.tracking) {
      control_msg = solver_->solve(another_target_, this->now(), tf2_buffer_);
    } else {
      // 无目标时保持当前云台姿态，不猛甩回 0 度。
      fillHoldGimbalCmd(control_msg);
      solver_->set_interrupted();
    }
  } catch (const std::exception & e) {
    // 捕获并记录具体异常信息
    FYT_ERROR("armor_solver", "Solver encountered an error: {}", e.what());
    fillHoldGimbalCmd(control_msg);
    solver_->set_interrupted();
  } catch (...) {
    // 捕获其他未知异常
    FYT_ERROR("armor_solver", "An unknown error occurred in solver!");
    fillHoldGimbalCmd(control_msg);
    solver_->set_interrupted();
  }

  // 发布控制消息
  gimbal_pub_->publish(control_msg);
  if (from_measurement) {
    last_measurement_pub_wall_ = std::chrono::steady_clock::now();
    has_measurement_pub_ = true;
  }

  if (debug_mode_ && marker_pub_ && marker_pub_->get_subscription_count() > 0) {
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
    {"", 0},  {"outpost", 0}, {"1", 1},     {"2", 2}, {"3", 3},
    {"4", 4}, {"5", 5},       {"guard", 6}, {"7", 7}, {"base", 7}};

  rm_interfaces::msg::Target target = msg;
  const auto it = id_unit8_map.find(msg.id);
  if (it == id_unit8_map.end()) {
    FYT_WARN("armor_solver", "Unknown external target id: {}", msg.id);
    target.id = "unknown";
  }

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
        const auto & p = armor.pose.position;
        if (std::abs(p.z) > 2.0) {
          ++input.rejected_height;
          return true;
        }
        const double dist = std::hypot(std::hypot(p.x, p.y), p.z);
        if (!std::isfinite(dist) || dist < min_armor_distance_ || dist > max_armor_distance_) {
          ++input.rejected_invalid;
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
  target_is_temp_lost_ = tracker_->tracker_state == Tracker::TEMP_LOST;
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
  if (!target.tracking && solver_ != nullptr) {
    solver_->set_interrupted();
  }
  armor_target_ = target;
  target_pub_->publish(target);
  if (immediate_solve_on_measurement_) {
    publishGimbalControl(true);
  }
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
