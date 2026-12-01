/****************************************************************************
 *  Copyright (C) 2021 RoboMaster.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of 
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program. If not, see <http://www.gnu.org/licenses/>.
 ***************************************************************************/

#include "gimbal.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <rcl_interfaces/msg/set_parameters_result.hpp>


namespace roborts_base
{
  Gimbal::Gimbal(std::shared_ptr<roborts_sdk::Handle> handle) : Module("gimbal",handle)
  {
    SDK_Init();
    ROS_Init();
  }

  Gimbal::~Gimbal()
  {
    // if (heartbeat_thread_.joinable())
    // {
    //   heartbeat_thread_.join();
    // }
  }

  void Gimbal::SDK_Init()
  {

    verison_client_ = handle_->CreateClient<roborts_sdk::cmd_version_id, roborts_sdk::cmd_version_id>(UNIVERSAL_CMD_SET, CMD_REPORT_VERSION,
                                                                                                      MANIFOLD2_ADDRESS, CHASSIS_ADDRESS);
    roborts_sdk::cmd_version_id version_cmd;
    version_cmd.version_id = 0;
    Gimbal::shoot_state=roborts_sdk::SHOOT_STOP;
    auto version = std::make_shared<roborts_sdk::cmd_version_id>(version_cmd);
    verison_client_->AsyncSendRequest(version,
                                      [this](roborts_sdk::Client<roborts_sdk::cmd_version_id,
                                                             roborts_sdk::cmd_version_id>::SharedFuture future)
                                      {
                                        RCLCPP_INFO(this->get_logger(),"Gimbal Firmware Version: %d.%d.%d.%d",
                                                 int(future.get()->version_id >> 24 & 0xFF),
                                                 int(future.get()->version_id >> 16 & 0xFF),
                                                 int(future.get()->version_id >> 8 & 0xFF),
                                                 int(future.get()->version_id & 0xFF));
                                      });

    handle_->CreateSubscriber<roborts_sdk::cmd_gimbal_info>(GIMBAL_CMD_SET, CMD_PUSH_GIMBAL_INFO,
                                                            CHASSIS_ADDRESS, MANIFOLD1_ADDRESS,
                                                            std::bind(&Gimbal::GimbalInfoCallback, this, std::placeholders::_1));

    handle_->CreateSubscriber<roborts_sdk::cmd_rpy>(GIMBAL_CMD_SET, CMD_SET_RPY,
                                                        CHASSIS_ADDRESS, BROADCAST_ADDRESS,
                                                        std::bind(&Gimbal::GimbalTFCallback, this, std::placeholders::_1));
    
    handle_->CreateSubscriber<roborts_sdk::cmd_target>(GIMBAL_CMD_SET, CMD_SET_TARGET,
                                                            CHASSIS_ADDRESS, BROADCAST_ADDRESS,
                                                            std::bind(&Gimbal::AnotherTargetCallback, this, std::placeholders::_1));

    gimbal_angle_pub_ = handle_->CreatePublisher<roborts_sdk::cmd_gimbal_angle>(GIMBAL_CMD_SET, CMD_SET_GIMBAL_ANGLE,
                                                                                MANIFOLD1_ADDRESS, CHASSIS_ADDRESS);

    gimbal_cmd_pub_ = handle_->CreatePublisher<roborts_sdk::cmd_gimbal_cmd>(GIMBAL_CMD_SET, CMD_SET_GIMBAL_CMD,
                                                                                MANIFOLD1_ADDRESS, CHASSIS_ADDRESS);  
  
    target_pub_ = handle_->CreatePublisher<roborts_sdk::cmd_target>(GIMBAL_CMD_SET, CMD_SET_TARGET,
                                                                                MANIFOLD1_ADDRESS, MANIFOLD2_ADDRESS);

    fric_wheel_pub_ = handle_->CreatePublisher<roborts_sdk::cmd_fric_wheel_speed>(GIMBAL_CMD_SET, CMD_SET_FRIC_WHEEL_SPEED,
                                                                                  MANIFOLD1_ADDRESS, CHASSIS_ADDRESS);
    gimbal_shoot_pub_ = handle_->CreatePublisher<roborts_sdk::cmd_shoot_info>(GIMBAL_CMD_SET, CMD_SET_SHOOT_INFO,
                                                                              MANIFOLD1_ADDRESS, CHASSIS_ADDRESS);

    // heartbeat_pub_ = handle_->CreatePublisher<roborts_sdk::cmd_heartbeat>(UNIVERSAL_CMD_SET, CMD_HEARTBEAT,
    //                                                                       MANIFOLD1_ADDRESS, CHASSIS_ADDRESS);
    // heartbeat_thread_ = std::thread([this]
    //                                 {
    //                                 roborts_sdk::cmd_heartbeat heartbeat;
    //                                 heartbeat.heartbeat=0;
    //                                 while(rclcpp::ok()){
    //                                   heartbeat_pub_->Publish(heartbeat);
    //                                   std::this_thread::sleep_for(std::chrono::milliseconds(300));
    //                                 } });

    reset_tracker_client_ = this->create_client<std_srvs::srv::Trigger>("/tracker/reset");
  }

