# 自瞄启动手册

本手册仅保留当前自瞄（虚拟云台 / 真实云台）一键启动、常用调参与编译命令。导航、底盘与行为树暂未定型，待完成后再补充。

> 在 **VS Code 终端**或仓库内任意目录可直接复制下面命令一键执行；如果是在系统默认新终端（`~` 目录），先 `cd` 进仓库根目录后再执行。

---

<a id="terminal"></a>
<a id="auto-aim"></a>
## 1. 虚拟云台自瞄 + 识别框预览一键启动（不接下位机，仅接海康相机）

一条命令同时启动**相机 + 识别 + 解算 + 虚拟云台 + 识别框预览画面**（绿框 = 实际送 PnP 解算的四角）：

```bash
(cd "$(git rev-parse --show-toplevel)/shao-bing-zimiao" && source scripts/env_auto_aim.bash && { python3 scripts/view_image.py /armor_detector/result_img --timeout 20 & V=$!; trap 'kill -TERM "$V" 2>/dev/null; wait "$V" 2>/dev/null' EXIT INT TERM; ros2 launch rm_bringup auto_aim.launch.py; })
```

> - 预览窗口按 `Q` / `Esc` 可单独关闭画面（自瞄继续运行）；终端按 `Ctrl+C` 一键全停（无残留进程）。
> - 如需**不开预览窗口**（无显示器纯跑自瞄）：
>   ```bash
>   cd "$(git rev-parse --show-toplevel)/shao-bing-zimiao" && source scripts/env_auto_aim.bash && ros2 launch rm_bringup auto_aim.launch.py
>   ```

---

<a id="serial"></a>
## 2. 真实云台自瞄 + 识别框预览一键启动（接海康相机 + STM32 下位机）

接好相机 USB 3.0 与下位机串口（`/dev/ttyACM0`），一条命令同时启动**真实云台自瞄（已内置 `roborts_base`）+ 识别框预览画面**（**不要再单独启动 `roborts_base`**）：

```bash
(cd "$(git rev-parse --show-toplevel)/shao-bing-zimiao" && source scripts/env_auto_aim.bash && { python3 scripts/view_image.py /armor_detector/result_img --timeout 20 & V=$!; trap 'kill -TERM "$V" 2>/dev/null; wait "$V" 2>/dev/null' EXIT INT TERM; ros2 launch rm_bringup auto_aim.launch.py virtual_serial:=false; })
```

> - 上场实测或无显示器时，如需**不开预览窗口**纯跑真实自瞄：
>   ```bash
>   cd "$(git rev-parse --show-toplevel)/shao-bing-zimiao" && source scripts/env_auto_aim.bash && ros2 launch rm_bringup auto_aim.launch.py virtual_serial:=false
>   ```

<a id="orientation"></a>
> 预览画面上的 `LEFT / RIGHT / FRONT / UNKNOWN` 表示装甲板法线相对视线的偏角（不是目标在画面左/右）。验证抖动时请固定相机或云台。

---

<a id="camera"></a>
## 3. 只开海康相机 + 原图预览一键启动（调焦 / 测曝光用，不要与自瞄同时开）

```bash
(cd "$(git rev-parse --show-toplevel)/shao-bing-zimiao" && source scripts/env_auto_aim.bash && { python3 scripts/view_image.py /image_raw --timeout 20 & V=$!; trap 'kill -TERM "$V" 2>/dev/null; wait "$V" 2>/dev/null' EXIT INT TERM; ros2 run hik_camera hik_camera_node --ros-args -r __node:=camera_driver --params-file JF_vision/rm_bringup/config/node_params/camera_driver_params.yaml -p use_sensor_data_qos:=true; })
```

---

<a id="color"></a>
## 4. 常用运行中命令（另开终端，先加载环境）

先执行一次环境加载：

```bash
cd "$(git rev-parse --show-toplevel)/shao-bing-zimiao" && source scripts/env_auto_aim.bash
```

- **切换识别颜色（`0=红`，`1=蓝`）**：
  - 虚拟云台模式：
    ```bash
    ros2 param set /serial_driver vision_mode 0   # 红
    ros2 param set /serial_driver vision_mode 1   # 蓝（默认）
    ```
  - 真实云台模式（两条一起执行，保持一致）：
    ```bash
    ros2 service call /armor_detector/set_mode rm_interfaces/srv/SetMode "{mode: 0}"
    ros2 service call /armor_solver/set_mode rm_interfaces/srv/SetMode "{mode: 0}"
    ```

- **在线热调相机曝光与增益**（当前配置文件默认 `exposure_time: 4000.0`、`gain: 2.0`，数值需带小数点）：
  ```bash
  ros2 param set /camera_driver exposure_time 4000.0
  ros2 param set /camera_driver gain 2.0
  ```

- **查看真实云台回传与自瞄下发角度**（排查下垂/零点用）：
  ```bash
  ros2 topic echo /recive_angle_ --once
  ros2 topic echo /armor_solver/cmd_gimbal --once
  ```

- **无硬件自检**（改完参数/外参后快速验证节点与 TF 正常）：
  ```bash
  python3 scripts/check_virtual_launch.py
  ```

---

<a id="build"></a>
## 5. 什么时候需要编译

- **改了 YAML 参数**（曝光、弹速、`angle_offset`、外参 `launch_params.yaml`、`base.yaml`）：**不用编译**，直接 `Ctrl+C` 重启自瞄即可生效。
- **改了 C++ / `.msg` / `CMakeLists.txt`，或刚从 GitHub 克隆到新电脑**：编译自瞄相关 12 个包：

```bash
cd "$(git rev-parse --show-toplevel)/shao-bing-zimiao" && bash scripts/build_auto_aim.bash
```

---

## 6. 关闭与切换顺序

- 在启动终端直接按 **`Ctrl+C`** 即可一次性干净关闭自瞄与预览窗口；
- 切换虚拟/真实云台前必须先停掉旧实例，避免串口或相机被重复占用。
