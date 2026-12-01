# 无灯条数字四点改造审查
用户要求：使用手测cm数据原值、不要平差；删灯条识别、数字旋转矩形4点试验PnP；更新根目录README.md/read.md/CHANGELOG.md。
当前scope：数字3实测模型，其他类别只2D；默认白色印刷字；4方向ROI分类，不旋转输入图像/内参；右下留白仅审计，左上定位；BA默认关闭未知安装俯仰先验。
板135×125mm，字62.5×102mm，左35.5/右36.1/上13.3/下8mm，板原点中心。严格保留值。
用户已经选择外包围矩形近似，几何不能保留透视梯形是明确记录的试验局限，请不要将这个已知选择当作本轮必须重写为关键点网络的缺陷。
变更diff：migration.diff（相对于本轮开始时快照，非Git HEAD，保留此前所有修改）。
代码：/home/z/桌面/shaobing/shao-bing-zimiao/JF_vision/rm_auto_aim/armor_detector
消息：JF_vision/rm_interfaces；参数：JF_vision/rm_bringup/config/node_params/armor_detector_params.yaml；诊断与集成测试scripts/diagnose_detection.py和check_pose_orientation.py。
证据：geometry-tests.log 3/3，detector-tests.log 6/6，pose-tests.log20/20。新K尺寸及RMS测试先失败再修复，见pose-red.log。ROS初次回放通过，正在运行扩展回放与全仓构建/验收。
重点：测量单位与原点、角点方向、旋转与原相机坐标、有效/无效输入下输出、消息变更消费者、动态参数一致性、文档说法。请只读审查，不修改文件、不派子代理，按Important/Critical/Minor报告明确可复现问题，并列出已核对项目。
