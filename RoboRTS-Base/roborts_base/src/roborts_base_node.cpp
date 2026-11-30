/****************************************************************************
 *  Copyright (C) 2021 RoboMaster.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of 
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program. If not, see <http://www.gnu.org/licenses/>.
 ***************************************************************************/

#include "roborts_sdk.h"
#include "config.h"
#include "module.h"
#include "utils/factory.h"
#include "chassis.h"
#include "gimbal.h"
#include "referee_system.h"
#include "rclcpp/rclcpp.hpp"

int main(int argc, char **argv)
{
  GLogWrapper glog_wrapper(argv[0]);
  rclcpp::init(argc, argv);
  auto node = rclcpp::Node::make_shared("roborts_base");
  const auto serial_port = node->declare_parameter<std::string>("serial_port", "/dev/ttyACM0");
  const auto baud_rate = node->declare_parameter<int>("baud_rate", 115200);
  const auto module_names = node->declare_parameter<std::vector<std::string>>(
    "load_module", std::vector<std::string>{"gimbal"});

  for (const auto &name : module_names) {
    if (name != "gimbal" && name != "chassis" && name != "referee_system") {
      RCLCPP_ERROR(node->get_logger(), "Unknown module: %s", name.c_str());
      rclcpp::shutdown();
      return 1;
    }
  }
  RCLCPP_INFO(node->get_logger(), "Opening %s at %d baud", serial_port.c_str(),
              static_cast<int>(baud_rate));
  auto handle = std::make_shared<roborts_sdk::Handle>(serial_port, baud_rate);
  if (!handle->Init()) {
    rclcpp::shutdown();
    return 1;
  }

  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(node);
  std::vector<std::shared_ptr<roborts_base::Module>> modules;
  for (const auto &name : module_names) {
    std::shared_ptr<roborts_base::Module> module;
    if (name == "gimbal") {
      module = std::make_shared<roborts_base::Gimbal>(handle);
    } else if (name == "chassis") {
      module = std::make_shared<roborts_base::Chassis>(handle);
    } else {
      module = std::make_shared<roborts_base::RefereeSystem>(handle);
    }
    executor.add_node(module);
    modules.push_back(module);
    RCLCPP_INFO(node->get_logger(), "Loaded module: %s", name.c_str());
  }

  rclcpp::Rate loop_rate(1000);
  while (rclcpp::ok()) {
    handle->Spin();
    executor.spin_some();
    loop_rate.sleep();
  }
  rclcpp::shutdown();
  return 0;
}