  void Gimbal::ROS_Init()
  {

    // ros subscriber
    ros_sub_cmd_gimbal_angle_ = this->create_subscription<rm_interfaces::msg::GimbalCmd>(
        "armor_solver/cmd_gimbal", rclcpp::SensorDataQoS(),
        std::bind(&Gimbal::GimbalCmdCtrlCallback, this, std::placeholders::_1));

    target_sub_ = this->create_subscription<rm_interfaces::msg::Target>(
        "another_target", rclcpp::SensorDataQoS(),
        std::bind(&Gimbal::TargetCallback, this, std::placeholders::_1));

    // gimble_angle_pub_= this->create_subscription<rm_interfaces::msg::GimbalCmd>(
    //     "armor_solver/cmd_gimbal", rclcpp::SensorDataQoS(),
    //     std::bind(&Gimbal::TargetCallback, this, std::placeholders::_1));

    aim_position_pub_ = this->create_publisher<visualization_msgs::msg::Marker>("/aiming_point", 10);
    latency_pub_ = this->create_publisher<std_msgs::msg::Float64>("/latency", 10);
    another_target_pub_ = this->create_publisher<rm_interfaces::msg::Target>("/another_target", 10);
    recive_pub_ = this->create_publisher<roborts_msgs::msg::Rpy>("/recive_angle_", 10);

    timestamp_offset_ = this->declare_parameter("timestamp_offset", 0.0);
    enable_control_ = this->declare_parameter("enable_control", false);
    pitch_feedback_sign_ = this->declare_parameter("pitch_feedback_sign", 1.0);
    if (std::abs(pitch_feedback_sign_) != 1.0) {
      RCLCPP_WARN(get_logger(), "Invalid pitch_feedback_sign=%.3f; falling back to +1.0",
                  pitch_feedback_sign_);
      pitch_feedback_sign_ = 1.0;
    }
    pitch_zero_offset_deg_ = this->declare_parameter("pitch_zero_offset_deg", 0.0);
    if (!std::isfinite(pitch_zero_offset_deg_)) {
      RCLCPP_WARN(get_logger(), "Invalid pitch_zero_offset_deg; falling back to 0.0");
      pitch_zero_offset_deg_ = 0.0;
    }
    pitch_cmd_sign_ = this->declare_parameter("pitch_cmd_sign", 1.0);
    if (std::abs(pitch_cmd_sign_) != 1.0) {
      RCLCPP_WARN(get_logger(), "Invalid pitch_cmd_sign=%.3f; falling back to +1.0",
                  pitch_cmd_sign_);
      pitch_cmd_sign_ = 1.0;
    }
    pitch_cmd_offset_deg_ = this->declare_parameter("pitch_cmd_offset_deg", 0.0);
    if (!std::isfinite(pitch_cmd_offset_deg_)) {
      RCLCPP_WARN(get_logger(), "Invalid pitch_cmd_offset_deg; falling back to 0.0");
      pitch_cmd_offset_deg_ = 0.0;
    }
    gate_distance_by_fire_advice_ =
        this->declare_parameter("gate_distance_by_fire_advice", false);
    unwrap_yaw_to_feedback_ =
        this->declare_parameter("unwrap_yaw_to_feedback", false);
    yaw_limit_enabled_ = this->declare_parameter("yaw_limit_enabled", false);
    min_yaw_deg_ = this->declare_parameter("min_yaw_deg", -45.0);
    max_yaw_deg_ = this->declare_parameter("max_yaw_deg", 45.0);
    if (!std::isfinite(min_yaw_deg_) || !std::isfinite(max_yaw_deg_) ||
        min_yaw_deg_ < -180.0 || max_yaw_deg_ > 180.0 || min_yaw_deg_ >= max_yaw_deg_) {
      RCLCPP_WARN(get_logger(), "Invalid yaw limits [%.2f, %.2f]; falling back to [-45, 45]",
                  min_yaw_deg_, max_yaw_deg_);
      min_yaw_deg_ = -45.0;
      max_yaw_deg_ = 45.0;
    }
    max_cmd_age_s_ = this->declare_parameter("max_cmd_age_s", 0.25);
    if (!std::isfinite(max_cmd_age_s_) || max_cmd_age_s_ <= 0.0) {
      max_cmd_age_s_ = 0.25;
    }
    // 缓存动态参数，消除 1kHz 串口回传与 250Hz 控制回调的热路径参数查表开销。
    param_cb_handle_ = this->add_on_set_parameters_callback(
        [this](const std::vector<rclcpp::Parameter> &params) {
          rcl_interfaces::msg::SetParametersResult result;
          result.successful = true;
          bool next_yaw_limit_enabled = yaw_limit_enabled_;
          double next_min_yaw_deg = min_yaw_deg_;
          double next_max_yaw_deg = max_yaw_deg_;
          for (const auto &p : params) {
            const auto &name = p.get_name();
            if (name == "yaw_limit_enabled" &&
                p.get_type() == rclcpp::ParameterType::PARAMETER_BOOL) {
              next_yaw_limit_enabled = p.as_bool();
            } else if (name == "min_yaw_deg" &&
                       p.get_type() == rclcpp::ParameterType::PARAMETER_DOUBLE &&
                       std::isfinite(p.as_double())) {
              next_min_yaw_deg = p.as_double();
            } else if (name == "max_yaw_deg" &&
                       p.get_type() == rclcpp::ParameterType::PARAMETER_DOUBLE &&
                       std::isfinite(p.as_double())) {
              next_max_yaw_deg = p.as_double();
            }
          }
          if (next_min_yaw_deg < -180.0 || next_max_yaw_deg > 180.0 ||
              next_min_yaw_deg >= next_max_yaw_deg) {
            result.successful = false;
            result.reason = "yaw limits must satisfy -180 <= min_yaw_deg < max_yaw_deg <= 180";
            return result;
          }
          yaw_limit_enabled_ = next_yaw_limit_enabled;
          min_yaw_deg_ = next_min_yaw_deg;
          max_yaw_deg_ = next_max_yaw_deg;
          for (const auto &p : params) {
            const auto &name = p.get_name();
            if (name == "enable_control" &&
                p.get_type() == rclcpp::ParameterType::PARAMETER_BOOL) {
              enable_control_ = p.as_bool();
            } else if (name == "timestamp_offset" &&
                       p.get_type() == rclcpp::ParameterType::PARAMETER_DOUBLE &&
                       std::isfinite(p.as_double())) {
              timestamp_offset_ = p.as_double();
            } else if (name == "pitch_feedback_sign" &&
                       p.get_type() == rclcpp::ParameterType::PARAMETER_DOUBLE) {
              if (std::abs(p.as_double()) != 1.0) {
                result.successful = false;
                result.reason = "pitch_feedback_sign must be +1.0 or -1.0";
                return result;
              }
              pitch_feedback_sign_ = p.as_double();
            } else if (name == "pitch_zero_offset_deg" &&
                       p.get_type() == rclcpp::ParameterType::PARAMETER_DOUBLE &&
                       std::isfinite(p.as_double())) {
              pitch_zero_offset_deg_ = p.as_double();
            } else if (name == "pitch_cmd_sign" &&
                       p.get_type() == rclcpp::ParameterType::PARAMETER_DOUBLE) {
              if (std::abs(p.as_double()) != 1.0) {
                result.successful = false;
                result.reason = "pitch_cmd_sign must be +1.0 or -1.0";
                return result;
              }
              pitch_cmd_sign_ = p.as_double();
            } else if (name == "pitch_cmd_offset_deg" &&
                       p.get_type() == rclcpp::ParameterType::PARAMETER_DOUBLE &&
                       std::isfinite(p.as_double())) {
              pitch_cmd_offset_deg_ = p.as_double();
            } else if (name == "gate_distance_by_fire_advice" &&
                       p.get_type() == rclcpp::ParameterType::PARAMETER_BOOL) {
              gate_distance_by_fire_advice_ = p.as_bool();
            } else if (name == "unwrap_yaw_to_feedback" &&
                       p.get_type() == rclcpp::ParameterType::PARAMETER_BOOL) {
              unwrap_yaw_to_feedback_ = p.as_bool();
            } else if (name == "max_cmd_age_s" &&
                       p.get_type() == rclcpp::ParameterType::PARAMETER_DOUBLE &&
                       std::isfinite(p.as_double()) && p.as_double() > 0.0) {
              max_cmd_age_s_ = p.as_double();
            }
          }
          return result;
        });
    RCLCPP_INFO(
        get_logger(),
        "Control transmission: %s (pitch_sign=%.0f, pitch_zero=%.2f, pitch_cmd_sign=%.0f, "
        "pitch_cmd_offset=%.2f, gate_fire=%s, unwrap_yaw=%s, yaw_limit=%s[%.1f, %.1f])",
        enable_control_ ? "enabled" : "disabled (feedback only)",
        pitch_feedback_sign_,
        pitch_zero_offset_deg_,
        pitch_cmd_sign_,
        pitch_cmd_offset_deg_,
        gate_distance_by_fire_advice_ ? "true" : "false",
        unwrap_yaw_to_feedback_ ? "true" : "false",
        yaw_limit_enabled_ ? "on" : "off",
        min_yaw_deg_,
        max_yaw_deg_);

    tf_broadcaster_ = std::make_shared<tf2_ros::TransformBroadcaster>(this);
    // Services
    // ros_ctrl_fric_wheel_srv_ = this->create_service<roborts_msgs::srv::FricWhl>(
    //     "cmd_fric_wheel", std::bind(&Gimbal::CtrlFricWheelService, this,
    //     std::placeholders::_1, std::placeholders::_2));
    ros_ctrl_fric_wheel_srv_ = this->create_service<roborts_msgs::srv::FricWhl>(
        "cmd_fric_wheel",
        [this](const std::shared_ptr<roborts_msgs::srv::FricWhl::Request> request,
              std::shared_ptr<roborts_msgs::srv::FricWhl::Response> response) {
            this->CtrlFricWheelService(request, response);
    });

    ros_ctrl_shoot_srv_ = this->create_service<roborts_msgs::srv::ShootCmd>(
        "cmd_shoot", 
        [this](const std::shared_ptr<roborts_msgs::srv::ShootCmd::Request> request,
                        std::shared_ptr<roborts_msgs::srv::ShootCmd::Response> response){
                          this->CtrlShootService(request, response);
    });

    // Message Initialization
    timestamp_offset_ = this->get_parameter("timestamp_offset").as_double();
    t.header.stamp = this->now() + rclcpp::Duration::from_seconds(timestamp_offset_);
    gimbal_yaw_tf_.header.frame_id = "chassis";
    gimbal_yaw_tf_.child_frame_id = "gimbal_yaw";
    gimbal_pitch_tf_.header.frame_id = "gimbal_yaw";
    gimbal_pitch_tf_.child_frame_id = "gimbal_pitch";
    t.header.frame_id = "odom";
    t.child_frame_id = "aim_link";
  }

