# shaobing：代码总体脉络

这是 RoboMaster 哨兵机器人的 ROS 2 工作区，位于仓库的 `shao-bing-zimiao/` 子目录，包含视觉自瞄、下位机通信、雷达定位、导航、行为树决策和 Gazebo 仿真。使用 Ubuntu 22.04 / ROS 2 Humble。

根目录的三份文档各自负责一件事：

| 文档 | 阅读目的 |
| --- | --- |
| [README.md](README.md) | 理解目录、模块职责、数据流、关键代码与接口 |
| [read.md](read.md) | 最小运行手册：编译、开相机、开自瞄、开启全部功能（导航/底盘/行为树）、常用检查命令 |
| [CHANGELOG.md](CHANGELOG.md) | 查阅本地修改、历史验证、文档合并去向及尚未验证的事项 |

需要直接运行时，从 [read.md 的终端准备](read.md#terminal) 开始；自瞄步骤见 [自瞄运行](read.md#auto-aim)，相机单独开启见 [相机取流](read.md#camera)。

## 1. 目录与职责

```text
shao-bing-zimiao/
├── README.md                         # 本文：代码总体脉络                                          
├── read.md                           # 功能与详细运行手册
├── CHANGELOG.md                      # 本地修改和验证记录
├── JF_vision/
│   ├── rm_auto_aim/
│   │   ├── armor_detector/           # 默认数字轮廓四点/PnP；保留可选模板与二维关联
│   │   ├── armor_solver/             # EKF 跟踪、目标预测与云台解算
│   │   └── rm_auto_aim/              # 自瞄元包，汇总依赖
│   ├── rm_bringup/                   # 自瞄 launch、标定、各节点 YAML
│   ├── rm_hardware_driver/
│   │   └── rm_serial_driver/         # 虚拟姿态与模式反馈
│   ├── ros2_hik_camera/              # 海康 USB 工业相机；包名 hik_camera
│   ├── rm_interfaces/               # 视觉消息与 SetMode 服务
│   ├── rm_robot_description/        # 视觉模型和相机静态坐标链
│   ├── rm_utils/                    # EKF、PnP、补偿、日志、心跳、资源路径
│   └── rm_upstart/                  # 看门狗与 systemd 注册脚本
├── RoboRTS-Base/
│   ├── roborts_base/                # 真实串口：云台、底盘、裁判系统、SDK
│   └── roborts_msgs/                # 驱动消息和服务
├── behavior_tree/
│   ├── rm_behavior_tree/            # 比赛策略、行为树插件和执行程序
│   ├── rm_decision_interfaces/      # 决策/底盘控制消息
│   └── BehaviorTree.ROS2/           # ROS 话题、服务、Action 的行为树封装
├── pb_sentry/
│   ├── rm_driver/                   # Livox 雷达
│   ├── rm_localization/             # FAST-LIO、Point-LIO、ICP
│   ├── rm_perception/               # IMU 互补滤波、地面分割、点云/扫描转换
│   ├── rm_navigation/               # Nav2 封装、TEB、代价地图转换、速度变换
│   ├── rm_nav_bringup/              # 实车/仿真导航入口、地图、PCD、参数
│   └── rm_simulation/               # Gazebo 场地、机器人、障碍物与雷达插件
├── pb_omni_pid_pursuit_controller/  # 全向底盘 Nav2 路径跟随插件
├── pb2025_robot_description/       # xmacro → SDF → URDF 的另一套整车模型
├── scripts/                       # 本机依赖、环境、构建、诊断和验收工具
├── .local-deps/                    # 固定源码依赖、安装前缀和迁移/文档备份
├── build/                         # 指向英文缓存的构建目录
├── install/                       # 指向英文缓存的安装目录
└── log/                           # 构建、ROS、FYT 与验证输出
```

各包的 `src/` 是实现，`include/` 是头文件，`launch/` 组织节点，`config/` 保存参数，`msg/srv/action` 定义接口。模型、地图和数字分类网络属于运行资源。`build/install/log` 是生成目录；阅读代码以源码目录为准。

## 2. 系统数据流

### 2.1 视觉自瞄

```mermaid
flowchart LR
    Camera[海康相机] -->|image_raw / camera_info| Detector[armor_detector]
    Detector -->|armor_detector/armors| Solver[armor_solver]
    Solver -->|armor_solver/cmd_gimbal| Driver[RoboRTS 云台模块]
    Driver --> MCU[下位机]
    MCU -->|姿态反馈| Driver
    Driver -.->|odom → aim_link| Solver
    Driver -.->|动态 TF| Detector
    Model[robot_state_publisher] -.->|相机静态 TF| Detector
    Solver -->|armor_solver/target| Decision[行为树与调试]
```

虚拟模式将真实驱动替换为 `virtual_serial_node`，提供姿态和模式；它不会生成相机图像。独立自瞄入口为 [auto_aim.launch.py](JF_vision/rm_bringup/launch/auto_aim.launch.py)，默认开启相机、使用虚拟串口，不加载导航或比赛行为树。

```text
odom
└── aim_link                       # 虚拟节点或真实驱动提供动态姿态
    └── camera_link                # 相机安装外参
        └── camera_optical_frame   # 图像与 PnP 使用的光学坐标系
```

检测器按图像时间查询相机 TF，输出的装甲板位姿仍在图像光学坐标系；解算器将其变换到 `odom` 后跟踪。因此图像、有效标定、时间戳和 TF 必须同时可用。

### 2.2 定位、导航与决策

```mermaid
flowchart LR
    Lidar[Livox 点云与 IMU] --> LIO[FAST-LIO / Point-LIO]
    Lidar --> Ground[地面分割与扫描转换]
    LIO --> Localization[AMCL / slam_toolbox / ICP 分支]
    Ground --> Localization
    Ground --> Costmap[Nav2 代价地图]
    State[比赛 / 血量 / 热量 / 目标状态] --> Tree[比赛行为树]
    Tree -->|导航目标| Nav[Nav2 规划与控制]
    Localization --> Nav
    Costmap --> Nav
    Nav -->|cmd_vel| Transform[fake_vel_transform]
    Transform -->|cmd_vel_chassis| Chassis[RoboRTS 底盘模块]
    Tree -->|robot_control| Chassis
```

这是模块连接关系。当前 `base.yaml` 只加载云台；整车还需要底盘、裁判状态来源和匹配的话题/TF。默认实车 Nav2 参数选择全向 PID 控制器，TEB 是可选实现，存在源码不等于已被当前配置启用。

## 3. 自瞄代码阅读顺序

| 环节 | 核心文件 | 主要工作 |
| --- | --- | --- |
| 启动 | [auto_aim.launch.py](JF_vision/rm_bringup/launch/auto_aim.launch.py) | 组织模型、检测器、解算器、相机以及虚拟/真实串口 |
| 相机 | [hik_camera_node.cpp](JF_vision/ros2_hik_camera/src/hik_camera_node.cpp) | 枚举 USB 设备、取流、RGB 转换、同步发布图像与 CameraInfo |
| 检测节点 | [armor_detector_node.cpp](JF_vision/rm_auto_aim/armor_detector/src/armor_detector_node.cpp) | 参数、TF、相机内参、图像回调、模式服务和调试输出 |
| 几何检测 | [armor_detector.cpp](JF_vision/rm_auto_aim/armor_detector/src/armor_detector.cpp) | 白色/彩色数字分割、连通域裁切、默认轮廓四点/可选配准 |
| 数字分类 | [number_classifier.cpp](JF_vision/rm_auto_aim/armor_detector/src/number_classifier.cpp) | 小图旋正采样、同帧最多3个候选各四方向的批量 LeNet 推理、置信度和类别过滤 |
| 可选字形配准 | [digit_template_matcher.cpp](JF_vision/rm_auto_aim/armor_detector/src/digit_template_matcher.cpp) | 默认关闭；在去畸变坐标中拟合字形并映射固定参考四角 |
| 可选二维关联 | [digit_tracker.cpp](JF_vision/rm_auto_aim/armor_detector/src/digit_tracker.cpp) | 默认关闭；每目标独立ID、连续确认、歧义拒绝与搜索预测 |
| 三目标容器 | [multi_target_selector.cpp](JF_vision/rm_auto_aim/armor_detector/src/multi_target_selector.cpp) | 默认最多3条独立轨迹；候选一对一分配、歧义拒绝，输出0～3个当前测量 |
| 每轨选择器 | [single_target_selector.cpp](JF_vision/rm_auto_aim/armor_detector/src/single_target_selector.cpp) | 首帧有效测量直接输出，保留图像位置/速度卡尔曼预测及受限恢复 |
| 大角度补救 | [angle_rescue.cpp](JF_vision/rm_auto_aim/armor_detector/src/angle_rescue.cpp) | 原流程整帧零有效候选时，受限合并邻近断笔并运行小图去剪切，最多两个补救候选 |
| 手测物理模型 | [target_geometry.hpp](JF_vision/rm_auto_aim/armor_detector/include/armor_detector/target_geometry.hpp) | 米制尺寸、左上留白定位、板中心原点、四物点 |
| 位姿估计 | [armor_pose_estimator.cpp](JF_vision/rm_auto_aim/armor_detector/src/armor_pose_estimator.cpp) | IPPE 候选、统一误差比较、方向质量与弱历史辅助 |
| 约束细化 | [ba_solver.cpp](JF_vision/rm_auto_aim/armor_detector/src/ba_solver.cpp)、[graph_optimizer.cpp](JF_vision/rm_auto_aim/armor_detector/src/graph_optimizer.cpp) | 用 g2o 优化 yaw 和平移，重投影包含畸变 |
| 跟踪节点 | [armor_solver_node.cpp](JF_vision/rm_auto_aim/armor_solver/src/armor_solver_node.cpp) | 变换检测结果、更新跟踪器，以 4 ms 定时器生成控制输出 |
| 跟踪器 | [armor_tracker.cpp](JF_vision/rm_auto_aim/armor_solver/src/armor_tracker.cpp) | 单目标关联、EKF、换板、短时丢失和重捕获 |
| 运动模型 | [motion_model.hpp](JF_vision/rm_auto_aim/armor_solver/include/armor_solver/motion_model.hpp) | 10 维状态、4 维测量和预测/观测模型 |
| 解算 | [armor_solver.cpp](JF_vision/rm_auto_aim/armor_solver/src/armor_solver.cpp) | 目标外推、选板、角度与轨迹补偿、输出滤波 |
| 公共数学 | [rm_utils/math](JF_vision/rm_utils/include/rm_utils/math) | 自动微分 EKF、PnP、轨迹与手动补偿；粒子滤波为备用工具 |

稳定化改造（阶段0起）的识别链路事实、流程图节点映射与改造边界见 [docs/aim_chain_audit.md](docs/aim_chain_audit.md)；L0 基线采集方法与验收口径见 [docs/aim_latency_baseline.md](docs/aim_latency_baseline.md)。识别链保护文件清单由 `scripts/protected_hashes.py` 生成并逐阶段校验；离线帧回放基线为 `armor_detector/test/test_offline_frames.cpp`（设置 `AIM_REPLAY_DIR` 时手动运行，常规 CTest 自动跳过）。阶段1 已新增角点质量门与 PnP 位姿连续性（识别链外，`stabilization.*` 开关）。

检测默认调用链为 `imageCallback → 红蓝LED颜色/亮点分割 → 多候选裁切 → 小图旋正/同帧候选批量LeNet/0.75阈值 → 类别白名单及轮廓过滤 → 零输出时同帧受限角度补救 → 最多三轨独立关联/首帧准入 → 轮廓四点PnP → 立即发布Armors/诊断 → 提交最新预览快照`。保留数字轮廓路线，`registration.enabled=false`、`tracking.enabled=false`；`selection.enabled=true`、`selection.motion_enabled=true`、`selection.max_targets=3`。三目标容器为每条轨迹保留独立的身份和二维运动状态，候选一对一分配，同一个候选不会重复占用多个框；最终画/发布0～3个本帧有效目标。下游 `armor_solver` 仍选择一个目标跟踪与瞄准，同时显示三个框不等于同时控制三个目标。

当前默认目标是红/蓝LED数字1、3、7，`digit.foreground_mode=color`；红蓝模式由虚拟串口的`vision_mode`或真实下位机控制，两种颜色共用字形分类器。分割比较目标通道与另外两通道，去掉绿色/黄色干扰；亮度下限160，颜色峰值比例0.98的亮点只扩张两像素支持区，经3×3中值和7×7闭运算连接点阵，抑制泛光。它只操作当前帧，不加入时域平滑或确认等待；颜色分支直接用RGB通道计算，省去旧HSV转换。全帧相对峰值在同色明暗目标同时出现时可能偏向亮目标，仍需现场曝光及背景验证。

默认模型为`model/lenet_led.onnx`，配套标签`model/label_led.txt`，联合识别1、3、7。保持6/16通道卷积、120/84隐藏层及28×28输入，输出从9类扩为10类，7追加在索引9，旧九类索引不变。原`lenet.onnx`仍配原`label.txt`，两套标签不能混用。红蓝共用灰度字形分类器和物理尺寸，生产前景仍按所选颜色筛选，白色不作为当前目标。

1为5训练/3验证字形，3为7训练/5验证字形，7新增5训练/3验证字形；背景78块训练，另外17个验证背景裁剪来自同一张照片。共12600个增强输入，1200步。7的04/05因极端俯仰和泛光提取变形不训练，06/07/08低曝光组仅作完整字形验证，原图保留。11/11验证字形通过，17个背景裁剪未误接收为1/3/7；这些数字不代表独立比赛准确率。7整图6/10正确，3张低曝光图仍漏检、05仍误作1；旧1的严重泛光补充10可能误作7。蓝7已通过合成RGB检测和虚拟ROS检查，本轮没有实拍蓝7样本。详见[本轮记录](log/verification/led-digits-1-3-7-20261124/REPORT.md)。训练结果、来源和逐掩膜标签分别见`model/led_training_report.json`、`model/led_training/sources.json`、`model/led_training/labels.json`。PyTorch/ONNX仅用于隔离训练环境，ROS继续使用OpenCV DNN；关闭旧实例后按原命令重启加载。

仅重训时使用隔离环境（日常启动自瞄不需要安装PyTorch）：

```bash
cd "$(git rev-parse --show-toplevel)/shao-bing-zimiao"
# 使用工作区内独立的训练环境；不要 source 它到ROS终端。
.venv-led-training/bin/python scripts/test_train_led_lenet.py
.venv-led-training/bin/python scripts/train_led_lenet.py \
  --output JF_vision/rm_auto_aim/armor_detector/model/lenet_led_candidate.onnx \
  --report JF_vision/rm_auto_aim/armor_detector/model/led_training_candidate_report.json
```

首次使用时在工作区根目录创建环境并安装依赖：

```bash
python3 -m venv --system-site-packages .venv-led-training
.venv-led-training/bin/pip install onnx==1.17.0 "numpy<2"
.venv-led-training/bin/pip install torch==2.5.1 --extra-index-url https://download.pytorch.org/whl/cpu
```

OpenCV复用本机绑定。训练输出为单独的`lenet_led.onnx`，原模型不会被训练脚本覆盖；更换样本后重新训练，再重启检测器加载。

四点由当前数字前景轮廓的 `minAreaRect` 生成，再按数字自身方向固定为 **P0左下、P1左上、P2右上、P3右下**。默认 `classifier_deskew=true`，将矩形四个朝向直接仿射采样为20×28数字小图，再左右各补4像素，每个候选保留四方向分类；不旋转整帧或大ROI，不增加角度搜索。获胜朝向对应的原图四点仅循环移位，不再按屏幕位置重新排序。该框仍表示数字包围区域，未实现真实端点细化；旋正处理平面内歪斜，不等于透视角点校正。

`angle_rescue.enabled=true` 在原流程整帧零有效检测、分类器可用且模板路线关闭时触发同帧补救。补救最多筛选64个已有连通域、检查8个锚点，在最长512像素的局部窗口合并最多4个相距2～8像素的近邻片段；联合掩膜只包含当前原始前景像素，合并后仍检查面积、短边、轴向比例及原有语义几何门限。随后从合并候选和原失败候选中选择最多2个，四方向原小图及有可靠矩支持的去剪切小图共享一次LeNet推理，最多16张28×28输入。0.75分类门限和数字白名单继续用于最终准入。普通检测已有结果时直接采用原输出；所有候选都需要补救时，本版最多补救2个，后端选择容器总上限仍为3。

去剪切只改变分类小图，输出四角来自实际原图前景的旋转外接矩形，并按数字语义循环编号。速度估计继续使用真实观测；空帧清理当帧结果，补救不等待后续帧。已有有效候选的混合场景沿用主流程输出。该补救处理有限剪切与近邻断笔；一般梯形透视、严重失焦和不可见笔画仍可能漏检，真实距离/姿态精度需独立验证。当前使用LED照片微调的LeNet；一般强透视和不可见笔画仍未解决。补救开关在启动时读取，修改后重启检测器。

独立自瞄入口在创建节点前限制同一用户、同一`ROS_DOMAIN_ID`只能运行一套，避免重复组件争用和多个预览发布端交错。互斥不参与每帧处理；停止旧启动终端后按原命令重启，不同ROS域可并行测试。它解决重复运行问题，不能消除轮廓测量本身的几何抖动。

分类器通过 `classifyBatch(armors, origins)` 对当前图像的候选小图分组推理，保留候选与原图起点、朝向、置信度及语义四点的对应关系。`NumberClassifier` 构造函数新增可选的第5个参数 `size_t candidate_batch_size`，默认3；节点启动只读参数 `classifier_batch_size: 3` 允许1～3。每组包含1～3个候选、每个候选4个朝向，最多12张小图；本帧不足一组的余项立即执行，完成后在同帧内继续类别/置信度/轮廓过滤，不缓存或等待后续相机帧。它减少 `setInput/forward` 调用开销，保留历史关联，未加入时域平滑或预测绿框保持；轮廓四点、0.75分类门限、64个粗筛候选上限、最多3轨与PnP保持原逻辑。批量推理本身不能消除几何抖动，也不保证端到端零延迟。设为1可对比原逐候选推理，修改YAML后需重启检测节点，启动命令保持原样。

相机恢复原生1440×1080全幅取流，`/image_raw`、`CameraInfo`、检测和PnP使用原始尺寸与坐标；`/armor_detector/result_img` 仅供显示，固定输出1280×720，预览上限75FPS（`preview.max_fps=75.0`），检测结果先发布且不受预览限速。PnP完成后先发布Armors，再把原图与同帧测量快照交给独立预览线程；图像与位姿header的时间戳及`frame_id`必须一致，否则仅跳过该预览任务。绘框、二值图/数字拼图、缩放和图像发布中的压缩编码在预览线程执行；最多保留1个正在处理的任务和1个可替换的待处理任务，新帧覆盖尚未处理的旧帧，不积压显示队列。工作线程仅使用该帧快照，不读取正在更新的检测器或位姿估计器；关闭debug或卸载节点时先停止并等待线程，再销毁发布者。

预览先将1440×1080背景等比缩为960×720，放入1280×720画布、左右各留160像素黑边，再按像素中心映射浮点四角，以`shift=8`定点坐标和`LINE_AA`绘制框线、角点及中心；点号、数字/方向标签和相机中心也映射到预览坐标。`preview_image.hpp`负责背景与坐标变换，`preview_overlay.hpp`负责叠加，`latest_frame_worker.hpp`负责最新帧任务和可选限速。此改动减少绘制取整造成的跳动和迟到帧覆盖，不改变识别/分类、原始四角测量、二维卡尔曼关联、PnP或后端EKF，也不增加时域平滑或旧框保持；测量本身的几何噪声仍会显示，不能保证端到端零延迟。

`scripts/view_image.py`仍优先订阅对应`/compressed`端点、只解码最新一帧，无压缩发布者时回退原图。查看器在解码前按整数ROS纳秒戳丢弃同一源时钟阶段内的迟到/重复正戳，零戳按到达顺序显示且不影响重置计时；传输切换、发布者非空集合不相交、回跳至少1秒或旧戳到达时已连续1秒未接受正戳会重建阶段，因此阶段边界的旧包与时钟重置仍可能混淆。右上角实时显示最近1秒的新画面FPS，数字每0.25秒刷新；GUI重复刷新不计帧，断流后显示0。全幅1440×1080标定保留在camera_info.yaml，设备偏移为 `(0,0)`，发布原始K/P/D；不再使用中心720p裁切的主点偏移，预览缩放不影响PnP输入。相机 `frame_rate=0` 不施加采集限速，检测也不施加人为限速；预览 `max_fps=75.0` 仅限制调试图像输出。相机、识别及跟踪参数保持本轮修改前的设置，启动与预览命令不变；实际检测帧率由取流和计算速度决定，预览在性能允许时接近75FPS。

分段计时通过`/camera_driver/timing`、`/armor_detector/timing`及`/armor_detector/preview_timing`约每2秒汇总一次，包含样本数、均值、P95、最大值和预览累计替换帧数。相机记录SDK取帧调用等待、像素转换和发布调用；检测端记录TF、检测分类/关联、PnP、Armors发布及结果帧龄；预览记录排队、绘制缩放、图像发布及预览帧龄。均值/最大值覆盖该窗口，P95使用最近最多256个样本。SDK等待包含等待下一帧，图像header当前在像素转换后赋值，结果帧龄不包含取流等待、转换和曝光；图像发布计时包含调用中的编码与传输开销，不含查看器解码和GUI。这些指标用于定位瓶颈，不能当作曝光到屏幕的端到端延迟。检测器与相机均提供启动时读取的`timing.enabled=true`、`timing.interval=2.0`秒参数；关闭计时或修改间隔后需重启对应节点。默认运行时，相机、检测端各输出一条低频汇总日志，打开预览后另有预览汇总。图中的`Result age`在Armors发布后采样，覆盖图像header之后的排队、TF、检测、PnP和结果发布，不包括SDK取帧、像素转换、曝光或查看器显示。

背景过滤默认放行 `digit.allowed_numbers: ["1", "3", "7"]`，分类阈值为0.75；检查前景面积占旋转包围框的比例0.15～0.90，数字3转正后的宽高比0.20～1.88；较窄的1使用独立下限`digit.min_number_1_aspect_ratio=0.145`和相同上限1.88，7使用独立上限`digit.max_number_7_aspect_ratio=2.40`，1、3原上限保持1.88；它不是实机可视角度保证，也不能修复梯形形变、分割断笔或分类失败。候选仍保留最多64个供筛选。每条轨迹首次通过现有单帧筛选后立即输出（`selection.min_observations=1`、`selection.confirm_time=0.0`），取消二次观测和40ms确认等待；速度仍需两次真实观测初始化，已有连续观测后维护图像中心横纵位置和速度，用相机时间戳预测下一帧的匹配位置，结合有上限的不确定性扩门，保留数字、尺度、语义角点及歧义检查。预测匹配优先，原位置门限作为急停/反向的保守兜底。外推最多0.10秒，预测偏移最多为上次框对角线的2倍；已锁定且确有漏帧时，距上次实测0.10～0.20秒内可在受限区域接受唯一有效候选，直接续接身份。此时匹配中心固定在最多0.10秒的预测位置，不再向远处外推；数字、尺度、语义角点检查继续生效。漏检不刷新最后观测时间，0.25秒未接回后清空旧身份，下一次有效候选当帧重新建立轨迹。`selection.max_targets` 允许1～3，设为1可对比原来的单框限制；当前类别白名单为数字1、3、7。全图检测仍每帧执行一次，分类推理调用按同帧候选分组减少；最多3个测量的PnP仍有相应计算开销，实际端到端延迟需结合各段计时比较。预测只参与现有候选关联，输出四点始终来自当前帧；缺失或歧义时不画旧框或预测框，不向PnP补造位姿。实际快速运动续接、背景抑制和远处召回仍需现场比较。

`DebugArmors` 包含原图时间戳、粗筛/分类/轮廓/二维选择/PnP计数，选择状态可区分输出、无候选、无效候选、关联拒绝、歧义和上下文异常；CONFIRMING仅在显式恢复多帧/时长确认参数时出现。三轨诊断沿用现有消息：任一轨有输出时整体状态为SELECTED；预测参与、身份保留和成功续接布尔值表示是否有任一轨满足，age表示保留轨迹中的最大观测龄；有效候选数仍按本帧候选统计，不按轨迹重复计数。`selection_association_rejections`统计轨迹与候选的拒绝配对数，同一候选可能被多条轨迹拒绝，不能解释为丢失帧数。`/armor_solver/debug_tracking` 则报告三维输入过滤、位置/角度关联拒绝、测量匹配、纯预测、续接及时间异常。`scripts/diagnose_detection.py --counters-only` 只收集轻量计数，按原图时间戳有界配对前后端，区分“已有二维但无PnP”和“PnP已有位姿但三维未接受”；不订阅图像或TF，不逐帧打印。没有调试订阅者时节点不发布对应诊断消息；主题没有数据会明确提示，不能算作全部通过。

后端EKF按有效图像时间间隔推进，并累计连续漏测期间的不确定性；重新捕获时同时重置状态和初始协方差，Q中z/yaw系数按各自配置构造。丢失按距最后成功测量的实际时间判断，短时丢失状态 `TEMP_LOST` 匹配到有效观测后直接恢复 `TRACKING`；重复、倒序或长停顿输入分别拒绝或重置，避免沿用过期速度。原有车体匀速/自旋模型保留，急加速和图像模糊的实机效果仍需比较。

诊断命令加 `--failure-samples 8` 可保存有界数量的失败阶段原图，与同时间戳、同光学frame的DebugArmors配对，避免只保留到容易识别的首帧/亮帧。先观察有效数字，再保留1秒内位置/面积接近它的失败候选；每阶段最多2张，排除无前景和正常输出帧。仅显式采样时启用，不改变正常检测路径。候选失败不等于真实目标失败，配对图片仍需人工判断。

模板配准和旧多目标二维关联的源码、配置与回归保留，默认不执行：关闭配准后不加载照片模板、不运行ECC；关闭旧二维关联后不使用其预测搜索ROI或预测框。当前首帧准入与二维卡尔曼预测关联由三目标容器中的独立每轨选择器负责，不受旧 `tracking.enabled=false` 限制；其 `selection.motion_enabled=false` 可用于恢复原位置关联作对比，修改后重启。后续启用对应开关时才走这些研究分支。固定四角编号不等于模板配准，轮廓路线也保持同一组P0～P3约定。

各数字的红蓝板均为160×160 mm。3保留左右留白38/50 mm、上下各8 mm，字形72×144 mm，中心偏左6 mm；1的左右留白37.9/70 mm、上下各8 mm，字形52.1×144 mm，中心偏左16.05 mm。配置`geometry.number_ids: ["1", "3", "7"]`；`geometry`公共字段描述3，`geometry.digit_1`单独描述1；`geometry.digit_7`描述7，左右留白30/38 mm、上下各8 mm，字形92×144 mm，中心偏左4 mm。按分类编号选择物理模型，PnP、重投影、正深度检查、不确定度及可选BA共用该编号对应的尺寸。三者发布原点都在板主体中心，不再额外叠加字形偏移。相机K/D与TF保持原值，修改几何后重启检测器。解算器命中区域仍为0.160×0.160 m。

轮廓外接矩形不能完整表达斜视时的透视形变，恢复这条路线不代表实物测距准确或距离漏检已修复。PnP保留3px重投影门限，新目标安装俯仰未测量，默认仍为 `use_ba: false`。软件检查范围和各轮历史结果见CHANGELOG，实机识别和稳定性由用户验证。

解算器继续接收 `type="small"`，含义是当前目标类别，尺寸由上述模型决定。普通目标的四面运动模型、前哨的三面模型仍在下游；新增尺寸不会自动改变运动模型。

方向标签 `LEFT/RIGHT/FRONT/UNKNOWN` 表示装甲板法线相对视线的偏角，不是目标位于画面的左/右侧，也不是转动方向。`q` 是诊断质量分数；`UNKNOWN` 仍可能发布最优姿态。具体参数和显示方法见 [read.md](read.md#orientation)。

EKF 状态为 `[xc, vx, yc, vy, zc, vz, yaw, v_yaw, r, d_zc]`，测量为装甲板 `[x, y, z, yaw]`。状态机包含 `LOST/DETECTING/TRACKING/TEMP_LOST`；短时丢失时仍可预测，因此 `tracking=true` 不表示该帧一定看到了目标。250 Hz 是解算定时频率，不是相机帧率或新观测频率。

## 4. 其他模块从哪里读

| 模块 | 入口与关键位置 |
| --- | --- |
| 真实通信 | [roborts_base_node.cpp](RoboRTS-Base/roborts_base/src/roborts_base_node.cpp) 读取设备和模块；[gimbal.cpp](RoboRTS-Base/roborts_base/src/gimbal.cpp)、[chassis.cpp](RoboRTS-Base/roborts_base/src/chassis.cpp)、[referee_system.cpp](RoboRTS-Base/roborts_base/src/referee_system.cpp) 各自处理 ROS 与协议；`roborts_sdk/` 处理 CRC、传输与回调 |
| 虚拟姿态 | [virtual_serial_node.cpp](JF_vision/rm_hardware_driver/rm_serial_driver/src/virtual_serial_node.cpp) 发布 `/serial/receive`、TF，并同步检测/解算模式 |
| 导航总入口 | [bringup_real.launch.py](pb_sentry/rm_nav_bringup/launch/bringup_real.launch.py)、[bringup_sim.launch.py](pb_sentry/rm_nav_bringup/launch/bringup_sim.launch.py)；分别使用 `config/reality`、`config/simulation` |
| LIO / ICP | `pb_sentry/rm_localization/`；ICP 的 [icp_registration.cpp](pb_sentry/rm_localization/icp_registration/src/icp_registration.cpp) 读取安装后的 PCD，执行粗/精配准与位姿修正 |
| 路径跟随 | [omni_pid_pursuit_controller.cpp](pb_omni_pid_pursuit_controller/src/omni_pid_pursuit_controller.cpp)、[pid.cpp](pb_omni_pid_pursuit_controller/src/pid.cpp) 实现全向平移/旋转 PID、前视点、限速和碰撞检查 |
| 速度变换 | [fake_vel_transform.cpp](pb_sentry/rm_navigation/fake_vel_transform/src/fake_vel_transform.cpp) 接收 `/cmd_vel`、`/local_plan`，发布 `/cmd_vel_chassis` 与相关坐标变换 |
| 行为树 | [rm_behavior_tree.cpp](behavior_tree/rm_behavior_tree/src/rm_behavior_tree.cpp) 注册插件、加载 XML 并 tick；默认 [RMUL_2026.xml](behavior_tree/rm_behavior_tree/config/RMUL_2026.xml)，Groot2 端口 1667 |
| 模型与仿真 | 视觉简化模型 [auto_aim.urdf.xacro](JF_vision/rm_robot_description/urdf/auto_aim.urdf.xacro)；导航模型在 `rm_nav_bringup/urdf`；Gazebo 在 `rm_simulation`；另一套 pb2025 模型使用 xmacro/SDF/URDF 转换 |
| 日志与自启动 | `rm_utils/include/rm_utils/logger` 和 `rm_upstart/`；日志可由 `FYT_LOG_DIR/ROS_LOG_DIR` 覆盖，看门狗需独立配置 |

## 5. 接口与单位

| 话题/服务 | 类型或用途 | 关键语义 |
| --- | --- | --- |
| `/image_raw`、`/camera_info` | `sensor_msgs/msg/Image`、`CameraInfo` | 光学坐标系；图像与标定需对应 |
| `/armor_detector/armors` | `rm_interfaces/msg/Armors` | 沿用图像头，每帧装甲板列表，可为空 |
| `/armor_solver/target` | `rm_interfaces/msg/Target` | `odom` 中的旋转中心/速度；yaw 为弧度、v_yaw 为弧度每秒 |
| `/armor_solver/measurement` | `rm_interfaces/msg/Measurement` | 匹配到的装甲板测量，供调试 |
| `/armor_solver/cmd_gimbal` | `rm_interfaces/msg/GimbalCmd` | yaw/pitch 及误差为度，distance 为米；无目标分支使用负距离 |
| `/recive_angle_` | `roborts_msgs/msg/Rpy` | 真实 RoboRTS 姿态，单位度；`recive` 是保留的代码拼写 |
| `/serial/receive` | `rm_interfaces/msg/SerialReceiveData` | 虚拟节点反馈；不是 RoboRTS 云台的反馈话题 |
| `/armor_detector/result_img`、`/armor_detector/binary_img` | 图像 | debug开启后的720p显示结果和原坐标二值图；查看器优先使用对应 `/compressed` |
| `/armor_detector/debug_armors` | `DebugArmors` | 数字候选的类别、分数、面积、旋转与接受状态；旧灯条调试接口已删除 |
| `/armor_detector/debug_stabilization` | `DebugStabilization` | 阶段1 角点质量门与 PnP 位姿连续性诊断；有订阅者才发布 |
| `/armor_detector/set_mode`、`/armor_solver/set_mode` | `rm_interfaces/srv/SetMode` | `0=自瞄红，1=自瞄蓝`；其他模式不代表本仓库包含对应算法 |
| `/cmd_vel` → `/cmd_vel_chassis` | `geometry_msgs/msg/Twist` | 导航速度经坐标变换传给底盘 |
| `robot_control` | `rm_decision_interfaces/msg/RobotControl` | 行为树发布的扫描/自旋等控制要求 |

三类消息包分别是视觉 `rm_interfaces`、驱动 `roborts_msgs`、决策 `rm_decision_interfaces`，不能混用。字段定义以各包 `msg/srv` 为准，查询命令见运行手册；接口中保留 Rune 等消息不等于具备完整打符功能。

## 6. 构建范围与环境组织

全量脚本实际构建 **35 个项目包 + 2 个固定源码资源/描述依赖 = 37 包**。源码树中另有内嵌的 `joint_state_publisher` 和 `joint_state_publisher_gui` 两个上游包副本；当前外层包阻止递归发现它们，运行使用 apt 安装的关节发布器。不能将“源码 package.xml 数量”和“实际构建清单”混为一谈。

| 分组 | 全量构建的包 |
| --- | --- |
| 视觉，9 | `armor_detector`、`armor_solver`、`rm_auto_aim`、`rm_bringup`、`rm_serial_driver`、`rm_interfaces`、`rm_robot_description`、`rm_utils`、`hik_camera` |
| RoboRTS，2 | `roborts_base`、`roborts_msgs` |
| 行为树，5 | `rm_behavior_tree`、`rm_decision_interfaces`、`behaviortree_ros2`、`btcpp_ros2_interfaces`、`btcpp_ros2_samples` |
| 驱动/定位，4 | `livox_ros_driver2`、`fast_lio`、`point_lio`、`icp_registration` |
| 感知，4 | `imu_complementary_filter`、`linefit_ground_segmentation`、`linefit_ground_segmentation_ros`、`pointcloud_to_laserscan` |
| 导航，7 | `rm_navigation`、`fake_vel_transform`、`teb_local_planner`、`teb_msgs`、`costmap_converter`、`costmap_converter_msgs`、`rm_nav_bringup` |
| 仿真，2 | `ros2_livox_simulation`、`pb_rm_simulation` |
| 模型/控制器，2 | `pb2025_robot_description`、`pb_omni_pid_pursuit_controller` |
| 固定源码依赖，2 | `.local-deps/src` 中的 `rmoss_gz_resources`、`sdformat_tools` |

`build_auto_aim.bash` 构建自瞄所需 12 包；`build_workspace.bash` 构建上述 37 包。依赖统一安装到项目 `.local-deps`；英文物理缓存用于规避中文生成路径问题。环境、命令和迁移方式统一在 [read.md](read.md#build) 维护。

## 7. 第三方来源与许可

本仓库整合多个项目，许可按各目录的 `LICENSE/LICENSE.txt`、源文件声明及 SDK 授权分别保留，不将整个工作区统一改写为一种许可证。下面保留原 README 的来源索引：

| 模块 | 来源/本地许可信息 |
| --- | --- |
| 视觉与自瞄 | FYT 分支，参考 [rm_auto_aim](https://github.com/chenjunnn/rm_auto_aim)；本地 [JF_vision/LICENSE](JF_vision/LICENSE) |
| RoboRTS | [RoboRTS-Base](https://github.com/RoboMaster/RoboRTS-Base)；[本地 LICENSE](RoboRTS-Base/LICENSE) |
| BehaviorTree.ROS2 | [上游](https://github.com/BehaviorTree/BehaviorTree.ROS2)；[本地 LICENSE](behavior_tree/BehaviorTree.ROS2/LICENSE) |
| Livox | [livox_ros_driver2](https://github.com/Livox-SDK/livox_ros_driver2)、[Livox-SDK2](https://github.com/Livox-SDK/Livox-SDK2)；保留驱动和 SDK 各自许可 |
| FAST-LIO / Point-LIO | [FAST_LIO](https://github.com/hku-mars/FAST_LIO)、[Point-LIO](https://github.com/hku-mars/Point-LIO)；各目录许可和 IKFoM 许可保留 |
| 导航转换与 TEB | [costmap_converter](https://github.com/rst-tu-dortmund/costmap_converter)、[TEB](https://github.com/rst-tu-dortmund/teb_local_planner)；源文件与 [TEB 许可](pb_sentry/rm_navigation/teb_local_planner/teb_local_planner/LICENSE) 保留 |
| MultitargetTracker | costmap_converter 内含 [Smorodov/Multitarget-tracker](https://github.com/Smorodov/Multitarget-tracker) 的代码；原目录 README 声明采用 GNU GPLv3，现集中保留该来源与许可说明。它用于动态障碍转换，不表示视觉自瞄采用多目标跟踪 |
| PolarBear 控制器 | [本地许可](pb_omni_pid_pursuit_controller/LICENSE) 和 [贡献约定](pb_omni_pid_pursuit_controller/CONTRIBUTING.md) 保留 |
| 关节状态发布器 | [joint_state_publisher](https://github.com/ros/joint_state_publisher) 的内嵌副本、许可和版本日志保留 |

RapidJSON 等内嵌第三方代码与海康 SDK 的原始授权文件保留。第三方版本 CHANGELOG 不并入本地修改事实，索引见 [CHANGELOG.md](CHANGELOG.md#upstream)。

## 8. 文档维护约定

代码职责和阅读路径改在本文；功能、参数及启动命令改在 `read.md`；修改日期、理由和验证范围追加到 `CHANGELOG.md`。不再给每个包复制一遍同样的安装与验收步骤。历史文档的备份位置和合并清单见修改日志。
