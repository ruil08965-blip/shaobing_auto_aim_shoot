#include <atomic>
#include <chrono>
#include <cmath>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "MvCameraControl.h"
// ROS
#include <camera_info_manager/camera_info_manager.hpp>
#include <rclcpp/logging.hpp>
#include <rclcpp/rclcpp.hpp>
#include <rclcpp/utilities.hpp>
#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>

#include "hik_camera/camera_geometry.hpp"
#include "hik_camera/camera_timestamp.hpp"
#include "rm_interfaces/msg/pipeline_timing.hpp"
#include "rm_utils/performance/stage_timings.hpp"

namespace hik_camera
{
struct CameraCloser
{
  void operator()(void * handle) const
  {
    if (!handle) return;
    MV_CC_StopGrabbing(handle);
    MV_CC_CloseDevice(handle);
    MV_CC_DestroyHandle(handle);
  }
};

class HikCameraNode : public rclcpp::Node
{
public:
  explicit HikCameraNode(const rclcpp::NodeOptions & options) : Node("hik_camera", options)
  {
    RCLCPP_INFO(this->get_logger(), "Starting HikCameraNode!");

    bool use_sensor_data_qos = this->declare_parameter("use_sensor_data_qos", true);
    auto qos =
      use_sensor_data_qos ? rclcpp::SensorDataQoS().keep_last(1) : rclcpp::QoS(rclcpp::KeepLast(1));
    image_pub_ = this->create_publisher<sensor_msgs::msg::Image>("image_raw", qos);
    camera_info_pub_ = this->create_publisher<sensor_msgs::msg::CameraInfo>("camera_info", qos);

    rcl_interfaces::msg::ParameterDescriptor timing_descriptor;
    timing_descriptor.read_only = true;
    timing_descriptor.description = "Low-rate timing collection; change YAML and restart camera";
    timing_enabled_ = declare_parameter("timing.enabled", true, timing_descriptor);
    const double timing_interval = declare_parameter("timing.interval", 2.0, timing_descriptor);
    if (!std::isfinite(timing_interval) || timing_interval <= 0)
      throw std::invalid_argument("Camera timing.interval must be finite and positive");
    if (timing_enabled_) {
      timings_ = std::make_unique<fyt::performance::StageTimings>(
        std::vector<std::string>{"sdk_wait_ms", "pixel_convert_ms", "image_publish_ms"},
        timing_interval);
      timing_pub_ = create_publisher<rm_interfaces::msg::PipelineTiming>(
        "~/timing", rclcpp::SensorDataQoS().keep_last(1));
    }

    rcl_interfaces::msg::ParameterDescriptor bayer_descriptor;
    bayer_descriptor.read_only = true;
    bayer_descriptor.description = "Bayer demosaic quality: 0=nearest, 1=bilinear, 2=Hamilton";
    const int64_t bayer_quality =
      declare_parameter<int64_t>("bayer_cvt_quality", 1, bayer_descriptor);
    if (bayer_quality < 0 || bayer_quality > 2)
      throw std::invalid_argument("bayer_cvt_quality must be 0, 1, or 2");
    bayer_cvt_quality_ = static_cast<unsigned int>(bayer_quality);

    rcl_interfaces::msg::ParameterDescriptor offset_descriptor;
    offset_descriptor.description =
      "Signed camera timestamp offset in milliseconds (added after half-exposure midpoint)";
    const double initial_offset_ms =
      declare_parameter("timestamp_offset_ms", 0.0, offset_descriptor);
    if (!std::isfinite(initial_offset_ms) || std::abs(initial_offset_ms) > 500.0)
      throw std::invalid_argument("timestamp_offset_ms must be finite and within [-500, 500]");
    timestamp_offset_ms_.store(initial_offset_ms, std::memory_order_relaxed);

    // Wait for and configure physical camera on startup.
    if (!openAndConfigureCamera(true)) {
      throw std::runtime_error("Camera startup interrupted");
    }

    // Load camera info
    camera_name_ = this->declare_parameter("camera_name", "narrow_stereo");
    camera_info_manager_ =
      std::make_unique<camera_info_manager::CameraInfoManager>(this, camera_name_);
    auto camera_info_url =
      this->declare_parameter("camera_info_url", "package://hik_camera/config/camera_info.yaml");
    if (camera_info_manager_->validateURL(camera_info_url)) {
      if (!camera_info_manager_->loadCameraInfo(camera_info_url))
        throw std::runtime_error("Cannot load full-sensor camera calibration");
      const auto native_info = camera_info_manager_->getCameraInfo();
      if (native_info.width != sensor_width_ || native_info.height != sensor_height_)
        throw std::runtime_error("Camera calibration must match the 1440x1080 full sensor");
      camera_info_msg_ = native_info;
      RCLCPP_INFO(
        get_logger(), "Full-sensor CameraInfo for 1440x1080: fx=%.6f fy=%.6f cx=%.6f cy=%.6f",
        camera_info_msg_.k[0], camera_info_msg_.k[4], camera_info_msg_.k[2], camera_info_msg_.k[5]);
    } else {
      throw std::runtime_error("Invalid camera info URL: " + camera_info_url);
    }

    params_callback_handle_ = this->add_on_set_parameters_callback(
      std::bind(&HikCameraNode::parametersCallback, this, std::placeholders::_1));

    capture_thread_ = std::thread{[this]() -> void { captureLoop(); }};
  }

