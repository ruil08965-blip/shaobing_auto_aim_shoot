# 自瞄启动手册

本手册仅保留当前自瞄（虚拟云台 / 真实云台）一键启动、常用调参与编译命令。导航、底盘与行为树暂未定型，待完成后再补充。

> 以下所有命令在 **VS Code 终端**、仓库内任意目录或**系统默认新终端（`~` 目录）**均可直接复制一键执行（优先自动识别当前 Git 仓库，不在仓库内时自动回退到 `~/桌面/shaobing_auto_aim_shoot-zi_mizo`）。
>
> **按 `Ctrl+C` 后会自动执行完整清场**：先优雅停止相机/识别/解算/串口/预览窗口（确保海康相机释放 USB 3.0 句柄），超时 2 秒仍卡住的进程自动强杀，并清理残留的 FastDDS 共享内存（`/dev/shm/fastrtps_*`），避免二次启动卡顿或帧率下降。

---

<a id="terminal"></a>
<a id="auto-aim"></a>
## 1. 虚拟云台自瞄 + 识别框预览一键启动（不接下位机，仅接海康相机）

一条命令同时启动**相机 + 识别 + 解算 + 虚拟云台 + 识别框预览画面**（绿框 = 实际送 PnP 解算的四角）：

```bash
(cd "$(git rev-parse --show-toplevel 2>/dev/null || echo "$HOME/桌面/shaobing_auto_aim_shoot-zi_mizo")/shao-bing-zimiao" && source scripts/env_auto_aim.bash && { V=""; P='(^|/)lib/([^/]+/)?(component_container_mt|armor_solver_node|virtual_serial_node|roborts_base_node|robot_state_publisher|hik_camera_node)( |$)|^python3 scripts/view_image\.py'; cleanup(){ trap - EXIT INT TERM HUP; [ -n "$V" ] && kill -TERM "$V" 2>/dev/null; pkill -TERM -u "$USER" -f "$P" 2>/dev/null || true; for _ in 1 2 3 4 5 6 7 8 9 10; do pgrep -u "$USER" -f "$P" >/dev/null || break; sleep 0.2; done; pkill -KILL -u "$USER" -f "$P" 2>/dev/null || true; [ -n "$V" ] && wait "$V" 2>/dev/null; pgrep -u "$USER" -f '^(/opt/ros/[^/]+/lib/|/usr/bin/python3 /opt/ros/[^/]+/bin/ros2 |/.*/install/[^/]+/lib/)' >/dev/null || rm -f /dev/shm/fastrtps_* /dev/shm/sem.fastrtps_* 2>/dev/null || true; }; trap cleanup EXIT INT TERM HUP; python3 scripts/view_image.py /armor_detector/result_img --timeout 20 & V=$!; ros2 launch rm_bringup auto_aim.launch.py; })
```

> - 预览窗口按 `Q` / `Esc` 可单独关闭画面（自瞄继续运行）；终端按 **`Ctrl+C`** 一键全停并清场（零残留进程与占用）。
> - 如需**不开预览窗口**（无显示器纯跑自瞄）：
>   ```bash
>   (cd "$(git rev-parse --show-toplevel 2>/dev/null || echo "$HOME/桌面/shaobing_auto_aim_shoot-zi_mizo")/shao-bing-zimiao" && source scripts/env_auto_aim.bash && { P='(^|/)lib/([^/]+/)?(component_container_mt|armor_solver_node|virtual_serial_node|roborts_base_node|robot_state_publisher|hik_camera_node)( |$)'; cleanup(){ trap - EXIT INT TERM HUP; pkill -TERM -u "$USER" -f "$P" 2>/dev/null || true; for _ in 1 2 3 4 5 6 7 8 9 10; do pgrep -u "$USER" -f "$P" >/dev/null || break; sleep 0.2; done; pkill -KILL -u "$USER" -f "$P" 2>/dev/null || true; pgrep -u "$USER" -f '^(/opt/ros/[^/]+/lib/|/usr/bin/python3 /opt/ros/[^/]+/bin/ros2 |/.*/install/[^/]+/lib/)' >/dev/null || rm -f /dev/shm/fastrtps_* /dev/shm/sem.fastrtps_* 2>/dev/null || true; }; trap cleanup EXIT INT TERM HUP; ros2 launch rm_bringup auto_aim.launch.py; })
>   ```