  void Gimbal::GimbalInfoCallback(const std::shared_ptr<roborts_sdk::cmd_gimbal_info> gimbal_info)
  {

    rclcpp::Time current_time = this->get_clock()->now();
    tf2::Quaternion q_1;
    q_1.setRPY(0.0, 0.0, gimbal_info->yaw_ecd_angle / 1800.0 * M_PI);
    // geometry_msgs::msg::Quaternion q_1 = tf2::toMsg(q_);
    gimbal_tf_.header.stamp = current_time;
    gimbal_tf_.transform.rotation = tf2::toMsg(q_1);                            
    gimbal_tf_.transform.translation.x = 0;
    gimbal_tf_.transform.translation.y = 0;
    gimbal_tf_.transform.translation.z = 0.35;
    // tf_broadcaster_->sendTransform(gimbal_tf_);
    // 扣除下位机 pitch 反馈零点偏置，使枪口物理水平时 TF odom->aim_link 俯仰角为 0°。
    const double pitch_deg_cal =
        pitch_feedback_sign_ * (gimbal_info->pitch_gyro_angle / 10.0 - pitch_zero_offset_deg_);
    tf2::Quaternion q_2;
    q_2.setRPY(0.0, pitch_deg_cal * M_PI / 180.0,
               gimbal_info->yaw_gyro_angle / 1800.0 * M_PI);
    geometry_msgs::msg::TransformStamped transform;
    transform.header.frame_id = "odom";
    transform.child_frame_id = "aim_link";
    transform.header.stamp = current_time + rclcpp::Duration::from_seconds(timestamp_offset_);
    transform.transform.rotation = tf2::toMsg(q_2);
    tf_broadcaster_->sendTransform(transform);

    roborts_msgs::msg::Rpy cmd_rpy;
    cmd_rpy.pitch = gimbal_info->pitch_gyro_angle / 10.0;
    cmd_rpy.yaw = gimbal_info->yaw_gyro_angle/ 10.0;
    last_yaw_gyro_deg_.store(cmd_rpy.yaw, std::memory_order_relaxed);
    has_yaw_feedback_.store(true, std::memory_order_relaxed);
    recive_pub_->publish(cmd_rpy);
  }