  ~HikCameraNode() override
  {
    running_.store(false, std::memory_order_relaxed);
    if (capture_thread_.joinable()) {
      capture_thread_.join();
    }
    std::lock_guard<std::mutex> lock(handle_mutex_);
    closeCameraHandleLocked();
    RCLCPP_INFO(this->get_logger(), "HikCameraNode destroyed!");
  }

private:
  static constexpr int kGrabTimeoutMs = 200;
  static constexpr int kMaxSoftFailures = 5;

  static void checkSdk(int status, const std::string & operation)
  {
    if (status != MV_OK)
      throw std::runtime_error(
        operation + " failed, SDK status=" + std::to_string(static_cast<unsigned int>(status)));
  }

  unsigned int readInteger(void * handle, const char * name)
  {
    MVCC_INTVALUE value{};
    checkSdk(MV_CC_GetIntValue(handle, name, &value), std::string("Read ") + name);
    return value.nCurValue;
  }

  void closeCameraHandleLocked() noexcept
  {
    if (!camera_handle_) return;
    MV_CC_StopGrabbing(camera_handle_);
    MV_CC_CloseDevice(camera_handle_);
    MV_CC_DestroyHandle(camera_handle_);
    camera_handle_ = nullptr;
  }

  void lockManualModes(void * handle)
  {
    const auto try_enum = [this, handle](const char * key, unsigned int value) {
      const int status = MV_CC_SetEnumValue(handle, key, value);
      if (status != MV_OK) {
        RCLCPP_WARN(
          get_logger(), "Could not lock %s=%u (SDK status=0x%x); continuing", key, value, status);
      }
    };
    try_enum("TriggerMode", MV_TRIGGER_MODE_OFF);
    try_enum("ExposureAuto", MV_EXPOSURE_AUTO_MODE_OFF);
    try_enum("GainAuto", 0);
    try_enum("BalanceWhiteAuto", MV_BALANCEWHITE_AUTO_OFF);

    const int node_status = MV_CC_SetImageNodeNum(handle, 1);
    if (node_status != MV_OK) {
      RCLCPP_WARN(get_logger(), "MV_CC_SetImageNodeNum(1) returned 0x%x; continuing", node_status);
    }
    const int bayer_status = MV_CC_SetBayerCvtQuality(handle, bayer_cvt_quality_);
    if (bayer_status != MV_OK) {
      RCLCPP_WARN(
        get_logger(), "MV_CC_SetBayerCvtQuality(%u) returned 0x%x; continuing", bayer_cvt_quality_,
        bayer_status);
    }
  }

