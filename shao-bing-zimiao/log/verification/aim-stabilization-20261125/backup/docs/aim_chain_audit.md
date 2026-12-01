# CV + LeNet 链路审计

2026-11-25。依据 v3 任务书核对回退后的工作树。流程图用于对照模块，执行顺序和坐标来源以源码为准。

## 四点物理对应

- **检测四点来自数字轮廓。** `Detector::detect` 对前景做连通域和轮廓提取，使用 `cv::minAreaRect` 的顶点作为 `Armor::corners`，坐标保留在原图。批量 LeNet 分类在 PnP 之前完成。分类结果决定数字编号与四点的循环起始位置。配置关闭了可选的模板配准。见 [轮廓生成](/home/z/桌面/shaobing/shao-bing-zimiao/JF_vision/rm_auto_aim/armor_detector/src/armor_detector.cpp:221)、[分类与点序](/home/z/桌面/shaobing/shao-bing-zimiao/JF_vision/rm_auto_aim/armor_detector/src/number_classifier.cpp:220)。
- **三维模型定义板内字形包络。** `TargetGeometry::objectPoints` 以板中心为坐标原点，按字形尺寸和留白给出四个固定三维点。PnP 直接接收 `armor.landmarks()`，也就是当前数字轮廓的外接矩形四角。在斜视下，固定四点的投影可以是梯形，`minAreaRect` 的结果仍是矩形。即使点序正确，也无法保证每个图像点持续对应同一个三维点。见 [三维点定义](/home/z/桌面/shaobing/shao-bing-zimiao/JF_vision/rm_auto_aim/armor_detector/include/armor_detector/target_geometry.hpp:43)、[PnP 输入](/home/z/桌面/shaobing/shao-bing-zimiao/JF_vision/rm_auto_aim/armor_detector/src/armor_pose_estimator.cpp:234)。
- **预览框可能使用第二组坐标。** `drawPreviewResults` 先将原图四点映射到预览画布，再对符合条件的局部轮廓沿上下左右四个邻接方向找灰度边界，拟合仅供绘制的四点。位姿在预览任务提交前已计算并发布。现有录屏无法区分显示重拟合和原始观测各自引入的波动。见 [预览四方向寻边](/home/z/桌面/shaobing/shao-bing-zimiao/JF_vision/rm_auto_aim/armor_detector/include/armor_detector/preview_overlay.hpp:97)、[解算与预览的分支](/home/z/桌面/shaobing/shao-bing-zimiao/JF_vision/rm_auto_aim/armor_detector/src/armor_detector_node.cpp:289)。

离线反例使用一组上下边为 80 和 124 像素的无噪声梯形，`minAreaRect` 输出上下边均为 124 像素的矩形，说明固定点投影与外接矩形可以在完全没有像素抖动时就出现偏差。在仓库的 7 号二值掩膜上，最远的外接矩形角到最近前景约 124 像素。这是该掩膜上的虚拟角示例。两项数据都用于检验四点的定义，实物定位误差仍需独立标注才能量化。见 [7 号掩膜](/home/z/桌面/shaobing/shao-bing-zimiao/JF_vision/rm_auto_aim/armor_detector/docs/led_7_mask.png)。

## 位姿、跟踪和串口

