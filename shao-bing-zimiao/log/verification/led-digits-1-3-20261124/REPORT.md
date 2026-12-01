# 2026-11-24 红蓝LED数字1、3联合识别

## 尺寸和代码

- 两类板均160×160mm。3保持左右留白38/50mm、上下各8mm，字形72×144mm，中心偏左6mm。
- 1使用左右留白37.9/70mm、上下各8mm，字形52.1×144mm，中心偏左16.05mm。板中心为发布的物体原点，不能重复补偿偏移。
- 1的BL/TL/TR/BR物点为(0,.0421,-.072)、(0,.0421,.072)、(0,-.010,.072)、(0,-.010,-.072)m。3物点保持不变。
- 默认白名单和PnP编号改为1、3。`geometry`公共字段保持3，`geometry.digit_1`独立配置1；PnP、正深度检查、重投影、不确定度和可选BA按编号共用同一模型。同一帧混合1/3和交替输入有独立投影回归覆盖。
- 1比3窄，单独使用`digit.min_number_1_aspect_ratio=.145`；3原下限.20和共同上限1.88不变。该筛选不会保证任意斜视角度都能识别。
- 保留28×28输入、6/16卷积、120/84/9全连接及9标签顺序；相机K/D、TF、四点采样/编号、同帧推理、关联和后端控制代码未修改。

## 样本和训练

用户先提供红、蓝1各一张，又补充10张，原图都归档至任务photos目录。补充图01/03/04/09用于训练，02/05为同组红色俯仰检查；06/10因明显泛光不训练，07/08因提取出的头部笔画不完整仅作整图评估。最初红1用于训练、蓝1用于检查。未使用此前排除的3的泛光照片。

最终3为7训练/5检查字形，1为5训练/3检查字形；背景训练76块，另检查1张留出照片中的17个背景块。每类正样本各增强2400次，结合其他数字、背景、截断笔画和错误朝向，总计10200个训练输入，700步，seed=20261124。所有同一照片的增强均留在原划分，邻近视角按组划分。样本仍来自同场景手机拍摄，不能当作独立比赛准确率。

训练脚本用`labels.json`逐掩膜标注，修正旧脚本把所有实拍正样本标成3的问题。基于修改前LED模型微调，保留原始lenet.onnx。模型、来源哈希及分类结果分别见model/led_training_report.json、model/led_training/sources.json、model/led_training/labels.json。

精确复现本轮训练（隔离环境，不要source到ROS终端）：

```bash
cd /home/z/桌面/shaobing/shao-bing-zimiao
/home/z/.cache/shaobing/led-training-venv/bin/python scripts/train_led_lenet.py --base-model /home/z/Documents/Codex/2026-11-11/new-chat/work/led-digits-1-3-20261124/before-lenet-led.onnx --output /home/z/Documents/Codex/2026-11-11/new-chat/work/led-digits-1-3-20261124/lenet_led_candidate.onnx --report /home/z/Documents/Codex/2026-11-11/new-chat/work/led-digits-1-3-20261124/training-candidate-report.json
```

## 已完成检查

- 8/8检查字形达到0.75门限、类别正确、四朝向竞争后仍选择正向。1的最低检查置信度约0.805，不能当作实机召回率。
- 1张留出照片中的17个背景块各四朝向，未被模型误接收为1或3；原LED基线同样为0/17。这里是同一张照片的裁剪数，不是17个独立场景。
- ONNX/OpenCV与PyTorch在1/4/8/12/16批量的最大误差不超过1.31e-7。
- 检测包14项CTest通过，含164个GTest；解算包6项CTest通过，含12个GTest。隔离训练环境2项Python数据标注回归通过。
- 新增1的12张整图经实际C++ Detector检查，10张在对应颜色模式输出完整1；补充08仍因头部断笔/分类失败漏检，补充10为已排除的严重俯仰泛光图，仍漏检。12次相反颜色检查均无输出。此结果包含训练照片，不是独立测试准确率。
- 原4张3整图保留预期5个完整3输出，没有额外1输出。照片检查保持原框测量，不用手机照片验证海康标定下的真实距离。
- 独立DDS域、camera=false、virtual_serial=true，分别检查数字1和3：均有Armors、对应target_id、tracking=true及720p预览；没有打开相机或真实串口，测试进程已结束。

## 未通过的附加旧检查

`scripts/check_pose_orientation.py`原样运行未通过，旧白色照片与当前LED的72×144mm尺寸混用，首阶段没有位姿。任务内显式恢复旧白色字形62.5×102mm的实验恢复了首阶段位姿、debug切换、参数拒绝和图像尺寸检查，但后续精确时间戳收发阶段有39次best-effort响应超时，脚本仍未整体通过。该附加旧脚本未计入上述通过项，未为它改变LED生产尺寸或削弱新模型检查。日志为pose-ros-check.log、pose-explicit-check.log。

## 局限和生效

全景背景误检、实机测距、快速运动和相机到显示的端到端延迟未作本轮验收。强斜视和断笔仍可漏检；分类检查与合成投影回归不能替代实物PnP精度验证。新代码和模型需关闭旧实例后按原命令重启加载。

修改前备份：/home/z/Documents/Codex/2026-11-11/new-chat/work/led-digits-1-3-20261124/before-digit-1.tar.gz；修改前LED模型：同目录before-lenet-led.onnx。

部署模型SHA256：ae326885edc8fc8f62f8e17ccd40cf23574445a973aabe3091656c25f1d5cfe1

独立复核覆盖证据措辞，已澄清17个背景裁剪来自同一张留出照片；几何、分类和集成由上述自动化检查及作者复核覆盖，本轮未获得独立技术审查结论。
