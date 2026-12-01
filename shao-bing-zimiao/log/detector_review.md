# 装甲板识别逻辑核查（2026-10-27）

## 当前空结果最直接的原因

用户确认测试目标为蓝色灯条，但 rm_bringup/config/node_params/armor_detector_params.yaml:5 为 detect_color: 0。
initDetector 将 0 映射为 RED、1 映射为 BLUE；Detector::matchLights 在 armor_detector.cpp:141、145 跳过非目标颜色。
因此蓝色灯条在当前配置下不会进入装甲板配对。应在测试蓝色目标时设为 1 并重启。
本次仅核查，没有修改识别参数或算法。

## 代码问题

1. 在线修改 detect_color 不同步算法状态。
   armor_detector_node.cpp:343-373 的 onSetParameters 对所有更新返回 successful=true，
   但没有处理 detect_color；ROS 参数值变化后 detector_->detect_color 仍保持旧值。
   set_mode 服务会修改算法颜色，但这是另一条路径，不能证明 ros2 param set 有效。
   修复方向：校验取值并更新 detector_->detect_color，或把不支持动态更新的参数声明为只读。

2. 白色/非目标色轮廓可能阻断合法配对。
   armor_detector.cpp:103-107 将颜色差不够的轮廓作为 WHITE 保留进 lights；
   containLight 在 :171-187 不区分颜色，满足几何条件就返回 true。
   人工构造两根有效红灯条时有 1 组配对，在中间加入同尺寸 WHITE 轮廓后变为 0。
   这证明存在误拒绝路径，但尚不能说明用户当前真实画面正好触发这一问题。
   light.min_ratio=0.0001、max_ratio=1.0 的宽松形状范围会增加这类干扰候选。

3. 位姿筛选使用了错误的角度单位，另有绝对值遗漏。
   armor_pose_estimator.cpp:139-140 将以弧度输出的 rpy 与 10*180/pi（约573）比较，
   而 roll 范围约为 [-pi,pi]，该角度保护条件不会按预期触发。
   应按意图比较 abs(roll) 与 10*pi/180。
   同文件 :58-61 中 armor_roll 已转换为角度，但条件 armor_roll<15 未取绝对值，
   导致较大的负滚转角也进入 BA 优化。该项影响位姿可靠性，不能直接解释当前颜色不匹配导致的空结果。

4. debug 关闭后重新打开会重复声明参数。
   armor_detector_node.cpp:109-111 在每次启用 debug 时调用 createDebugPublishers；
   :393-394 每次重复 declare_parameter 相同名称。首次启动 debug=true 后切 false 再 true，
   参数仍存在，重复声明会抛异常；函数标记 noexcept，可能终止识别进程。
   修复方向：参数只声明一次，并让调试发布者创建具有幂等性。

## 验证范围

- 读取了图像预处理、灯条颜色/几何筛选、配对、数字提取分类、PnP/BA 和节点参数路径。
- ONNX 的末层是 Softmax；分类网络 setInput/forward 受互斥锁保护，未把这些误报为问题。
- 使用已经构建的真实 Detector 库和现有模型进行离线验证；测试程序位于 /tmp/shaobing-detector-review。
- 仓库 docs/test.png：红色配置识别6块（sentry、outpost、2、4、3、5），相反颜色配置为0。
- 配对干扰验证：无中间白色轮廓1组，有中间白色轮廓0组。
- 本次读取 /armor_detector 参数时返回 Node not found，未修改或启动真实识别节点，未验证现场蓝色目标画面。
