#include "rm_behavior_tree/plugins/action/sub_all_robot_hp.hpp"
// 补充必要头文件（确保日志和类型正常）
#include <string>

namespace rm_behavior_tree
{

SubAllRobotHPAction::SubAllRobotHPAction(
  const std::string & name, const BT::NodeConfig & conf, const BT::RosNodeParams & params)
: BT::RosTopicSubNode<roborts_msgs::msg::GameRobotHP>(name, conf, params)
{
}

BT::NodeStatus SubAllRobotHPAction::onTick(
  const std::shared_ptr<roborts_msgs::msg::GameRobotHP> & last_msg)
{
  if (last_msg)  // empty if no new message received, since the last tick
  {
    // 核心修改：将 red_1_robot_hp 替换为 ally_1_robot_hp，日志描述同步调整
    RCLCPP_DEBUG(
      logger(), "[%s] new message, ally_1_robot_hp: %s", name().c_str(),
      std::to_string(last_msg->ally_1_robot_hp).c_str());
    setOutput("robot_hp", *last_msg);
  }
  return BT::NodeStatus::SUCCESS;
}

}  // namespace rm_behavior_tree

#include "behaviortree_ros2/plugins.hpp"
// 注册节点插件（原有逻辑不变）
CreateRosNodePlugin(rm_behavior_tree::SubAllRobotHPAction, "SubAllRobotHP");