  void configureFullSensor(void * handle, bool declare_ros_params)
  {
    if (declare_ros_params) {
      rcl_interfaces::msg::ParameterDescriptor descriptor;
      descriptor.read_only = true;
      descriptor.description = "Full-sensor capture locked to native 1440x1080; restart required";
      const auto width = declare_parameter<int64_t>("image_width", 1440, descriptor);
      const auto height = declare_parameter<int64_t>("image_height", 1080, descriptor);
      if (width != 1440 || height != 1080)
        throw std::invalid_argument("Camera capture is locked to native 1440x1080");
    }
    sensor_width_ = readInteger(handle, "WidthMax");
    sensor_height_ = readInteger(handle, "HeightMax");
    if (sensor_width_ != 1440 || sensor_height_ != 1080)
      throw std::runtime_error("Expected a native 1440x1080 sensor matching the calibration");
    offset_x_ = offset_y_ = 0;
    const auto set = [this, handle](const char * name, unsigned int value) {
      checkSdk(MV_CC_SetIntValue(handle, name, value), std::string("Set ") + name);
      if (readInteger(handle, name) != value)
        throw std::runtime_error(std::string("Camera did not apply ") + name);
    };
    set("OffsetX", 0);
    set("OffsetY", 0);
    set("Width", 1440);
    set("Height", 1080);
    set("OffsetX", offset_x_);
    set("OffsetY", offset_y_);
    if (declare_ros_params) {
      rcl_interfaces::msg::ParameterDescriptor descriptor;
      descriptor.read_only = true;
      descriptor.description = "Full-sensor capture locked to native 1440x1080; restart required";
      declare_parameter<int64_t>("roi_offset_x", offset_x_, descriptor);
      declare_parameter<int64_t>("roi_offset_y", offset_y_, descriptor);
    }
    RCLCPP_INFO(
      get_logger(), "Full-sensor capture 1440x1080 at (%u,%u), sensor %ux%u; no crop or resize",
      offset_x_, offset_y_, sensor_width_, sensor_height_);
  }

  void configureExposureAndGain(void * handle, bool declare_ros_params)
  {
    double exposure_time = exposure_time_us_.load(std::memory_order_relaxed);
    double gain = gain_.load(std::memory_order_relaxed);
    if (declare_ros_params) {
      rcl_interfaces::msg::ParameterDescriptor param_desc;
      MVCC_FLOATVALUE f_value{};
      param_desc.floating_point_range.resize(1);
      param_desc.floating_point_range[0].step = 0.0;

      param_desc.description = "Exposure time in microseconds";
      if (MV_CC_GetFloatValue(handle, "ExposureTime", &f_value) != MV_OK)
        throw std::runtime_error("Cannot read camera ExposureTime range");
      param_desc.floating_point_range[0].from_value = f_value.fMin;
      param_desc.floating_point_range[0].to_value = f_value.fMax;
      exposure_time = this->declare_parameter("exposure_time", 5000.0, param_desc);
      exposure_time_us_.store(exposure_time, std::memory_order_relaxed);

      param_desc.description = "Gain";
      if (MV_CC_GetFloatValue(handle, "Gain", &f_value) != MV_OK)
        throw std::runtime_error("Cannot read camera Gain range");
      param_desc.floating_point_range[0].from_value = f_value.fMin;
      param_desc.floating_point_range[0].to_value = f_value.fMax;
      gain = this->declare_parameter("gain", static_cast<double>(f_value.fCurValue), param_desc);
      gain_.store(gain, std::memory_order_relaxed);
    }

    if (MV_CC_SetFloatValue(handle, "ExposureTime", static_cast<float>(exposure_time)) != MV_OK)
      throw std::runtime_error("Cannot apply camera ExposureTime");
    if (MV_CC_SetFloatValue(handle, "Gain", static_cast<float>(gain)) != MV_OK)
      throw std::runtime_error("Cannot apply camera Gain");
    RCLCPP_INFO(
      get_logger(), "Applied ExposureTime=%.1f us, Gain=%.2f, BayerCvtQuality=%u", exposure_time,
      gain, bayer_cvt_quality_);
  }

  void configureFrameRate(void * handle, bool declare_ros_params)
  {
    if (declare_ros_params) {
      rcl_interfaces::msg::ParameterDescriptor descriptor;
      descriptor.read_only = true;
      descriptor.description =
        "0 disables camera frame-rate limiting; positive values request a cap";
      requested_frame_rate_ = declare_parameter("frame_rate", 0.0, descriptor);
      if (!std::isfinite(requested_frame_rate_) || requested_frame_rate_ < 0)
        throw std::invalid_argument("frame_rate must be zero or a positive finite value");
    }
    const double rate = requested_frame_rate_;
    checkSdk(
      MV_CC_SetBoolValue(handle, "AcquisitionFrameRateEnable", rate > 0),
      "Set AcquisitionFrameRateEnable");
    if (rate > 0)
      checkSdk(
        MV_CC_SetFloatValue(handle, "AcquisitionFrameRate", static_cast<float>(rate)),
        "Set AcquisitionFrameRate");
    bool enabled = false;
    checkSdk(
      MV_CC_GetBoolValue(handle, "AcquisitionFrameRateEnable", &enabled),
      "Read AcquisitionFrameRateEnable");
    if (enabled != (rate > 0)) throw std::runtime_error("Camera frame-rate limit was not applied");
    MVCC_FLOATVALUE resulting{};
    checkSdk(
      MV_CC_GetFloatValue(handle, "ResultingFrameRate", &resulting), "Read ResultingFrameRate");
    if (declare_ros_params) {
      rcl_interfaces::msg::ParameterDescriptor descriptor;
      descriptor.read_only = true;
      descriptor.description =
        "0 disables camera frame-rate limiting; positive values request a cap";
      declare_parameter("frame_rate_limit_enabled", enabled, descriptor);
      declare_parameter(
        "device_resulting_fps", static_cast<double>(resulting.fCurValue), descriptor);
    }
    RCLCPP_INFO(
      get_logger(),
      "Camera frame-rate limiter %s, requested %.1f; device reports %.1f fps capability",
      enabled ? "enabled" : "disabled", rate, resulting.fCurValue);
  }

