#include "rm_behavior_tree/plugins/condition/is_friend_ok.hpp"

namespace rm_behavior_tree
{

IsFriendOKAction::IsFriendOKAction(const std::string & name, const BT::NodeConfig & config)
: BT::SimpleConditionNode(name, std::bind(&IsFriendOKAction::checkFriendStatus, this), config)
{
}

BT::NodeStatus IsFriendOKAction::checkFriendStatus()
{
  int friend_average_hp = 0;
  int enemy_average_hp = 0; // 注意：你的msg中暂无enemy/red/blue开头的敌方字段，如需计算需补充
  auto msg_opt = getInput<roborts_msgs::msg::GameRobotHP>("message");
  auto friend_color_opt = getInput<std::string>("friend_color");

  // 1. 检查msg输入是否有效（修复原代码空值访问风险）
  if (!msg_opt) {
    std::cerr << "Missing required input [message]: " << msg_opt.error() << '\n';
    return BT::NodeStatus::FAILURE;
  }
  const auto& msg = msg_opt.value(); // 解包避免多次访问opt

  // 2. 检查friend_color输入是否有效（修复原代码空指针问题）
  if (!friend_color_opt) {
    std::cerr << "Missing required input [friend_color]: " << friend_color_opt.error() << '\n';
    return BT::NodeStatus::FAILURE;
  }
  const std::string& friend_color = friend_color_opt.value();

  // 3. 校验颜色合法性
  if (friend_color != "red" && friend_color != "blue") {
    std::cerr << "Unknown color: " << friend_color << " (only support 'red' or 'blue')\n";
    return BT::NodeStatus::FAILURE;
  }

  // 4. 按颜色计算友方平均血量（适配msg中ally开头的字段）
  // 由于3V3中无法较早确定对手上场机器人编号，故此处均设为 1（英雄）, 3（步兵）, 4（步兵）, 7（哨兵）
  // clang-format off
  if (friend_color == "red" || friend_color == "blue") {
    // 无论红/蓝方，友方血量均取msg中的ally字段（如需区分敌方需补充msg的enemy字段）
    friend_average_hp = (msg.ally_1_robot_hp + msg.ally_3_robot_hp + msg.ally_4_robot_hp + msg.ally_7_robot_hp) / 4;
    // 【重要】你的msg中暂无敌方字段，此处先设为0（如需计算敌方血量，需在msg中补充enemy_1_robot_hp等字段）
    enemy_average_hp = 0; 
  }
  // clang-format on

  // 5. 血量对比逻辑（保留原有逻辑）
  if (friend_average_hp > enemy_average_hp) {
    // std::cout << "我方血量优势" << '\n';
    return BT::NodeStatus::SUCCESS;
  } else {
    // std::cout << "我方血量劣势" << '\n';
    return BT::NodeStatus::FAILURE;
  }
}

}  // namespace rm_behavior_tree

#include "behaviortree_cpp/bt_factory.h"
BT_REGISTER_NODES(factory)
{
  factory.registerNodeType<rm_behavior_tree::IsFriendOKAction>("IsFriendOK");
}