---

<a id="serial"></a>
## 2. 真实云台自瞄 + 识别框预览一键启动（接海康相机 + STM32 下位机）

接好相机 USB 3.0 与下位机串口（默认 `/dev/ttyACM0`），一条命令同时启动**真实云台自瞄（已内置 `roborts_base`）+ 识别框预览画面**（**不要再单独启动 `roborts_base`**，也不要用旧的 `bringup.launch.py`）：

```bash
(cd "$(git rev-parse --show-toplevel 2>/dev/null || echo "$HOME/桌面/shaobing_auto_aim_shoot-zi_mizo")/shao-bing-zimiao" && source scripts/env_auto_aim.bash && { V=""; P='(^|/)lib/([^/]+/)?(component_container_mt|armor_solver_node|virtual_serial_node|roborts_base_node|robot_state_publisher|hik_camera_node)( |$)|^python3 scripts/view_image\.py'; cleanup(){ trap - EXIT INT TERM HUP; [ -n "$V" ] && kill -TERM "$V" 2>/dev/null; pkill -TERM -u "$USER" -f "$P" 2>/dev/null || true; for _ in 1 2 3 4 5 6 7 8 9 10; do pgrep -u "$USER" -f "$P" >/dev/null || break; sleep 0.2; done; pkill -KILL -u "$USER" -f "$P" 2>/dev/null || true; [ -n "$V" ] && wait "$V" 2>/dev/null; pgrep -u "$USER" -f '^(/opt/ros/[^/]+/lib/|/usr/bin/python3 /opt/ros/[^/]+/bin/ros2 |/.*/install/[^/]+/lib/)' >/dev/null || rm -f /dev/shm/fastrtps_* /dev/shm/sem.fastrtps_* 2>/dev/null || true; }; trap cleanup EXIT INT TERM HUP; python3 scripts/view_image.py /armor_detector/result_img --timeout 20 & V=$!; ros2 launch rm_bringup auto_aim.launch.py virtual_serial:=false; })
```

> - 上场实测或无显示器时，如需**不开预览窗口**纯跑真实自瞄：
>   ```bash
>   (cd "$(git rev-parse --show-toplevel 2>/dev/null || echo "$HOME/桌面/shaobing_auto_aim_shoot-zi_mizo")/shao-bing-zimiao" && source scripts/env_auto_aim.bash && { P='(^|/)lib/([^/]+/)?(component_container_mt|armor_solver_node|virtual_serial_node|roborts_base_node|robot_state_publisher|hik_camera_node)( |$)'; cleanup(){ trap - EXIT INT TERM HUP; pkill -TERM -u "$USER" -f "$P" 2>/dev/null || true; for _ in 1 2 3 4 5 6 7 8 9 10; do pgrep -u "$USER" -f "$P" >/dev/null || break; sleep 0.2; done; pkill -KILL -u "$USER" -f "$P" 2>/dev/null || true; pgrep -u "$USER" -f '^(/opt/ros/[^/]+/lib/|/usr/bin/python3 /opt/ros/[^/]+/bin/ros2 |/.*/install/[^/]+/lib/)' >/dev/null || rm -f /dev/shm/fastrtps_* /dev/shm/sem.fastrtps_* 2>/dev/null || true; }; trap cleanup EXIT INT TERM HUP; ros2 launch rm_bringup auto_aim.launch.py virtual_serial:=false; })
>   ```
> - **串口排查**：若提示无法打开 `/dev/ttyACM0`，先执行 `ls -l /dev/ttyACM*` 确认实际串口号（插拔多设备时可能变成 `/dev/ttyACM1`），再到 `RoboRTS-Base/roborts_base/config/base.yaml` 修改 `serial_port`（改 YAML 无需重新编译）。

<a id="orientation"></a>
> 预览画面上的 `LEFT / RIGHT / FRONT / UNKNOWN` 表示装甲板法线相对视线的偏角（不是目标在画面左/右）。验证抖动时请固定相机或云台。

---

<a id="camera"></a>
## 3. 只开海康相机 + 原图预览一键启动（调焦 / 测曝光用，不要与自瞄同时开）

