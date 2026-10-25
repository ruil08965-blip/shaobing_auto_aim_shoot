#include "rm_behavior_tree/plugins/condition/is_status_ok.hpp"

#include <iostream>

namespace rm_behavior_tree
{

IsStatusOKAction::IsStatusOKAction(const std::string & name, const BT::NodeConfig & config)
: BT::SimpleConditionNode(name, std::bind(&IsStatusOKAction::checkRobotStatus, this), config)
{
}

BT::NodeStatus IsStatusOKAction::checkRobotStatus()
{
  // 1. 给阈值默认值，避免未初始化的随机值（匹配哨兵热量上限260）
  int hp_threshold = 100;
  int heat_threshold = 240;
  
  // 2. 获取所有输入
  auto msg = getInput<roborts_msgs::msg::RobotStatus>("message_1");
  auto msg_1 = getInput<roborts_msgs::msg::RobotHeat>("message_2");
  
  // 3. 检查并覆盖阈值（只有成功获取到才用行为树传的值，否则用默认值）
  auto hp_res = getInput("hp_threshold", hp_threshold);
  auto heat_res = getInput("heat_threshold", heat_threshold);

  // 4. 检查核心数据是否缺失
  if (!msg) {
    std::cerr << "【IsStatusOK】缺少 robot_status 数据" << '\n';
    return BT::NodeStatus::FAILURE;
  }
  if (!msg_1) {
    std::cerr << "【IsStatusOK】缺少 robot_heat 数据" << '\n';
    return BT::NodeStatus::FAILURE;
  }

  // 5. 打印完整调试信息，100%透明看到判断逻辑（已更新为新协议字段）
  std::cerr << "【IsStatusOK 调试】当前血量: " << msg->current_hp 
            << " | 血量阈值: " << hp_threshold
            << " | 当前枪口热量: " << msg_1->shooter_17mm_barrel_heat
            << " | 热量阈值: " << heat_threshold << '\n';

  // 6. 核心判断逻辑
  if (msg->current_hp < hp_threshold || msg_1->shooter_17mm_barrel_heat > heat_threshold) {
    std::cerr << "【IsStatusOK 失败】血量/热量达到预警值，当前血量: " << msg->current_hp << '\n';
    return BT::NodeStatus::FAILURE;
  } else {
    std::cerr << "【IsStatusOK 成功】血量/热量正常，当前血量: " << msg->current_hp << '\n';
    return BT::NodeStatus::SUCCESS;
  }
}

}  // namespace rm_behavior_tree

#include "behaviortree_cpp/bt_factory.h"
BT_REGISTER_NODES(factory)
{
  factory.registerNodeType<rm_behavior_tree::IsStatusOKAction>("IsStatusOK");
}
