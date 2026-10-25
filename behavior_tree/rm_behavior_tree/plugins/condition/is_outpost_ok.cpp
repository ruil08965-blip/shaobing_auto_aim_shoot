#include "rm_behavior_tree/plugins/condition/is_outpost_ok.hpp"

#include <iostream>

namespace rm_behavior_tree
{

IsOutpostOKAction::IsOutpostOKAction(const std::string & name, const BT::NodeConfig & config)
: BT::SimpleConditionNode(name, std::bind(&IsOutpostOKAction::checkRobotStatus, this), config)
{
}

BT::NodeStatus IsOutpostOKAction::checkRobotStatus()
{
  int hp_threshold = 0;
  int outpost_hp = 0;
  
  // 1. 获取所有输入并检查有效性（修复空值访问风险）
  auto all_robot_hp_msg_opt = getInput<roborts_msgs::msg::GameRobotHP>("all_robot_hp");
  auto robot_status_msg_opt = getInput<roborts_msgs::msg::RobotStatus>("robot_status");
  auto hp_threshold_opt = getInput<int>("hp_threshold");

  // 2. 检查输入是否缺失，补充错误提示
  if (!all_robot_hp_msg_opt) {
    std::cerr << "Missing required input [all_robot_hp]: " << all_robot_hp_msg_opt.error() << '\n';
    return BT::NodeStatus::FAILURE;
  }
  if (!robot_status_msg_opt) {
    std::cerr << "Missing required input [robot_status]: " << robot_status_msg_opt.error() << '\n';
    return BT::NodeStatus::FAILURE;
  }
  if (!hp_threshold_opt) {
    std::cerr << "Missing required input [hp_threshold], use default 0" << '\n';
    hp_threshold = 0; // 给默认值，避免未初始化
  } else {
    hp_threshold = hp_threshold_opt.value();
  }

  // 3. 解包输入（用 . 访问，避免 -> 空指针风险）
  const auto& all_robot_hp_msg = all_robot_hp_msg_opt.value();
  const auto& robot_status_msg = robot_status_msg_opt.value();

  // 4. 替换字段名：用 ally_outpost_hp 替代 red/blue_outpost_hp
  // 原逻辑按 robot_id < 100 区分，但msg中无红/蓝字段，统一用友方前哨站血量
  outpost_hp = (robot_status_msg.robot_id < 100) 
               ? all_robot_hp_msg.ally_outpost_hp  // 替换 red_outpost_hp
               : all_robot_hp_msg.ally_outpost_hp; // 替换 blue_outpost_hp

  // 5. 保留原有打印逻辑，方便调试
  std::cout << "outpost_hp (ally): " << outpost_hp << ", hp_threshold: " << hp_threshold << '\n';

  // 6. 保留原业务逻辑：血量低于阈值返回FAILURE，否则SUCCESS
  return (outpost_hp < hp_threshold) ? BT::NodeStatus::FAILURE : BT::NodeStatus::SUCCESS;
}

}  // namespace rm_behavior_tree

#include "behaviortree_cpp/bt_factory.h"
BT_REGISTER_NODES(factory)
{
  factory.registerNodeType<rm_behavior_tree::IsOutpostOKAction>("IsOutpostOK");
}