```bash
(cd "$(git rev-parse --show-toplevel 2>/dev/null || echo "$HOME/桌面/shaobing_auto_aim_shoot-zi_mizo")/shao-bing-zimiao" && source scripts/env_auto_aim.bash && { V=""; P='(^|/)lib/([^/]+/)?hik_camera_node( |$)|^python3 scripts/view_image\.py'; cleanup(){ trap - EXIT INT TERM HUP; [ -n "$V" ] && kill -TERM "$V" 2>/dev/null; pkill -TERM -u "$USER" -f "$P" 2>/dev/null || true; for _ in 1 2 3 4 5 6 7 8 9 10; do pgrep -u "$USER" -f "$P" >/dev/null || break; sleep 0.2; done; pkill -KILL -u "$USER" -f "$P" 2>/dev/null || true; [ -n "$V" ] && wait "$V" 2>/dev/null; pgrep -u "$USER" -f '^(/opt/ros/[^/]+/lib/|/usr/bin/python3 /opt/ros/[^/]+/bin/ros2 |/.*/install/[^/]+/lib/)' >/dev/null || rm -f /dev/shm/fastrtps_* /dev/shm/sem.fastrtps_* 2>/dev/null || true; }; trap cleanup EXIT INT TERM HUP; python3 scripts/view_image.py /image_raw --timeout 20 & V=$!; ros2 run hik_camera hik_camera_node --ros-args -r __node:=camera_driver --params-file JF_vision/rm_bringup/config/node_params/camera_driver_params.yaml -p use_sensor_data_qos:=true; })
```

---

<a id="color"></a>
## 4. 常用运行中命令（另开终端，先加载环境）

先执行一次环境加载：

```bash
cd "$(git rev-parse --show-toplevel 2>/dev/null || echo "$HOME/桌面/shaobing_auto_aim_shoot-zi_mizo")/shao-bing-zimiao" && source scripts/env_auto_aim.bash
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

- **在线热调相机曝光与增益**（当前配置文件锁定 `exposure_time: 4000.0`、`gain: 2.0`，数值需带小数点；**不要调低曝光**，否则 LED 靶板刷新率会产生黑纹导致无法识别）：
  ```bash
  ros2 param set /camera_driver exposure_time 4000.0
  ros2 param set /camera_driver gain 2.0
  ```

- **查看真实云台回传与自瞄下发角度**（排查下垂/零点用）：
  ```bash
  ros2 topic echo /recive_angle_ --once
  ros2 topic echo --qos-profile sensor_data /armor_solver/cmd_gimbal --once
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
cd "$(git rev-parse --show-toplevel 2>/dev/null || echo "$HOME/桌面/shaobing_auto_aim_shoot-zi_mizo")/shao-bing-zimiao" && bash scripts/build_auto_aim.bash
```

---

## 6. 关闭、切换与强制清场

- **正常关闭**：在启动终端按 **`Ctrl+C`** 即可一次性优雅关闭自瞄节点与预览窗口、释放相机与串口占用，并自动清理 FastDDS 共享内存；
- **切换虚拟/真实云台**：先在原终端按 `Ctrl+C` 等提示符返回后再启动新模式；
- **紧急兜底强清**（如果曾直接点右上角 `×` 关掉终端导致帧率异常或提示实例已运行，任意终端粘贴执行即可彻底清场）：

```bash
P='(^|/)lib/([^/]+/)?(component_container_mt|armor_solver_node|virtual_serial_node|roborts_base_node|robot_state_publisher|hik_camera_node)( |$)|^python3 scripts/view_image\.py|/bin/ros2 launch rm_bringup auto_aim\.launch\.py'; pkill -TERM -u "$USER" -f "$P" 2>/dev/null || true; sleep 1; pkill -KILL -u "$USER" -f "$P" 2>/dev/null || true; pgrep -u "$USER" -f '^(/opt/ros/[^/]+/lib/|/usr/bin/python3 /opt/ros/[^/]+/bin/ros2 |/.*/install/[^/]+/lib/)' >/dev/null || rm -f /dev/shm/fastrtps_* /dev/shm/sem.fastrtps_* 2>/dev/null || true; echo "已清场完毕"
```