  bool openAndConfigureCamera(bool initial_startup)
  {
    MV_CC_DEVICE_INFO_LIST device_list{};
    int status = MV_CC_EnumDevices(MV_USB_DEVICE, &device_list);
    if (initial_startup) {
      RCLCPP_INFO(get_logger(), "Found camera count = %d", device_list.nDeviceNum);
      while (device_list.nDeviceNum == 0 && running_.load(std::memory_order_relaxed) &&
             rclcpp::ok()) {
        RCLCPP_ERROR(get_logger(), "No camera found! Enum state: [0x%x]", status);
        std::this_thread::sleep_for(std::chrono::seconds(1));
        status = MV_CC_EnumDevices(MV_USB_DEVICE, &device_list);
      }
      if (!running_.load(std::memory_order_relaxed) || !rclcpp::ok()) return false;
    } else {
      if (status != MV_OK || device_list.nDeviceNum == 0) return false;
    }

    void * new_handle = nullptr;
    checkSdk(MV_CC_CreateHandle(&new_handle, device_list.pDeviceInfo[0]), "CreateHandle");
    std::unique_ptr<void, CameraCloser> guard(new_handle);
    checkSdk(MV_CC_OpenDevice(new_handle), "OpenDevice");
    lockManualModes(new_handle);
    configureFullSensor(new_handle, initial_startup);
    checkSdk(MV_CC_GetImageInfo(new_handle, &img_info_), "GetImageInfo");
    configureExposureAndGain(new_handle, initial_startup);
    configureFrameRate(new_handle, initial_startup);
    checkSdk(MV_CC_StartGrabbing(new_handle), "StartGrabbing");

    {
      std::lock_guard<std::mutex> lock(handle_mutex_);
      closeCameraHandleLocked();
      camera_handle_ = guard.release();
    }
    return true;
  }