  void Gimbal::GimbalTFCallback(const std::shared_ptr<roborts_sdk::cmd_rpy> gimbal_tf)
  {
    rclcpp::Time current_time = this->get_clock()->now();
    geometry_msgs::msg::TransformStamped transform;
    transform.header.frame_id = "odom";
    transform.child_frame_id = "gimbal_link";
    const double pitch_deg_cal =
        pitch_feedback_sign_ * (gimbal_tf->pitch / 10.0 - pitch_zero_offset_deg_);
    tf2::Quaternion q;
    q.setRPY(0.0, pitch_deg_cal * M_PI / 180.0,
             gimbal_tf->yaw / 1800.0 * M_PI);
    transform.header.stamp = current_time + rclcpp::Duration::from_seconds(timestamp_offset_);
    transform.transform.rotation = tf2::toMsg(q);
    tf_broadcaster_->sendTransform(transform);
  }

  // void Gimbal::GimbalAngleCtrlCallback(const rm_interfaces::msg::GimbalCmd::ConstSharedPtr &msg)
  // {

  //   roborts_sdk::cmd_gimbal_angle gimbal_angle;
  //   gimbal_angle.ctrl.bit.pitch_mode = 0;
  //   gimbal_angle.ctrl.bit.yaw_mode = 0;
  //   gimbal_angle.pitch = msg->pitch * 1024;
  //   gimbal_angle.yaw = msg->yaw * 1024;

