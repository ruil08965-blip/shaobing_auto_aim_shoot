#[cfg(feature = "serde")]
use serde::{Deserialize, Serialize};



// Corresponds to rm_decision_interfaces__msg__AllRobotHP
/// v2026.1.2.0 0x0003 机器人血量数据
/// 严格匹配2026官方RoboMaster协议

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct AllRobotHP {
    /// 己方1号英雄
    pub ally_1_robot_hp: u16,

    /// 己方2号工程
    pub ally_2_robot_hp: u16,

    /// 己方3号步兵
    pub ally_3_robot_hp: u16,

    /// 己方4号步兵
    pub ally_4_robot_hp: u16,

    /// 保留位
    pub reserved: u16,

    /// 己方7号哨兵
    pub ally_7_robot_hp: u16,

    /// 己方前哨站
    pub ally_outpost_hp: u16,

    /// 己方基地
    pub ally_base_hp: u16,

}



impl Default for AllRobotHP {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::AllRobotHP::default())
  }
}

impl rosidl_runtime_rs::Message for AllRobotHP {
  type RmwMsg = super::msg::rmw::AllRobotHP;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        ally_1_robot_hp: msg.ally_1_robot_hp,
        ally_2_robot_hp: msg.ally_2_robot_hp,
        ally_3_robot_hp: msg.ally_3_robot_hp,
        ally_4_robot_hp: msg.ally_4_robot_hp,
        reserved: msg.reserved,
        ally_7_robot_hp: msg.ally_7_robot_hp,
        ally_outpost_hp: msg.ally_outpost_hp,
        ally_base_hp: msg.ally_base_hp,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      ally_1_robot_hp: msg.ally_1_robot_hp,
      ally_2_robot_hp: msg.ally_2_robot_hp,
      ally_3_robot_hp: msg.ally_3_robot_hp,
      ally_4_robot_hp: msg.ally_4_robot_hp,
      reserved: msg.reserved,
      ally_7_robot_hp: msg.ally_7_robot_hp,
      ally_outpost_hp: msg.ally_outpost_hp,
      ally_base_hp: msg.ally_base_hp,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      ally_1_robot_hp: msg.ally_1_robot_hp,
      ally_2_robot_hp: msg.ally_2_robot_hp,
      ally_3_robot_hp: msg.ally_3_robot_hp,
      ally_4_robot_hp: msg.ally_4_robot_hp,
      reserved: msg.reserved,
      ally_7_robot_hp: msg.ally_7_robot_hp,
      ally_outpost_hp: msg.ally_outpost_hp,
      ally_base_hp: msg.ally_base_hp,
    }
  }
}


// Corresponds to rm_decision_interfaces__msg__RobotStatus
/// v1.6.1 0x0201 机器人性能体系数据

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct RobotStatus {
    /// 机器人ID （1~7->红，101~107->蓝
    pub robot_id: u8,

    /// 血量
    pub current_hp: u16,

    /// v1.6.1 0x0202 实时功率热量数据
    /// 枪口热量
    pub shooter_heat: u16,

    /// 经下位机处理后的数据
    /// 队伍颜色 0->红 1->蓝
    pub team_color: bool,

    /// 是否受到攻击 0->未受到攻击 1->受到攻击
    pub is_attacked: bool,

}



impl Default for RobotStatus {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::RobotStatus::default())
  }
}

impl rosidl_runtime_rs::Message for RobotStatus {
  type RmwMsg = super::msg::rmw::RobotStatus;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        robot_id: msg.robot_id,
        current_hp: msg.current_hp,
        shooter_heat: msg.shooter_heat,
        team_color: msg.team_color,
        is_attacked: msg.is_attacked,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      robot_id: msg.robot_id,
      current_hp: msg.current_hp,
      shooter_heat: msg.shooter_heat,
      team_color: msg.team_color,
      is_attacked: msg.is_attacked,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      robot_id: msg.robot_id,
      current_hp: msg.current_hp,
      shooter_heat: msg.shooter_heat,
      team_color: msg.team_color,
      is_attacked: msg.is_attacked,
    }
  }
}


// Corresponds to rm_decision_interfaces__msg__FriendLocation
/// 仅 RMUC 使用
/// v1.6.1 0x020B 地面机器人位置数据

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct FriendLocation {

    // This member is not documented.
    #[allow(missing_docs)]
    pub hero_x: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub hero_y: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub engineer_x: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub engineer_y: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub standard_3_x: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub standard_3_y: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub standard_4_x: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub standard_4_y: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub standard_5_x: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub standard_5_y: f64,

}



impl Default for FriendLocation {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::FriendLocation::default())
  }
}