  void sleepInterruptibleMs(int total_ms) const
  {
    for (int elapsed = 0;
         elapsed < total_ms && running_.load(std::memory_order_relaxed) && rclcpp::ok();
         elapsed += 50) {
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
  }

  void reconnectCamera()
  {
    RCLCPP_WARN(
      get_logger(), "Camera stream stalled after %d failures; closing handle and reconnecting...",
      fail_count_);
    {
      std::lock_guard<std::mutex> lock(handle_mutex_);
      closeCameraHandleLocked();
    }
    while (running_.load(std::memory_order_relaxed) && rclcpp::ok()) {
      try {
        if (openAndConfigureCamera(false)) {
          fail_count_ = 0;
          RCLCPP_INFO(get_logger(), "Camera reconnected and streaming resumed!");
          return;
        }
      } catch (const std::exception & error) {
        RCLCPP_WARN_THROTTLE(
          get_logger(), *get_clock(), 2000, "Camera reconnect attempt failed: %s", error.what());
      }
      RCLCPP_WARN_THROTTLE(
        get_logger(), *get_clock(), 2000, "Waiting for Hikvision USB camera to reappear...");
      sleepInterruptibleMs(500);
    }
  }

  void captureLoop()
  {
    MV_FRAME_OUT out_frame{};
    RCLCPP_INFO(this->get_logger(), "Publishing image (intra-process zero-copy ready, depth=1)!");

    while (running_.load(std::memory_order_relaxed) && rclcpp::ok()) {
      void * handle = nullptr;
      {
        std::lock_guard<std::mutex> lock(handle_mutex_);
        handle = camera_handle_;
      }
      if (!handle) {
        reconnectCamera();
        continue;
      }

      const auto wait_start = std::chrono::steady_clock::now();
      const int status = MV_CC_GetImageBuffer(handle, &out_frame, kGrabTimeoutMs);
      const auto wait_end = std::chrono::steady_clock::now();
      if (status == MV_OK) {
        // Sample host time BEFORE pixel conversion and align to exposure midpoint.
        const int64_t capture_now_ns = this->now().nanoseconds();
        const int64_t stamp_ns = timestamp_tracker_.computeStampNs(
          capture_now_ns, exposure_time_us_.load(std::memory_order_relaxed),
          timestamp_offset_ms_.load(std::memory_order_relaxed));

        if (out_frame.stFrameInfo.nWidth != 1440 || out_frame.stFrameInfo.nHeight != 1080) {
          MV_CC_FreeImageBuffer(handle, &out_frame);
          RCLCPP_ERROR_THROTTLE(
            get_logger(), *get_clock(), 2000,
            "Unexpected frame size %ux%u (expected 1440x1080); triggering reconnect",
            out_frame.stFrameInfo.nWidth, out_frame.stFrameInfo.nHeight);
          fail_count_ = kMaxSoftFailures;
          reconnectCamera();
          continue;
        }

        auto img_msg = std::make_unique<sensor_msgs::msg::Image>();
        img_msg->header.stamp = rclcpp::Time(stamp_ns, this->get_clock()->get_clock_type());
        img_msg->header.frame_id = "camera_optical_frame";
        img_msg->encoding = "rgb8";
        img_msg->height = out_frame.stFrameInfo.nHeight;
        img_msg->width = out_frame.stFrameInfo.nWidth;
        img_msg->step = out_frame.stFrameInfo.nWidth * 3;
        img_msg->data.resize(static_cast<size_t>(img_msg->step) * img_msg->height);

        MV_CC_PIXEL_CONVERT_PARAM convert_param{};
        convert_param.nWidth = out_frame.stFrameInfo.nWidth;
        convert_param.nHeight = out_frame.stFrameInfo.nHeight;
        convert_param.pDstBuffer = img_msg->data.data();
        convert_param.nDstBufferSize = static_cast<unsigned int>(img_msg->data.size());
        convert_param.pSrcData = out_frame.pBufAddr;
        convert_param.nSrcDataLen = out_frame.stFrameInfo.nFrameLen;
        convert_param.enSrcPixelType = out_frame.stFrameInfo.enPixelType;
        convert_param.enDstPixelType = PixelType_Gvsp_RGB8_Packed;

        const auto convert_start = std::chrono::steady_clock::now();
        const int convert_status = MV_CC_ConvertPixelType(handle, &convert_param);
        const auto convert_end = std::chrono::steady_clock::now();
        MV_CC_FreeImageBuffer(handle, &out_frame);
        if (convert_status != MV_OK) {
          RCLCPP_ERROR_THROTTLE(
            get_logger(), *get_clock(), 2000, "Pixel conversion failed: 0x%x", convert_status);
          continue;
        }

        const auto header = img_msg->header;
        auto info_msg = std::make_unique<sensor_msgs::msg::CameraInfo>(camera_info_msg_);
        info_msg->header = header;

        const auto publish_start = std::chrono::steady_clock::now();
        camera_info_pub_->publish(std::move(info_msg));
        image_pub_->publish(std::move(img_msg));
        const auto publish_end = std::chrono::steady_clock::now();

        fail_count_ = 0;
        if (timing_enabled_) {
          const auto ms = [](std::chrono::steady_clock::duration elapsed) {
            return std::chrono::duration<double, std::milli>(elapsed).count();
          };
          recordTimings(
            header, {ms(wait_end - wait_start), ms(convert_end - convert_start),
                     ms(publish_end - publish_start)});
        }
      } else {
        ++fail_count_;
        if (fail_count_ < kMaxSoftFailures) {
          RCLCPP_WARN_THROTTLE(
            get_logger(), *get_clock(), 1000, "Get buffer failed (%d/%d)! nRet: [0x%x]",
            fail_count_, kMaxSoftFailures, status);
          MV_CC_StopGrabbing(handle);
          MV_CC_StartGrabbing(handle);
        } else {
          reconnectCamera();
        }
      }
    }
  }

  void recordTimings(const std_msgs::msg::Header & header, const std::vector<double> & values)
  {
    const double steady_seconds =
      std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    timings_->add(values);
    if (!timings_->ready(steady_seconds)) return;
    const auto snapshot = timings_->take(steady_seconds);
    rm_interfaces::msg::PipelineTiming message;
    message.header = header;
    message.stage = rm_interfaces::msg::PipelineTiming::CAMERA;
    message.sample_count = snapshot.sample_count;
    message.window_seconds = snapshot.window_seconds;
    message.labels = snapshot.labels;
    message.mean_ms = snapshot.mean_ms;
    message.p95_ms = snapshot.p95_ms;
    message.max_ms = snapshot.max_ms;
    timing_pub_->publish(message);
    RCLCPP_INFO(
      get_logger(),
      "Camera timing n=%u mean/P95 ms: SDK wait %.2f/%.2f, convert %.2f/%.2f, publish %.2f/%.2f",
      snapshot.sample_count, snapshot.mean_ms[0], snapshot.p95_ms[0], snapshot.mean_ms[1],
      snapshot.p95_ms[1], snapshot.mean_ms[2], snapshot.p95_ms[2]);
  }

  rcl_interfaces::msg::SetParametersResult parametersCallback(
    const std::vector<rclcpp::Parameter> & parameters)
  {
    rcl_interfaces::msg::SetParametersResult result;
    result.successful = true;
    std::lock_guard<std::mutex> lock(handle_mutex_);
    for (const auto & param : parameters) {
      if (param.get_name() == "exposure_time") {
        const double value = param.as_double();
        if (!std::isfinite(value) || value <= 0.0) {
          result.successful = false;
          result.reason = "exposure_time must be finite and positive";
          continue;
        }
        if (camera_handle_) {
          const int status =
            MV_CC_SetFloatValue(camera_handle_, "ExposureTime", static_cast<float>(value));
          if (MV_OK != status) {
            result.successful = false;
            result.reason = "Failed to set exposure time, status = " + std::to_string(status);
            continue;
          }
        }
        exposure_time_us_.store(value, std::memory_order_relaxed);
      } else if (param.get_name() == "gain") {
        const double value = param.as_double();
        if (!std::isfinite(value) || value < 0.0) {
          result.successful = false;
          result.reason = "gain must be finite and non-negative";
          continue;
        }
        if (camera_handle_) {
          const int status = MV_CC_SetFloatValue(camera_handle_, "Gain", static_cast<float>(value));
          if (MV_OK != status) {
            result.successful = false;
            result.reason = "Failed to set gain, status = " + std::to_string(status);
            continue;
          }
        }
        gain_.store(value, std::memory_order_relaxed);
      } else if (param.get_name() == "timestamp_offset_ms") {
        const double value = param.as_double();
        if (!std::isfinite(value) || std::abs(value) > 500.0) {
          result.successful = false;
          result.reason = "timestamp_offset_ms must be finite and within [-500, 500]";
          continue;
        }
        timestamp_offset_ms_.store(value, std::memory_order_relaxed);
      } else {
        result.successful = false;
        result.reason = "Unknown parameter: " + param.get_name();
      }
    }
    return result;
  }

  rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr image_pub_;
  rclcpp::Publisher<sensor_msgs::msg::CameraInfo>::SharedPtr camera_info_pub_;
  bool timing_enabled_ = false;
  std::unique_ptr<fyt::performance::StageTimings> timings_;
  rclcpp::Publisher<rm_interfaces::msg::PipelineTiming>::SharedPtr timing_pub_;

  std::mutex handle_mutex_;
  void * camera_handle_ = nullptr;
  MV_IMAGE_BASIC_INFO img_info_{};
  unsigned int sensor_width_ = 0, sensor_height_ = 0, offset_x_ = 0, offset_y_ = 0;
  unsigned int bayer_cvt_quality_ = 1;
  double requested_frame_rate_ = 0.0;
  std::atomic<double> exposure_time_us_{5000.0};
  std::atomic<double> gain_{0.0};
  std::atomic<double> timestamp_offset_ms_{0.0};
  std::atomic<bool> running_{true};
  CameraTimestampTracker timestamp_tracker_;

  std::string camera_name_;
  std::unique_ptr<camera_info_manager::CameraInfoManager> camera_info_manager_;
  sensor_msgs::msg::CameraInfo camera_info_msg_;

  int fail_count_ = 0;
  std::thread capture_thread_;

  OnSetParametersCallbackHandle::SharedPtr params_callback_handle_;
};
}  // namespace hik_camera

#include "rclcpp_components/register_node_macro.hpp"

RCLCPP_COMPONENTS_REGISTER_NODE(hik_camera::HikCameraNode)