  //   gimbal_angle_pub_->Publish(gimbal_angle);
  //   RCLCPP_INFO(this->get_logger(), "GimbalAngle publish pitch=%f yaw=%f", msg->pitch,msg->yaw);
  // }


  // void Gimbal::GimbalAngleCtrlCallback(const roborts_msgs::msg::GimbalAngle::ConstSharedPtr &msg)
  // {

  //   roborts_sdk::cmd_gimbal_angle gimbal_angle;
  //   gimbal_angle.ctrl.bit.pitch_mode = msg->pitch_mode;
  //   gimbal_angle.ctrl.bit.yaw_mode = msg->yaw_mode;
  //   gimbal_angle.pitch = msg->pitch_angle * 1800 / M_PI;
  //   gimbal_angle.yaw = msg->yaw_angle * 1800 / M_PI;

  //   gimbal_angle_pub_->Publish(gimbal_angle);
  // }
  

  void Gimbal::GimbalCmdCtrlCallback(const rm_interfaces::msg::GimbalCmd::ConstSharedPtr &msg)
  {
    if (!enable_control_) {
      return;
    }

    // 拦截过旧的控制指令，避免解算节点卡顿后向云台下发陈旧角度。
    if (msg->header.stamp.sec != 0 || msg->header.stamp.nanosec != 0) {
      const double age_s = (this->get_clock()->now() - rclcpp::Time(msg->header.stamp)).seconds();
      if (std::isfinite(age_s) && age_s > max_cmd_age_s_) {
        RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000,
                             "Ignoring stale gimbal command (age=%.3fs > %.3fs)",
                             age_s, max_cmd_age_s_);
        return;
      }
    }