| 层级 | 源码证据与结论 |
| --- | --- |
| PnP | 现有逻辑检查点的有限性、凸性与退化、候选位姿的深度和重投影残差；符合条件时参考历史取舍多解。重投影使用同一组拟合四点，无法独立证实物理对应。见 [位姿估计](/home/z/桌面/shaobing/shao-bing-zimiao/JF_vision/rm_auto_aim/armor_detector/src/armor_pose_estimator.cpp:245)。 |
| 跟踪 | 二维选择器输出被选中的当前观测。三维 EKF 使用转换到跟踪坐标系的位姿，已有位置和航向差判定、短时丢失及超时重建。普通更新以固定门限判断，未发现按协方差归一化的创新门控。另有跳变处理会直接写入估计状态，因此普通观测未匹配时仍可能改写状态。该分支是否在录屏中触发没有同步数据可证实。见 [二维输出](/home/z/桌面/shaobing/shao-bing-zimiao/JF_vision/rm_auto_aim/armor_detector/src/single_target_selector.cpp:363)、[三维状态更新](/home/z/桌面/shaobing/shao-bing-zimiao/JF_vision/rm_auto_aim/armor_solver/src/armor_tracker.cpp:171)。 |
| 云台 | 审计核实上位机有命令发送与姿态反馈入口。在当前仓库未找到 STM32 固件工程，也没有实收命令和电机反馈的同步记录，因此无法判定下位机 PID 表现或实际转动的故障起点。见 [上位机反馈入口](/home/z/桌面/shaobing/shao-bing-zimiao/RoboRTS-Base/roborts_base/src/gimbal.cpp:155)。 |
| 时序 | 相机驱动在取帧和像素转换后用主机时钟填图像时间戳。检测器的 `result_age` 由该时间戳和检测结果发布时刻计算。该指标的覆盖区间为主机赋戳至检测发布，曝光、发送和下位机响应时间需要独立证据。见 [相机赋戳](/home/z/桌面/shaobing/shao-bing-zimiao/JF_vision/ros2_hik_camera/src/hik_camera_node.cpp:143)、[检测结果年龄](/home/z/桌面/shaobing/shao-bing-zimiao/JF_vision/rm_auto_aim/armor_detector/src/armor_detector_node.cpp:305)。 |

## 本轮验证与验收状态

- 使用既有构建产物运行 8 个离线分类用例，包含红蓝数字 1、3、7，8 个通过。现有 `test_digit_geometry` 和 `test_preview_image` 分别通过 3 个和 10 个用例。合计 21 个通过。
- 上次采样的 98 张连续图像是黑场。同期 427 条诊断中，成功分类、最终选中和位姿输出计数均为 0。该样本无法建立带目标的静态抖动或动态延迟基线。
- 检查点清单里的 13 个文件与加入在线透视前的快照一致，3 个透视专用文件仍缺席。本轮提交物只包含这份审计报告，复用已有测试二进制。
- G1、G2、L0 的实机验收均未完成。静态及动态抖动、异常观测更新统计、真实指令与反馈、P50/P95/P99 和端到端延迟均无本轮 A/B 数据，无法判定 1 ms 预算。

## 录像抽帧复核

人工复核了在线透视改动后提交的录像拼图。在 0–15.49 秒的 15 张可判读抽帧中，蓝色 7 都可辨认，5 张在数字周围看不到绿框，另外 10 张有框。末张 16.60 秒拍摄方向已离开显示器，排除。

| 绿框不可见的抽帧时间（秒） | 2.21 | 7.75 | 9.96 | 14.39 | 15.49 |
| --- | ---: | ---: | ---: | ---: | ---: |

这些时间来自录像播放位置。拼图约每 1.11 秒抽一帧，因此 5/15 是抽样计数，无法进一步得到原视频的丢框次数、持续时长或检测丢帧率。画面里能读出数字，也不足以确认分类器当帧收到或接受了该观测。

原先报告角点抖动的约 20.50 秒录像与本次掉框拼图来自不同录制，两者缺少同场景与逐帧数据，无法作为回退前后的 A/B 证据。后一次录像的微信临时文件已不可读，本次依据保留的拼图复核。见[原先录像](/home/z/桌面/1e8f49c54d4a3f68b424026d3bb3e787.mp4)和[掉框抽帧拼图](/home/z/Documents/Codex/2026-11-11/new-chat/work/online-quad-regression-20261124/overview.jpg)。

## 早期录像对照

复核了 20.50 秒的早期录像。蓝色数字在 5.80–6.30 秒和 12.70–13.20 秒两个区间内明显变窄。每段按 0.10 秒间隔检查了 6 帧，12 张画面均未显示绿框。5.00、7.00、12.00 和 14.00 秒的抽帧可见绿框。后续录像另有字形清晰时绿框消失的画面，参见上一节。两段录像均为拍摄显示器所得，现有证据不足以逐帧还原检测输入或测量原始四点的抖动。见[早期录像全景抽帧](/home/z/Documents/Codex/2026-11-11/new-chat/work/preview-recording-review/baseline-contact-sheet.jpg)和[侧视片段放大](/home/z/Documents/Codex/2026-11-11/new-chat/work/preview-recording-review/edge-on-contact-sheet.jpg)。

若评价目标仅为二维字形包络的稳定性，四个角可按图像中的包络定义评估。固定物理点的对应关系只在需要解释或验证三维位姿时构成独立约束。