impl rosidl_runtime_rs::Message for FriendLocation {
  type RmwMsg = super::msg::rmw::FriendLocation;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        hero_x: msg.hero_x,
        hero_y: msg.hero_y,
        engineer_x: msg.engineer_x,
        engineer_y: msg.engineer_y,
        standard_3_x: msg.standard_3_x,
        standard_3_y: msg.standard_3_y,
        standard_4_x: msg.standard_4_x,
        standard_4_y: msg.standard_4_y,
        standard_5_x: msg.standard_5_x,
        standard_5_y: msg.standard_5_y,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      hero_x: msg.hero_x,
      hero_y: msg.hero_y,
      engineer_x: msg.engineer_x,
      engineer_y: msg.engineer_y,
      standard_3_x: msg.standard_3_x,
      standard_3_y: msg.standard_3_y,
      standard_4_x: msg.standard_4_x,
      standard_4_y: msg.standard_4_y,
      standard_5_x: msg.standard_5_x,
      standard_5_y: msg.standard_5_y,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      hero_x: msg.hero_x,
      hero_y: msg.hero_y,
      engineer_x: msg.engineer_x,
      engineer_y: msg.engineer_y,
      standard_3_x: msg.standard_3_x,
      standard_3_y: msg.standard_3_y,
      standard_4_x: msg.standard_4_x,
      standard_4_y: msg.standard_4_y,
      standard_5_x: msg.standard_5_x,
      standard_5_y: msg.standard_5_y,
    }
  }
}


// Corresponds to rm_decision_interfaces__msg__GameStatus
/// v1.6.1 0x0001 比赛状态数据

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct GameStatus {
    /// 当前比赛阶段
    pub game_progress: u8,

    /// 当前阶段剩余时间
    pub stage_remain_time: u16,

}



impl Default for GameStatus {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::GameStatus::default())
  }
}

impl rosidl_runtime_rs::Message for GameStatus {
  type RmwMsg = super::msg::rmw::GameStatus;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        game_progress: msg.game_progress,
        stage_remain_time: msg.stage_remain_time,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      game_progress: msg.game_progress,
      stage_remain_time: msg.stage_remain_time,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      game_progress: msg.game_progress,
      stage_remain_time: msg.stage_remain_time,
    }
  }
}


// Corresponds to rm_decision_interfaces__msg__RFID
/// v1.6.1 0x0209 机器人RFID状态（此处仅保留我方哨兵巡逻区）
/// 仅用于 RMUC

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct RFID {

    // This member is not documented.
    #[allow(missing_docs)]
    pub rfid_patrol_status: bool,

}



impl Default for RFID {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::RFID::default())
  }
}

impl rosidl_runtime_rs::Message for RFID {
  type RmwMsg = super::msg::rmw::RFID;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        rfid_patrol_status: msg.rfid_patrol_status,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      rfid_patrol_status: msg.rfid_patrol_status,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      rfid_patrol_status: msg.rfid_patrol_status,
    }
  }
}


// Corresponds to rm_decision_interfaces__msg__RobotControl
/// 机器人控制命令（云台，底盘）

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct RobotControl {
    /// 是否停止云台扫描 0->扫描状态 1->停止扫描
    pub stop_gimbal_scan: bool,

    /// 底盘小陀螺旋转速度 (rad/s)
    pub chassis_spin_vel: f32,


    // This member is not documented.
    #[allow(missing_docs)]
    pub mode: i8,

}



impl Default for RobotControl {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::RobotControl::default())
  }
}

impl rosidl_runtime_rs::Message for RobotControl {
  type RmwMsg = super::msg::rmw::RobotControl;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        stop_gimbal_scan: msg.stop_gimbal_scan,
        chassis_spin_vel: msg.chassis_spin_vel,
        mode: msg.mode,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      stop_gimbal_scan: msg.stop_gimbal_scan,
      chassis_spin_vel: msg.chassis_spin_vel,
      mode: msg.mode,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      stop_gimbal_scan: msg.stop_gimbal_scan,
      chassis_spin_vel: msg.chassis_spin_vel,
      mode: msg.mode,
    }
  }
}


// Corresponds to rm_decision_interfaces__msg__DecisionNum

// This struct is not documented.
#[allow(missing_docs)]

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct DecisionNum {
    /// 拨杆选择决策模式
    pub decision_num: u8,

}



impl Default for DecisionNum {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::DecisionNum::default())
  }
}

impl rosidl_runtime_rs::Message for DecisionNum {
  type RmwMsg = super::msg::rmw::DecisionNum;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        decision_num: msg.decision_num,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      decision_num: msg.decision_num,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      decision_num: msg.decision_num,
    }
  }
}