    const auto wrapDeg = [](double deg) {
      double wrapped = std::fmod(deg + 180.0, 360.0);
      if (wrapped < 0.0) wrapped += 360.0;
      return wrapped - 180.0;
    };

    roborts_sdk::cmd_gimbal_cmd gimbal_cmd{};
    const auto convert = [](double value, double scale, int16_t &out) {
      const double scaled = value * scale;
      if (!std::isfinite(scaled)) {
        return false;
      }
      const double rounded = std::round(scaled);
      if (rounded < std::numeric_limits<int16_t>::min() ||
          rounded > std::numeric_limits<int16_t>::max()) {
        return false;
      }
      out = static_cast<int16_t>(rounded);
      return true;
    };
    double yaw_out_deg = wrapDeg(msg->yaw);
    double yaw_diff_out_deg = msg->yaw_diff;
    bool fire_advice_out = msg->fire_advice;
    if (yaw_limit_enabled_ && min_yaw_deg_ < max_yaw_deg_) {
      const double clamped_yaw = std::max(min_yaw_deg_, std::min(max_yaw_deg_, yaw_out_deg));
      if (clamped_yaw != yaw_out_deg) {
        yaw_out_deg = clamped_yaw;
        fire_advice_out = false;
        if (has_yaw_feedback_.load(std::memory_order_relaxed)) {
          const double fb_yaw_deg = last_yaw_gyro_deg_.load(std::memory_order_relaxed);
          if (std::isfinite(fb_yaw_deg)) {
            yaw_diff_out_deg = wrapDeg(yaw_out_deg - fb_yaw_deg);
          }
        }
      }
    }
    if (unwrap_yaw_to_feedback_ && has_yaw_feedback_.load(std::memory_order_relaxed)) {
      const double fb_yaw_deg = last_yaw_gyro_deg_.load(std::memory_order_relaxed);
      if (std::isfinite(fb_yaw_deg)) {
        yaw_out_deg = fb_yaw_deg + wrapDeg(yaw_out_deg - fb_yaw_deg);
      }
    }
    // 仅做 [-90°, 90°] 宽安全保护，不施加窄俯仰限幅，90° 以内角度正常放行。
    const double pitch_out_deg =
        std::max(-90.0, std::min(90.0, pitch_cmd_sign_ * msg->pitch + pitch_cmd_offset_deg_));
    const double pitch_diff_out_deg = pitch_cmd_sign_ * msg->pitch_diff;
    const double distance_out =
        (gate_distance_by_fire_advice_ && !fire_advice_out) ? -1.0 : msg->distance;
    if (!convert(pitch_out_deg, 10.0, gimbal_cmd.pitch) ||
        !convert(yaw_out_deg, 10.0, gimbal_cmd.yaw) ||
        !convert(pitch_diff_out_deg, 10.0, gimbal_cmd.pitch_diff) ||
        !convert(yaw_diff_out_deg, 10.0, gimbal_cmd.yaw_diff) ||
        !convert(distance_out, 1000.0, gimbal_cmd.distance)) {
      RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000,
                          "Ignoring non-finite or out-of-range gimbal command");
      return;
    }
    gimbal_cmd.fire_advice = fire_advice_out;

    // 0x0306 carries fire_advice already. Do not synthesize extra 0x0305 commands.
    gimbal_cmd_pub_->Publish(gimbal_cmd);
  }

  void Gimbal::RpyCmdCtrlCallback(const std::shared_ptr<roborts_sdk::cmd_rpy> &msg)
  {

    roborts_msgs::msg::Rpy rpy;
    rpy.pitch = msg->pitch * 1800 / M_PI;
    rpy.yaw = msg->yaw * 1800 / M_PI;
    rpy.roll = msg->roll * 1800 / M_PI;

    rpy_pub_->publish(rpy);
  }

  void Gimbal::AimPositionCmdCtrlCallback(const std::shared_ptr<visualization_msgs::msg::Marker> &msg)
  {

    visualization_msgs::msg::Marker aim_position;
    aim_position.pose.position.x = msg->pose.position.x;
    aim_position.pose.position.y = msg->pose.position.y;
    aim_position.pose.position.z = msg->pose.position.z;

    aim_position_pub_->publish(aim_position);
  }

  void Gimbal::TargetCallback(const rm_interfaces::msg::Target::ConstSharedPtr &msg)
  {
    if (!enable_control_) {
      return;
    }
    const static std::map<std::string, uint8_t> id_unit8_map{
      {"", 0},  {"outpost", 0}, {"1", 1}, {"2", 2},     {"3", 3},
      {"4", 4}, {"5", 5},       {"guard", 6}, {"7", 7}, {"base", 7}};

    roborts_sdk::cmd_target target{};
    target.ctrl.bit.tracking = msg->tracking;
    const auto it = id_unit8_map.find(msg->id);
    if (it != id_unit8_map.end()) {
      target.ctrl.bit.id = it->second;
    } else {
      RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000,
                           "Unknown target id '%s', mapping to 0", msg->id.c_str());
      target.ctrl.bit.id = 0;
    }
    target.ctrl.bit.armors_num = msg->armors_num;
    // 三维空间中的位置
    target.x = msg->position.x;
    target.y = msg->position.y;
    target.z = msg->position.z;
    target.yaw = msg->yaw;
    // 三维空间中的速度
    target.vx = msg->velocity.x;
    target.vy = msg->velocity.y;
    target.vz = msg->velocity.z;
    target.v_yaw = msg->v_yaw;
    target.radius_1 = msg->radius_1;
    target.radius_2 = msg->radius_2;
    target.d_za = msg->d_za;
    target.d_zc = msg->d_zc;
    target.yaw_diff = msg->yaw_diff;
    target.position_diff = msg->position_diff;

    RCLCPP_INFO(this->get_logger(), "target_pub_  send");
    target_pub_->Publish(target);
  }

  void Gimbal::AnotherTargetCallback(const std::shared_ptr<roborts_sdk::cmd_target> &msg)
  {
      RCLCPP_INFO(this->get_logger(),"Access Successful");
      if (!msg) {
          RCLCPP_ERROR(this->get_logger(), "Received null msg in AnotherTargetCallback!");
          return;
      }

      const static std::array<std::string, 8> id_to_string = {
          "outpost", "1", "2", "3", "4", "5", "guard", "base"
      };

      rm_interfaces::msg::Target target;
      target.tracking = msg->ctrl.bit.tracking;

      if (msg->ctrl.bit.id < id_to_string.size()) {
          target.id = id_to_string[msg->ctrl.bit.id];
      } else {
          RCLCPP_WARN(this->get_logger(), "Invalid ID: %d", msg->ctrl.bit.id);
          target.id = "unknown";
      }

      target.armors_num = msg->ctrl.bit.armors_num;

      // 三维空间中的位置
      target.position.x = msg->x;
      target.position.y = msg->y;
      target.position.z = msg->z;
      target.yaw = msg->yaw;

      // 三维空间中的速度
      target.velocity.x = msg->vx;
      target.velocity.y = msg->vy;
      target.velocity.z = msg->vz;
      target.v_yaw = msg->v_yaw;

      target.radius_1 = msg->radius_1;
      target.radius_2 = msg->radius_2;
      target.d_za = msg->d_za;
      target.d_zc = msg->d_zc;

      if (!another_target_pub_) {
          RCLCPP_ERROR(this->get_logger(), "another_target_pub_ is null!");
          return;
      }

      another_target_pub_->publish(target);
  }

  void Gimbal::resetTracker()
  {
    if (!reset_tracker_client_->service_is_ready()) {
      RCLCPP_WARN(get_logger(), "Service not ready, skipping tracker reset");
      return;
    }

    auto request = std::make_shared<std_srvs::srv::Trigger::Request>();
    reset_tracker_client_->async_send_request(request);
    RCLCPP_INFO(this->get_logger(), "Reset tracker!");
  }

  bool Gimbal::CtrlFricWheelService(const std::shared_ptr<roborts_msgs::srv::FricWhl::Request> &req,
                                    std::shared_ptr<roborts_msgs::srv::FricWhl::Response> &res)
  {
    if (!get_parameter("enable_control").as_bool()) {
      res->received = false;
      return false;
    }
    roborts_sdk::cmd_fric_wheel_speed fric_speed;
    if (req->open)
    {
      fric_speed.left = 1240;
      fric_speed.right = 1240;
    }
    else
    {
      fric_speed.left = 1000;
      fric_speed.right = 1000;
    }
    fric_wheel_pub_->Publish(fric_speed);
    res->received = true;
    return true;
  }
  void Gimbal::CtrlShootService(const std::shared_ptr<roborts_msgs::srv::ShootCmd::Request> &req,
                        std::shared_ptr<roborts_msgs::srv::ShootCmd::Response> &res)
  {
    if (!get_parameter("enable_control").as_bool()) {
      res->received = false;
      return;
    }
    roborts_sdk::cmd_shoot_info gimbal_shoot;
    uint16_t default_freq = 1500;
    switch (static_cast<roborts_sdk::shoot_cmd_e>(req->mode))
    {
    case roborts_sdk::SHOOT_STOP:
      gimbal_shoot.shoot_cmd = roborts_sdk::SHOOT_STOP;
      gimbal_shoot.shoot_add_num = 0;
      gimbal_shoot.shoot_freq = 0;
      break;
    case roborts_sdk::SHOOT_ONCE:
      if (req->number != 0)
      {
        gimbal_shoot.shoot_cmd = roborts_sdk::SHOOT_ONCE;
        gimbal_shoot.shoot_add_num = req->number;
        gimbal_shoot.shoot_freq = default_freq;
      }
      else
      {
        gimbal_shoot.shoot_cmd = roborts_sdk::SHOOT_ONCE;
        gimbal_shoot.shoot_add_num = 1;
        gimbal_shoot.shoot_freq = default_freq;
      }
      break;
    case roborts_sdk::SHOOT_CONTINUOUS:
      gimbal_shoot.shoot_cmd = roborts_sdk::SHOOT_CONTINUOUS;
      gimbal_shoot.shoot_add_num = req->number;
      gimbal_shoot.shoot_freq = default_freq;
      break;
    default:
      return ;
    }
    gimbal_shoot_pub_->Publish(gimbal_shoot);

    res->received = true;
    return ;
  }
}
