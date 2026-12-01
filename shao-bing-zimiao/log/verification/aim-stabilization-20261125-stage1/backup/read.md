# 运行手册：准备 → 相机 → 自瞄 → 导航

本手册按实际操作顺序写。所有命令在本机 Ubuntu 22.04 / ROS 2 Humble 环境中使用，源码根目录是 `/home/z/桌面/shaobing/shao-bing-zimiao`。

当前目标为 **160×160 mm 红/蓝 LED 数字1、3、7板**，默认使用 `lenet_led.onnx` 与彩色分割。先按第3节启动，再按第3.5节选择红色或蓝色，默认蓝色。两种颜色共用字形模型。

先完成[启动前准备](#terminal)，再选择要运行的功能。每个功能都按“准备什么、开几个终端、每个终端做什么、怎么看结果、怎么停止”说明。

| 要做的事 | 准备的设备 | 终端数量 | 对应章节 |
| --- | --- | --- | --- |
| 只打开相机、查看原图 | 海康 USB 相机 | 2 个：启动、预览 | [第 2 节](#camera) |
| 相机识别自瞄，使用虚拟云台 | 海康 USB 相机 | 3 个：启动、原图、识别图 | [第 3 节](#auto-aim) |
| 不接设备，检查自瞄节点 | 无 | 2 个：启动、检查 | [第 3.6 节](#no-hardware) |
| 自瞄接入真实云台 | 相机、下位机 | 3 个：启动、原图、识别图 | [第 3.7 节](#serial) |
| 实车导航 | Livox 雷达、底盘、场地地图 | 4 个：模型、导航、底盘、检查；只看定位可省略底盘终端 | [第 4 节](#navigation) |

代码结构和模块原理看 [README.md](README.md)，修改与测试记录看 [CHANGELOG.md](CHANGELOG.md)。

<a id="terminal"></a>
## 1. 开启功能之前先做什么

### 1.1 打开工作区

在系统终端执行：

```bash
code "/home/z/桌面/shaobing/shaobing.code-workspace"
```

后面的终端可以在 VS Code 中打开。点击“终端 → 新建终端”，也可以使用系统终端。终端 A/B/C/D 表示不同终端，不是在同一个终端连续执行所有启动命令。

### 1.2 每个终端先进入目录、加载环境

**每新开一个终端，都先执行这两行：**

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
```

后面各终端的完整启动代码块已经包含这两行，可以直接逐块复制。不要只在终端 A 加载环境，而忘记终端 B/C。使用 `source`，不要改成 `bash scripts/env_auto_aim.bash`；避免叠加 Conda、ROS1 或其他工作区环境。

### 1.3 第一次启动前检查一次

在已加载环境的终端执行：

```bash
echo "$ROS_DISTRO"
command -v python3
ros2 pkg prefix hik_camera
ros2 pkg prefix rm_bringup
ros2 pkg prefix rm_nav_bringup
```

应看到 `humble`、`/usr/bin/python3`，三个包都能找到。包路径指向 `/home/z/.cache/shaobing/.../install/` 是正常的，源码仍在桌面目录。

本机依赖和编译已准备好，日常运行不需要反复安装或编译。若移动了仓库、改了 C++ 或新增了资源，先按[第 6.1 节](#build)重新编译。

### 1.4 开始前关闭上一套相同功能

- 从“只开相机”切换到“自瞄”时，先停止原相机节点；自瞄入口会自己开启相机。
- 同一个相机只启动一个取流进程，同一个串口只启动一个驱动。
- 首次按本手册运行导航时，先停止其他自瞄/导航入口，避免重复节点和 TF。
- 启动终端会一直被占用，这是正常的；保持它运行，再去另一个终端执行下一步。

## 2. 只运行相机节点、打开原图

<a id="camera"></a>
### 2.1 开启前准备

1. 接好海康 USB 工业相机，优先使用正常的 USB3 接口和线缆。
2. 关闭 MVS 或其他正在占用这台相机的程序。
3. 打开 **2 个终端**。

| 终端 | 用途 | 是否保持运行 |
| --- | --- | --- |
| A | 相机节点，发布图像 | 是 |
| B | 原图预览窗口 | 是 |

### 2.2 终端 A：开启相机节点

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
ros2 run hik_camera hik_camera_node --ros-args \
  -r __node:=camera_driver \
  --params-file JF_vision/rm_bringup/config/node_params/camera_driver_params.yaml \
  -p use_sensor_data_qos:=true
```

当前统一入口读取的相机 YAML 中，曝光为 `1500.0` 微秒，增益为 `8.0`；实际运行值可用 `ros2 param get /camera_driver exposure_time` 查看。本机MV-CA016-10UC实测增益范围为0～17.0166，原28超出范围，已改为合法值。曝光和增益是浮点参数，在线调整时保留小数点。LED板先使用当前起点，在已加载环境的另一个终端可恢复为：

```bash
ros2 param set /camera_driver exposure_time 1500.0
ros2 param set /camera_driver gain 8.0
```

LED板原图应能分清发光笔画与未点亮的点阵。整块板被红/蓝泛光淹没时先降低曝光或增益；数字较暗时再小幅提高。提高曝光会增加运动模糊，并可能限制取流帧率。以上是本机起点，运行中的调整不会自动写回YAML。

这里的节点名是 `/camera_driver`，使用自瞄同一份相机参数和标定。正常日志应出现 `Found camera count` 大于 0、`Publishing image!`。终端 A 不会自动弹出预览窗口。

出现 `No camera found!` 时，先检查设备连接、权限和占用，暂时不要继续开第二套相机节点。

### 2.3 终端 B：打开相机预览

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
python3 scripts/view_image.py /image_raw
```

应弹出720p预览窗口。此时只开启相机，没有装甲板检测框。查看器默认优先订阅 `/image_raw/compressed`，保留最新帧；如果只有原图发布者则自动回退 `/image_raw`。相机恢复原生1440×1080全幅取流，不裁切视野；查看器等比缩为960×720，左右各留160像素黑边，窗口画布仍为1280×720。相机 `frame_rate=0.0` 不限制取流；本节原图查看器不额外限速，自瞄结果预览另设75FPS上限。

如果没有画面，在终端 B 按 `Ctrl+C` 退出查看器，再分别检查：

```bash
ros2 topic info /image_raw --verbose
python3 scripts/view_image.py /image_raw --check --timeout 10
```

`--check` 只检查一帧解码，不打开窗口；成功时打印实际订阅话题、源分辨率、预览分辨率和图像编码。`--transport raw` 可强制订阅原图，`--transport compressed` 可强制压缩传输；直接传入 `/image_raw/compressed` 也可以。通常使用上面的原命令即可自动选择。

### 2.4 如何停止、接下来做什么

先在预览窗口按 Q/Esc，再到终端 A 按 `Ctrl+C` 停止相机。如果接下来运行自瞄，按第 3 节重新启动；不要让终端 A 的独立相机继续占用设备。

<a id="auto-aim"></a>
<a id="camera-auto-aim"></a>
## 3. 运行自瞄

### 3.1 开启前准备

日常先使用“**真实相机 + 虚拟云台**”检查识别，不需要接下位机。

1. 接好海康相机。
2. 停止第 2 节的独立相机进程及其他自瞄进程。
3. 打开 **3 个终端**。

| 终端 | 用途 | 运行内容 |
| --- | --- | --- |
| A | 开启整套自瞄节点 | 相机、检测器、解算器、虚拟姿态、模型 |
| B | 查看原始画面 | `/image_raw` |
| C | 查看识别结果 | `/armor_detector/result_img` |

同一用户、同一ROS域只运行一套自瞄。再次运行启动命令若提示`already running`，先到原启动终端按`Ctrl+C`，等它退出后再启动；预览终端可以单独保留。入口的重复启动检查只执行一次，不增加每帧检测等待。

### 3.2 终端 A：开启自瞄节点

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
ros2 launch rm_bringup auto_aim.launch.py
```

这条命令默认 `camera=true`、`virtual_serial=true`，已经包含相机节点。保持终端 A 运行，不需要再执行第 2 节的相机命令。

| 节点 | 作用 |
| --- | --- |
| `/camera_driver` | 发布原图和相机内参 |
| `/armor_detector` | 数字分类、默认轮廓四点、PnP与720p调试图像 |
| `/armor_solver` | 目标跟踪与云台解算 |
| `/serial_driver` | 模拟云台姿态和识别模式 |
| `/robot_state_publisher` | 发布相机静态坐标关系 |

日志中 `Set mode to AUTO_AIM_BLUE` 即使显示为 WARN，也只是当前蓝色识别模式提示。虚拟云台模式用于查看识别结果，不会连接真实云台。

### 3.3 终端 B：查看原图

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
python3 scripts/view_image.py /image_raw
```

### 3.4 终端 C：查看识别结果

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
python3 scripts/view_image.py /armor_detector/result_img
```

让红色或蓝色LED数字“3”完整进入画面。当前默认路线：**颜色与亮点分割→连通域裁切→小图旋正和批量LeNet分类→数字轮廓旋转外接矩形四点→PnP**。灯条识别仍关闭；模板配准和旧多目标二维关联也默认关闭。候选通过类别/置信度/轮廓过滤及各轨关联检查后当帧画绿色框，**P0/P1/P2/P3 固定为数字自身左下/左上/右上/右下**，原图和内参不随分类方向旋转。数字框中心不等于板中心，`range` 是估算板中心距离，单位米。

默认开启 `classifier_deskew`：根据旋转外接矩形直接采样出转正的20×28数字小图，左右各补4像素；每个候选仍分类四个朝向，保留横放、倒置目标的分类能力。没有新增逐角度搜索、等待帧或整图旋转。它针对画面内歪斜，不能消除左右侧转/上下俯仰的透视误差。需要对比时，将YAML中的 `classifier_deskew` 改为 `false` 后重启；这会恢复水平裁切输入，四方向批量推理仍保留。

当前 `classifier_batch_size: 3` 将同一帧已裁出的候选分为每组最多3个，每个候选仍有4个朝向，最多12张小图一起分类；最后不足3个的候选也在本帧立即处理，不等下一帧。该参数只在启动时读取，允许1～3；需要对比时在YAML中设为1，重启检测节点后按原命令运行。它只减少分类推理调用开销，保留现有历史关联，不增加时域平滑或预测绿框保持；轮廓四点、0.75门限、64个粗筛候选上限、最多3轨和PnP规则保持原设置。几何抖动仍需按原图和四点检查，批量分类不保证端到端零延迟。

识别结果和查看器固定输出1280×720，预览上限75FPS（`preview.max_fps: 75.0`），相机取流与检测继续不设人为帧率上限，实际帧率取决于相机、检测、压缩传输和机器负载。查看器右上角显示 `FPS: xx.x`，统计最近1秒内成功解码并提交显示的新画面，每0.25秒刷新数字；重复刷新旧画面不计帧，断流约1秒后降至0。原图预览和识别结果预览均支持，关闭并按原命令重新打开预览窗口即可显示FPS。修改预览输出上限需重启检测节点。查看器优先使用压缩传输，启动命令保持原样。相机原图固定为1440×1080全幅；检测、四角和PnP使用原图坐标和原始内参，显示才等比缩放到720p。相机 `frame_rate: 0.0` 不设采集上限，检测不等待预览；`preview.max_fps: 75.0` 只限制结果调试图像的绘制/发布，不限制Armors检测结果。实际预览可能因负载低于75FPS；窗口FPS表示收到并提交显示的新画面，不等于相机硬件帧率。修改代码后先停止旧自瞄和旧预览，再执行终端A/C的原命令；只启动一套自瞄。

检测器完成PnP后先发布装甲板结果，再交给独立预览线程；图像与位姿header的时间戳和`frame_id`不一致时只跳过该预览任务。显示时先把1440×1080背景等比缩为960×720、放入1280×720画布并左右各留160像素黑边，再按像素中心映射浮点四角，以`shift=8`定点坐标和`LINE_AA`叠加框线、角点与中心；点号、数字/方向标签和相机中心也随之映射。预览最多1帧处理中、1帧待处理，新帧替换尚未处理的旧帧；没有预览订阅者时不创建该帧任务，关闭debug或退出节点时先停止工作线程。

查看器在解码前按整数ROS纳秒戳拒绝同一源时钟阶段内的迟到/重复正戳，零戳按到达顺序显示且不影响重置计时；传输切换、发布者非空集合不相交、回跳至少1秒或旧戳到达时已连续1秒未接受正戳会重建阶段，阶段边界的旧包与时钟重置仍可能混淆。此轮只减少绘制量化和迟到帧覆盖，识别/分类、原始四角测量、二维卡尔曼关联、PnP、后端EKF及相机/检测参数保持原设置，不增加时域平滑、等待队列或旧框保持；它不能消除测量几何噪声，也不保证端到端零延迟。启动与预览命令、相机/检测不限速及75FPS预览上限保持原样。

当前最多同时显示三个绿色框，均来自本帧有效轮廓。`selection.max_targets=3`，允许设置为1～3；设为1可对比原来的单框限制。每个框独立保持身份与运动状态，候选一对一分配，同一候选不能重复占用多个框；有歧义时允许少于三个框。每条新轨迹首次通过现有单帧筛选即输出（`selection.min_observations=1`、`selection.confirm_time=0.0`），取消二次观测及40ms确认等待；速度仍需两次真实观测初始化，获得连续观测后，使用图像中心位置/速度卡尔曼及相机时间戳预测匹配位置，保留数字、尺度、语义角点和歧义检查，急停/反向时可在原位置门限内保守续接。预测外推最多0.10秒、偏移最多为上次框对角线的2倍；已锁定且确有漏帧时，距上次实测0.10～0.20秒内可在受限区域接受唯一有效候选，直接续接身份，此时匹配中心停在最多0.10秒的预测位置，不再向远处外推。短时漏检保留身份但不刷新最后观测时间，0.25秒未接回后清空旧身份，下一次有效候选当帧重新建立轨迹。当前类别白名单允许数字1、3、7，三个框可对应三类数字的不同目标；其他编号仍需显式配置。全图检测仍每帧一次，同帧候选合并分类推理；最多三个框分别进入PnP，实际耗时仍需比较。后端仍只选择一个目标瞄准。预测只用于关联，不补画旧绿框、不显示预测框、不把预测四点送入PnP；旧多目标二维跟踪分支仍关闭。`/armor_detector/armors` 仍可能因PnP误差门限而为空；下游 `/armor_solver/target` 的 `tracking=true` 仍可能来自短时预测，应结合后端诊断中的 `measurement_matched` 判断这一帧是否获得了真实测量。

后端EKF已补充连续漏测协方差传播、重新捕获时的协方差重置、Q轴系数及时间间隔处理。`TEMP_LOST` 在有效测量接回后直接恢复跟踪，丢失按实际经过时间判断；过期或长停顿后重新初始化。修改完成后仍须退出旧实例，按原命令重启整套自瞄，前后端和新诊断消息才能一起生效。真实快速运动效果仍需实机比较，不能据此认定背景误识别或距离漏检已经解决。轮廓包围框是虚拟四角，斜视时存在透视近似误差；先观察完整数字、点号和框的变化，再用已知距离检查测距。

#### 3.4.1 本轮尺寸和标定

[armor_detector_params.yaml](JF_vision/rm_bringup/config/node_params/armor_detector_params.yaml) 的 `geometry` 段已录入用户手测值，**配置全部使用米**：

| 项目 | 数字3 | 数字1 | 数字7（红蓝相同） |
| --- | ---: | ---: | ---: |
| 板宽 / 板高 | 160 / 160 mm | 160 / 160 mm | 160 / 160 mm |
| 左 / 右留白 | 38 / 50 mm | 37.9 / 70 mm | 30 / 38 mm |
| 上 / 下留白 | 8 / 8 mm | 8 / 8 mm | 8 / 8 mm |
| 数字宽 / 高 | 72 / 144 mm | 52.1 / 144 mm | 92 / 144 mm |
| 字形中心相对板中心 | 偏左6 mm | 偏左16.05 mm | 偏左4 mm |

按数字摆正后的方向定义，配置使用米。`geometry`公共字段保留3的尺寸，`geometry.digit_1`与`geometry.digit_7`分别配置1和7；`geometry.number_ids: ["1", "3", "7"]`允许三者输出位姿。分类后按编号选择物理模型，不能让1或7沿用3的72 mm宽度。PnP、重投影、正深度检查、不确定度和可选BA使用同一份已选模型；相机K/D与TF不变。

物体原点均为板中心，X朝板外、Y向左、Z向上，四物点顺序BL/TL/TR/BR。3为(0,.042,−.072)、(0,.042,.072)、(0,−.030,.072)、(0,−.030,−.072)m；1为(0,.0421,−.072)、(0,.0421,.072)、(0,−.010,.072)、(0,−.010,−.072)m。尺寸中已经包含字形偏移，7为(0,.050,−.072)、(0,.050,.072)、(0,−.042,.072)、(0,−.042,−.072)m。发布后不能再重复补偿字形偏移。解算器命中区域仍为0.160×0.160 m。

修改几何后重启检测器。当前`registration.enabled=false`，采用当前帧轮廓四点；保留的可选模板仍仅针对3，不能直接用3的模板为1或7输出模板位姿。

相机使用 [camera_info.yaml](JF_vision/rm_bringup/config/camera_info.yaml) 中的1440×1080全幅标定，发布的原图与CameraInfo均为1440×1080，ROI偏移恢复为 `(0,0)`，K/P/D使用原值（K主点691.974378、534.778655），不再扣除720p裁切偏移。PnP重投影门限仍为3px；图像与CameraInfo尺寸不一致时跳过PnP并提示检查标定。手机照片不能套用海康内参。分类器只采样候选数字小图；四点始终保存原图坐标，显示用的720p缩放不会改变PnP输入，不要再次手动去畸变或按预览尺寸缩放内参。相机真实安装方向仍由TF外参表达。

#### 3.4.2 当前路线与保留的研究开关

同一份YAML保存路线开关，修改后重启检测器：

| 配置 | 当前值与作用 |
| --- | --- |
| `registration.enabled` | `false`：数字轮廓外接矩形四点；不加载模板、不运行ECC |
| `tracking.enabled` | `false`：保留的多目标二维关联分支关闭，不进行该分支预测搜索 |
| `selection.enabled` | `true`：保留各轨关联，最终输出0～3个本帧目标；默认首帧通过筛选即输出，丢失超时0.25秒 |
| `selection.min_observations / confirm_time` | `1 / 0.0`：取消前端二次观测和40ms等待；参数在启动时读取 |
| `selection.max_targets` | `3`：同时保留的轨迹/输出框上限，允许1～3；修改后重启整套自瞄 |
| `selection.motion_enabled` | `true`：每条轨迹内启用二维位置/速度卡尔曼预测关联；改为false可对比原位置关联 |
| `selection.prediction_horizon` | `0.10`秒：允许运动外推的最长观测间隔 |
| `selection.recovery_timeout` | `0.20`秒：已锁定目标确有漏帧后的受限续接窗口；超过0.10秒不继续向外推中心，只接受唯一有效候选 |
| `selection.max_prediction_scale` | `2.0`：预测中心偏移的上限，单位为上次框的对角线长度 |
| `selection.measurement_noise_px` | `2.0`像素：二维中心测量噪声起点 |
| `selection.acceleration_noise` | `3000.0`像素/秒²：二维运动模型的加速度噪声起点 |
| `digit.allowed_numbers` | `["1", "3", "7"]`，检测与画框放行1、3、7，可在线修改；与仅限制PnP的geometry编号不同 |
| `angle_rescue.enabled` | `true`：主流程整帧零有效候选时，最多2个候选在同帧完成近邻片段联合与小图去剪切补救；修改后重启 |
| `classifier_threshold` | `0.75`，提高会减少部分误检，也可能增加远处漏检 |
| `classifier_deskew` | `true`，数字小图旋正，每个候选保留四方向分类；修改后重启 |
| `classifier_batch_size` | `3`，同帧每组候选上限，允许1～3；余项立即处理，设1可对比逐候选推理，修改后重启 |
| `digit.min_fill_ratio / max_fill_ratio` | `0.15 / 0.90`，前景面积占旋转包围框比例 |
| `digit.min_number_aspect_ratio / max_number_aspect_ratio` | 数字3保持`0.20 / 1.88`；轮廓门限不是实机视角保证 |
| `digit.min_number_1_aspect_ratio` | `0.145`，1比3窄，使用独立下限；上限仍1.88 |
| `preview.width / height / max_fps` | 尺寸固定 `1280 / 720`；`max_fps=75.0` 将预览限制至最高75FPS，不影响检测；设0可解除预览上限 |
| `geometry.number_ids` | `["1", "3", "7"]`，按编号选择3的公共尺寸或`geometry.digit_1` / `geometry.digit_7` |

大角度补救在本帧主流程零有效检测时执行，正常帧走原检测输出。最多2个补救候选，每个4个朝向，原小图与去剪切小图合为一次推理批次，最多16张28×28小图。局部片段联合使用现有分割标签，最大间隙8像素、最多4个片段、窗口最长512像素；联合后继续执行原面积/短边/轴向比例及语义几何筛选。四角由实际原图前景生成，分类去剪切不改写测量坐标。三块板都需要补救时，当前预算最多救回2块；已有普通检测结果时，采用原流程本帧结果。

对比补救效果时，可在YAML中设置`angle_rescue.enabled=false`，保持`classifier_threshold=0.75`，重启整套自瞄后用同一场景比较。新默认取消前端二次确认，首个有效候选当帧准入。降低置信度会增加误检可能，需结合真实背景与诊断观察。补救处理有限剪切和近邻断笔，严重失焦、遮挡、强透视和未通过原几何门限的字形仍可能无框。当前使用LED照片微调的LeNet；它是小样本初版，尚无实机大角度/高速运动召回率保证。

模板图片路径、`reference_corners`、配准门限及旧tracking段参数保留为可选研究分支。模板和旧多目标二维关联两个开关均关闭，其参数不用于默认画框；当前多轨首帧准入及运动预测由selection段控制，selection参数均在启动时读取，修改后重启检测器。`tracking.enabled=false` 不会关闭 `selection.motion_enabled=true` 的预测关联。后续启用研究分支时需重新验证模板/几何与时序行为。原有 `armor_solver` 三维跟踪独立于这里的二维开关，继续运行。

后端时间参数位于 [armor_solver_params.yaml](JF_vision/rm_bringup/config/node_params/armor_solver_params.yaml)：`tracker.lost_time_thres=1.0`秒按最后一次成功测量计时；`tracker.max_prediction_gap=0.25`秒限制相邻输入的中断长度。连续收到空帧时保留短时预测，有效测量接回后直接恢复TRACKING；相邻输入中断超过0.25秒或跟踪超时，则清空旧状态和协方差、重新确认。整个图像流停止时，定时器也会在丢失超时后停止沿旧目标外推。这两个后端参数与二维的0.10/0.20/0.25秒窗口分别控制不同阶段，修改后需重启整套自瞄。

阶段2在同一配置中增加解算侧异常测量门控：`tracker.nis_gate_enabled`（默认 `false`，先观察）、`tracker.nis_threshold`（默认 `13.28`，4 维测量 χ²99% 起点）、`tracker.armor_jump_guard`（默认 `true`）、`tracker.max_armor_jump_yaw`（默认 `2.8274` 弧度）。NIS 超阈值时该帧按未匹配处理、不写入位置/速度，`/armor_solver/debug_tracking` 的 `reason` 记为 `INNOVATION_GATE`、`nis` 输出实际值（未启用或不可用时为 -1）。开启前先用 `python3 scripts/diagnose_detection.py --counters-only` 观察 NIS 与拒绝原因分布，再用真实日志校准阈值。

<a id="orientation"></a>
结果中的 LEFT/RIGHT/FRONT/UNKNOWN 是板面朝向诊断，`q` 是质量分数。默认关闭固定俯仰BA时，方向标签会保守显示UNKNOWN、q=0，但仍可输出PnP位姿和距离；这不等于环境错误。方向参数在 [armor_detector_params.yaml](JF_vision/rm_bringup/config/node_params/armor_detector_params.yaml) 的 `pose` 段，修改后重启节点。更详细的算法脉络见 README。

<a id="color"></a>
### 3.5 切换红蓝、检查检测结果

当前默认 `digit.foreground_mode=color`，识别红/蓝LED发光数字1、3、7。白色印刷数字不再是默认目标。**复用终端 B**：先在原图窗口按 Q 退出查看器，终端 A/C 保持运行。虚拟模式下通过下面命令选颜色，默认蓝色；同一时刻按选定的目标颜色分割，并非自动把红蓝两队同时当作敌方。

```bash
# 改为识别红色
ros2 param set /serial_driver vision_mode 0
```

需要蓝色时执行：

```bash
ros2 param set /serial_driver vision_mode 1
```

真实串口模式由下位机发送识别模式，不使用上述虚拟节点参数。

LED分割只使用当前帧：先要求目标颜色通道比绿色及另一颜色高25，再保留亮度≥160的颜色支持；以该颜色当前峰值的0.98作为亮点阈值，只向亮点周围扩两像素，3×3中值去孤点，最后7×7闭运算连接点阵。不做跨帧等待。参数在线可调，但不会自动写回配置：

```bash
ros2 param get /armor_detector classifier_model
ros2 param get /armor_detector digit.foreground_mode
ros2 param set /armor_detector digit.value_min 160
ros2 param set /armor_detector digit.color_seed_ratio 0.98
ros2 param set /armor_detector digit.color_close_kernel 7
```

`color_seed_ratio`允许0～1，0关闭亮点支持限制；`color_close_kernel`允许1～15的奇数，过大可能把背景与数字相连。只有同色背景特别亮、目标明显较暗时，全帧峰值阈值可能压掉暗目标；先调曝光/增益，必要时降低该比例并用真实背景检查误检。不要同时盲目降低所有筛选阈值。

新模型联合识别1、3、7。28×28输入和卷积层保持不变，输出从9类扩为10类，7追加到最后；原九类索引保持。运行时必须配对`lenet_led.onnx`和`label_led.txt`；原`lenet.onnx`仍配`label.txt`。保持0.75分类门限，7的独立宽高比上限为2.40，1、3仍为1.88。白色不作为当前识别目标。

这批7的01/02/03/09/10训练，06/07/08低曝光组只检查字形，04/05极端俯仰/泛光提取变形不训练。最终11/11字形和17个背景裁剪检查通过，红蓝合成检测与混合三类几何回归通过。整图7只在01/02/03/04/09/10正确输出：06/07/08被原颜色阈值截断而漏检，05仍误作1；旧1的严重泛光补充10可能误作7。未降低生产颜色阈值，不保证这些困难图可靠。7没有实拍蓝色样本，蓝色通过共用字形的合成RGB检查和虚拟ROS检查。完整记录见`log/verification/led-digits-1-3-7-20261124/REPORT.md`。关闭旧实例并按原命令重启后加载新模型和代码。

模式切换后，可在同一个终端 B 分别检查节点、装甲板和 TF：

```bash
ros2 node list
ros2 topic echo /armor_detector/armors --once --qos-reliability best_effort
ros2 topic echo /armor_solver/target --once --qos-reliability best_effort
ros2 run tf2_ros tf2_echo odom camera_optical_frame
```

最后一个命令持续输出，按 `Ctrl+C` 退出。`armors` 可以为空；`tracking=true` 也可能是短时丢失后的预测。

要恢复终端 B 原图窗口，重新运行 `python3 scripts/view_image.py /image_raw`。要看二值图，可在终端 C 退出结果查看器后，改用 `python3 scripts/view_image.py /armor_detector/binary_img`。

<a id="no-hardware"></a>
### 3.6 没有相机时：只检查自瞄节点

使用 **2 个终端**，无需设备。终端 A 执行：

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
ros2 launch rm_bringup auto_aim.launch.py camera:=false
```

终端 B 执行：

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
ros2 node list
ros2 run tf2_ros tf2_echo odom camera_optical_frame
```

这时应有检测、解算、虚拟串口和模型节点，TF 可查询；没有图像源，所以没有实时画面或有效图像检测。固定测试图的自动检查见第 6.2 节。

<a id="serial"></a>
### 3.7 需要接真实云台时

仍使用第 3.1 节的 **3 个终端**，只替换终端 A 的启动命令。开始前先接好相机与下位机，并核对 [base.yaml](RoboRTS-Base/roborts_base/config/base.yaml)：

- 当前端口 `/dev/ttyACM0`，波特率 `115200`；以实际设备和固件为准。
- 当前只加载 `gimbal` 模块。
- 当前 `enable_control=true` 会发送云台控制；仅检查反馈时，先在实际加载的配置中设为 false。

确认设备可用后，终端 A 执行：

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
ros2 launch rm_bringup auto_aim.launch.py virtual_serial:=false
```

终端 B/C 的原图、结果图命令与第 3.3/3.4 节相同。这个入口已经启动 RoboRTS，不再额外运行 `roborts_base base.launch.py`。

真实模式没有虚拟 `/serial_driver`，颜色切换时复用退出查看器后的终端 B，分别调用两个服务：

```bash
ros2 service call /armor_detector/set_mode rm_interfaces/srv/SetMode "{mode: 0}"
ros2 service call /armor_solver/set_mode rm_interfaces/srv/SetMode "{mode: 0}"
```

`0=红，1=蓝`，两条保持一致。真实角度反馈使用 `ros2 topic echo /recive_angle_ --once` 查看，角度单位为度。

### 3.8 如何停止自瞄

先在终端 B/C 的查看器中按 Q/Esc，再在终端 A 按 `Ctrl+C`。切换到另一种自瞄启动方式前，先停止原终端 A 的整套节点。

<a id="navigation"></a>
## 4. 运行实车导航

### 4.1 开启前准备

1. 给 Livox 雷达上电、接好网口，确认网卡与雷达 IP 对应。
2. 检查整车入口使用的 [MID360_config.json](pb_sentry/rm_nav_bringup/config/reality/MID360_config.json)。独立 Livox 驱动的配置文件位于另一个目录，不能混用。
3. 检查雷达安装外参 [measurement_params_real.yaml](pb_sentry/rm_nav_bringup/config/reality/measurement_params_real.yaml)。当前 xyz 为 `0.0 -0.2 0.35`、rpy 为 `0 0 0`，要与实车一致。
4. 确认导航场地与地图一致。下例选择 RMUL，对应仓库内 `map/RMUL.yaml` 和 `PCD/RMUL.pcd`。
5. 停止其他导航、自瞄和独立雷达进程。

**实车完整运行准备 4 个终端。只看定位、不接底盘时，省略终端 C，共 3 个。**

| 终端 | 用途 |
| --- | --- |
| A | 机器人静态模型与雷达安装 TF |
| B | 雷达、LIO、定位、Nav2 和 RViz |
| C | 底盘串口，仅实车移动时使用 |
| D | 检查地图、TF 和速度输出；建图时保存地图 |

导航是整车链路。雷达、TF、地图和底盘接口都要匹配，启动窗口本身不代表机器人已经具备实际导航能力。

### 4.2 终端 A：先发布模型与安装 TF

当前实车导航入口中的模型发布动作未启用，需要单独提供 `base_link → livox_frame`。先按当前外参生成模型，再启动发布：

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
mkdir -p log/manual
xacro pb_sentry/rm_nav_bringup/urdf/sentry_robot_real.xacro \
  xyz:="0.0 -0.2 0.35" rpy:="0 0 0" > log/manual/navigation.urdf
ros2 run robot_state_publisher robot_state_publisher log/manual/navigation.urdf
```

如果修改了安装外参，上述 xyz/rpy 也要同步；若整车其他入口已经发布同一套模型，不再重复启动终端 A。保持终端 A 运行。

### 4.3 终端 B：开启已有地图导航

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
ros2 launch rm_nav_bringup bringup_real.launch.py \
  mode:=nav lio:=fastlio localization:=icp world:=RMUL \
  lio_rviz:=false nav_rviz:=true
```

这条总入口已经开启雷达驱动，不再单独执行 Livox 启动命令。示例选用 FAST-LIO、ICP 和 RMUL 地图；Point-LIO 的选择值是 `lio:=pointlio`。

等待传感器和定位初始化。RViz 应能加载地图、接收点云并显示机器人位置；先核对定位是否符合现场，再发送导航目标。定位分支可选 ICP、AMCL 或 slam_toolbox，切换分支需具备对应资源，下例不混用多套定位。

### 4.4 终端 C：实车移动时开启底盘驱动

导航总入口不包含 RoboRTS 底盘串口。开始前核对 [base.yaml](RoboRTS-Base/roborts_base/config/base.yaml) 的实际端口、模块和固件；**当前配置只有 `[gimbal]`，要使用底盘需根据实车配置启用 `chassis` 模块**。

配置好并确认没有其他进程占用串口后：

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
ros2 launch roborts_base base.launch.py
```

只检查雷达、地图与定位时，不启动此终端。导航速度由 `/cmd_vel` 经速度变换成为 `/cmd_vel_chassis`；话题有输出不等于底盘接口和固件已经调通。

### 4.5 终端 D：检查结果

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
ros2 node list
ros2 topic list -t
ros2 topic echo /map --field info --once --qos-durability transient_local
ros2 run tf2_ros tf2_echo map base_link
```

最后的 TF 命令持续运行，按 `Ctrl+C` 退出后，还可分别检查：

```bash
ros2 topic hz /livox/lidar
ros2 topic echo /cmd_vel_chassis --once
```

每条持续命令结束后再执行下一条。雷达消息应持续到达；地图信息和 `map → base_link` 应可获取。未设置目标或控制器没有激活时，速度话题可能暂时没有消息。

### 4.6 如果要建图，替换终端 B 的命令

先在终端 B 按 `Ctrl+C` 停止已有地图导航，再执行：

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
ros2 launch rm_nav_bringup bringup_real.launch.py \
  mode:=mapping lio:=fastlio world:=RMUL lio_rviz:=false nav_rviz:=true
```

终端 A 的模型保持运行，终端 C 仍按是否使用真实底盘决定。建图完成后，在终端 D 保存二维地图：

```bash
mkdir -p log/maps
ros2 run nav2_map_server map_saver_cli -f log/maps/my_map
```

保存的二维地图不能替代 ICP 使用的三维 PCD。LIO 的 Log/PCD 输出由 `output_dir` 控制，从根目录启动默认写 `log/lio`。后续用新场地导航时，需要准备相互匹配的二维地图、PCD 和参数。

### 4.7 如何停止导航

先停止导航目标和实车移动，再分别在终端 C、B、A 按 `Ctrl+C`；终端 D 若正在运行查询，也按 `Ctrl+C`。不要同时开启建图与另一套导航总入口。

<a id="other-functions"></a>
## 5. 其他功能怎么开启

这些功能分别运行。每个新终端仍先执行第 1.2 节的两行环境准备。

| 功能 | 终端安排 | 启动命令 |
| --- | --- | --- |
| Gazebo 场景 | 1 个启动终端，窗口由 launch 打开 | `ros2 launch pb_rm_simulation rm_simulation.launch.py world:=RMUL gui:=true rviz:=true` |
| 无界面 Gazebo | 1 个终端 | `ros2 launch pb_rm_simulation rm_simulation.launch.py world:=RMUL gui:=false rviz:=false` |
| 仿真建图 | 1 个总启动终端，另开 1 个检查终端 | `ros2 launch rm_nav_bringup bringup_sim.launch.py mode:=mapping lio:=fastlio world:=RMUL nav_rviz:=true` |
| pb2025 模型 | 1 个终端 | `ros2 launch pb2025_robot_description robot_description_launch.py use_rviz:=true` |
| 比赛行为树 | 在已准备好的整车数据链上，额外开 1 个终端 | `ros2 launch rm_behavior_tree rm_behavior_tree.launch.py style:=RMUL_2026` |

仿真建图入口已包含 Gazebo，不同时再开独立 Gazebo。行为树需要比赛/血量/热量、目标和导航数据，当前仅云台配置不能提供完整输入；普通相机和自瞄检查不需要开启它。

<a id="build"></a>
## 6. 编译、自动检查与排错

### 6.1 什么时候重新编译

修改 C++、消息、CMake、新增文件或移动工作区后，在 **1 个准备终端**执行：

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
AUTO_AIM_BUILD_TESTING=ON bash scripts/build_workspace.bash
source scripts/env_auto_aim.bash
```

只重编自瞄相关包时，将 `build_workspace.bash` 换成 `build_auto_aim.bash`。修改已有 YAML 后通常重启相关节点即可，不必每次全量编译。

仅首次部署或缺失依赖时，在构建前执行以下两条；当前本机已完成这一步：

```bash
bash scripts/install_system_deps.bash
bash scripts/setup_workspace_deps.bash
```

### 6.2 无硬件自动检查

使用 **1 个终端**。这些脚本自己启动所需的隔离测试进程，无需先手动开启自瞄或相机：

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
python3 scripts/check_virtual_launch.py
python3 scripts/check_pose_orientation.py
python3 scripts/check_roborts_protocol.py
```

三项分别检查虚拟节点/TF、固定测试图/方向显示、PTY 模拟串口。需要全工作区检查时运行 `bash scripts/check_workspace.bash`。

<a id="diagnosis"></a>
### 6.3 有画面但识别不正常

保持自瞄终端 A 运行，在终端 B 退出预览后执行：

```bash
python3 scripts/diagnose_detection.py --seconds 12 --counters-only
```

让完整数字3先静止识别，再快速横移、上下移动或短暂遮挡后放回。该模式不订阅、解码或保存图像，也不监听TF；汇总 `/armor_detector/debug_armors` 与 `/armor_solver/debug_tracking`，按原图时间戳有界配对，结果保存在 `log/detection_时间/summary.json`。保持 `debug=true`。修改本轮代码后先关闭旧自瞄，再按原命令重启整套节点，新接口才能一致。若后端主题没有数据，报告会提示检查旧实例或数据流，不能解释为后端没有拒绝。

| 报告字段/原因 | 含义及下一步 |
| --- | --- |
| `coarse_small_area / coarse_short_side` | 数字或背景连通域面积、短边不足；检查距离、分辨率及数字是否断开 |
| `classifier_rejected / low_confidence` | 分类器未接受或分数不足；放宽宽高比不能解决 |
| `aspect_too_small / aspect_too_large` | 已通过分类，但数字宽高比被过滤；报告会保存比例范围 |
| `fill_too_small / fill_too_large` | 前景占比异常，检查断笔、反光或与背景粘连 |
| 二维选择状态：确认 / 无候选 / 无效候选 / 关联拒绝 / 歧义 | 先看分类和轮廓是否通过，再区分运动匹配失败或多个目标难以区分；默认不等待首次确认，CONFIRMING仅在显式恢复确认参数时出现 |
| `stage_drop_frames.pose_unavailable / pose_filtering` | 已有二维输出，检查标定、尺寸、几何编号及PnP误差 |
| 后端位置 / 角度 / 同号匹配拒绝 | 已有位姿输入但三维关联未接受；与二维无框分开分析 |
| 后端 `prediction_only / measurement_matched / resumed` | 分别为短时纯预测、本帧有效测量更新、漏测后的恢复；预测不能计为新识别 |
| 后端时间异常 / 长停顿重置 / 超时 | 检查图像时间戳和输入间隔，不能靠放宽分类置信度解决 |

同一条计数命令还会订阅3个低频计时主题，每个主题保存最近一个约2秒汇总窗口，输出均值/P95/最大值、样本数和累计预览替换帧数。相机与检测器均支持`timing.enabled`（默认true）及`timing.interval`（默认2.0秒），在对应节点的启动参数YAML中设置后重启；这些参数运行期间只读。检测器允许间隔0.5～60秒，相机要求间隔为正有限值。默认日志中，相机、检测器各约2秒汇总一次，预览开启后还会有独立预览汇总，不会逐帧打印。需要比较预览耗时时，保持终端C的结果预览开启，另开一个已加载环境的终端运行上述12秒诊断；不必关闭预览。仅运行2秒或没有预览订阅者时，预览计时可能没有数据，报告会明确提示，不能按0毫秒理解。

| 计时主题或字段 | 含义与判断 |
| --- | --- |
| `/camera_driver/timing` | `sdk_wait_ms`是SDK取帧调用等待，含等待下一帧；`pixel_convert_ms`是像素转换；`image_publish_ms`是相机发布调用耗时 |
| `/armor_detector/timing` | `tf_ms`、`detect_ms`、`pnp_ms`、`armors_publish_ms`分别定位TF、预处理/分类/二维关联、PnP和结果发布；`callback_to_result_ms`覆盖图像回调至结果发布 |
| `result_frame_age_ms` / 画面`Result age` | Armors发布后距离图像header时间的帧龄，包含header之后的排队、TF、检测、PnP和结果发布；header在像素转换后赋值，因此不包含曝光、SDK取帧等待、像素转换，也不包含查看器解码与GUI显示 |
| `/armor_detector/preview_timing` | `queue_wait_ms`是预览任务等待；`render_ms`含绘制缩放；`image_publish_ms`含该发布调用中的压缩与传输；`preview_frame_age_ms`为预览发布后的图像帧龄 |
| `replaced_frames` | 预览累计替换的待处理任务数，表示丢弃旧预览以追上最新帧，不是识别失败数 |
| `sample_count / P95` | 均值和最大值来自整个统计窗口，P95来自最近最多256个样本；这些窗口指标不等同于曝光到屏幕的完整延迟 |

计数模式依旧不订阅、解码或保存图像，也不监听TF；增加的是低频标量计时消息。图像publish计时不包含查看器解码和GUI，`detect_ms`也不是单独LeNet推理耗时。前端二次观测及40ms初次确认已取消；曝光、最多三框和0.75置信度保留现有设置，据这些阶段统计定位剩余瓶颈。

#### 6.3.1 基线采集、离线回放与识别链校验

稳定化改造阶段的 L0 基线工具（只读，可随时运行；不改变检测/解算行为）：

```bash
# 话题自检与 12 秒基线（输出 log/aim_baseline_<时间>/summary.json）
python3 scripts/aim_baseline.py --check
python3 scripts/aim_baseline.py --seconds 12

# 识别链保护文件哈希（生成/校验）
python3 scripts/protected_hashes.py generate --output log/verification/protected-sha256.json
python3 scripts/protected_hashes.py verify --file log/verification/protected-sha256.json

# 离线帧回放基线（手动；AIM_REPLAY_DIR 指向 1440×1080 原始帧目录）
cd build/armor_detector
AIM_REPLAY_DIR="/path/to/frames" AIM_REPLAY_OUT="/path/to/out" ./test_offline_frames
```

`aim_baseline.py` 按原图时间戳汇总装甲板/目标/指令/诊断/计时；视线角由位姿位置计算，只用于帧间相对比较；`command_age_ms` 不是端到端延迟。`test_offline_frames` 未设置 `AIM_REPLAY_DIR` 时在常规 CTest 中自动跳过。字段、场景与验收口径见 [docs/aim_latency_baseline.md](docs/aim_latency_baseline.md)，识别链路事实与改造边界见 [docs/aim_chain_audit.md](docs/aim_chain_audit.md)。

角度补救复用同帧`DebugArmors`，补救尝试也计入分类/过滤候选及逐候选记录；`foreground_components`仍为原分割连通域数，补救联合候选可能使候选记录数超过该数，不能直接解释为识别率。

三轨诊断沿用同一套字段：任一轨输出测量时整体选择状态为SELECTED，预测参与/身份保留/续接布尔值表示任一轨是否满足，age为保留轨迹中的最大观测龄；有效候选数按候选统计，不会乘以轨迹数。因此某条轨漏检时，应结合输出数量和同帧候选判断，不能仅凭整体SELECTED认定三个板都识别成功。

计数包含所有前景候选，不能直接当作目标漏检率。上限1.88只放宽了俯仰方向的几何过滤，没有新增透视恢复、模型训练或推理次数。需要完整图像和TF快照时使用原命令：

```bash
python3 scripts/diagnose_detection.py --seconds 12
```

需要留下实际漏检输入时，先让数字正对相机识别一次，再缓慢上下倾斜到漏检位置：

```bash
python3 scripts/diagnose_detection.py --seconds 12 --failure-samples 8
```

这会额外保存最多8张失败阶段原图及同一时间戳、同一光学frame的候选统计，每阶段最多2张；先观察到有效数字，随后仅保留1秒内位置和面积仍接近该目标的失败候选。无前景的黑图和正常输出帧不占名额。`summary.json` 的 `failure_samples` 给出图片、阶段及配对数据。它只在手动诊断时解码并保留少量图像，不改变检测节点；不能与 `--counters-only` 同用。失败阶段可能由背景候选引起，仍需看图确认目标，不能直接把样本当作训练标签。

让数字3清晰留在画面内，结果保存在 `log/detection_时间/`。先看原图、内参、图像尺寸和TF，再看数字候选、通过分类的数量以及最终位姿数量。当前默认轮廓路线有框但无位姿时，检查几何编号、轮廓四点完整性、标定和3px重投影门限。新版报告把二维确认、关联拒绝和歧义分开，并记录短时续接次数；兼容旧消息时才保留 `temporal_confirmation_or_association` 这一合并名称。按时间戳配对后，PnP已有位姿但后端未接受的帧会单列，避免把不同帧拼成一个失败。模板配准及旧tracking分支仅在对应开关开启后参与。分类成功不代表二维关联、PnP或三维测量更新已经通过。

| 现象 | 先检查什么 |
| --- | --- |
| 找不到 ros2 或包 | 是否在当前终端加载环境，是否编译对应包 |
| 相机枚举为 0 | USB、权限、设备占用；不要重复开启相机 |
| 原图没有更新 | 相机终端是否仍运行、图像话题、DDS 域与 QoS |
| 原图正常，结果图没有 | 检测器、debug、CameraInfo、`odom → camera_optical_frame` |
| 有结果图，但没有框 | 数字前景模式、曝光、digit.value_min、digit.saturation_max、分类置信度 |
| 候选可见但无有效四角/位姿 | 先区分分类/轮廓过滤、当前selection确认/关联、PnP输出；再检查几何编号、标定和3px重投影误差 |
| 快速移动时框消失 | 看同帧诊断是否停在分类、轮廓过滤或 `temporal_confirmation_or_association`；检查selection运动开关、时间戳和漏检间隔，不只降低分类置信度 |
| 只显示预测，armors为空 | 当前多轨选择器不画预测框；若手动启用二维关联，检查丢失或歧义，预测不能补作当前位姿 |
| 导航只有地图、没有位姿 | 雷达/IMU、终端 A 安装 TF、LIO 与定位初始化 |
| 有导航速度但底盘不动 | 终端 C 是否启用 chassis、串口/固件及话题接口 |

相机参数在 `JF_vision/rm_bringup/config/node_params/camera_driver_params.yaml`；检测参数在同目录 `armor_detector_params.yaml`；内参在 `JF_vision/rm_bringup/config/camera_info.yaml`。驱动启动时应用 `image_width: 1440`、`image_height: 1080` 的全幅取流，偏移固定为0，拒绝其他尺寸；`frame_rate: 0.0` 解除相机60FPS限制。可用 `ros2 param get /camera_driver roi_offset_x`、`roi_offset_y`、`frame_rate_limit_enabled`、`device_resulting_fps` 查看设备设置，其中device_resulting_fps是设备报告的能力值，不是实际预览FPS。更换镜头、分辨率或安装位置后应重新核对标定。

ROS 日志默认在 `log/ros`，FYT 日志在 `log/fyt`，软件验收在 `log/verification`。自动检查通过与真实相机精度、下位机动作和场地导航联调是不同的验证范围，具体记录见 CHANGELOG。
