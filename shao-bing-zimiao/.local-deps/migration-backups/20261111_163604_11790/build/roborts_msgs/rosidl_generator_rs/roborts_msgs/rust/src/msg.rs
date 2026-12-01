#[cfg(feature = "serde")]
use serde::{Deserialize, Serialize};



// Corresponds to roborts_msgs__msg__GimbalAngle
/// gimbal feedback angle data

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct GimbalAngle {

    // This member is not documented.
    #[allow(missing_docs)]
    pub yaw_mode: bool,


    // This member is not documented.
    #[allow(missing_docs)]
    pub pitch_mode: bool,


    // This member is not documented.
    #[allow(missing_docs)]
    pub yaw_angle: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub pitch_angle: f64,

}



impl Default for GimbalAngle {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::GimbalAngle::default())
  }
}

impl rosidl_runtime_rs::Message for GimbalAngle {
  type RmwMsg = super::msg::rmw::GimbalAngle;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        yaw_mode: msg.yaw_mode,
        pitch_mode: msg.pitch_mode,
        yaw_angle: msg.yaw_angle,
        pitch_angle: msg.pitch_angle,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      yaw_mode: msg.yaw_mode,
      pitch_mode: msg.pitch_mode,
      yaw_angle: msg.yaw_angle,
      pitch_angle: msg.pitch_angle,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      yaw_mode: msg.yaw_mode,
      pitch_mode: msg.pitch_mode,
      yaw_angle: msg.yaw_angle,
      pitch_angle: msg.pitch_angle,
    }
  }
}


// Corresponds to roborts_msgs__msg__GimbalCmd

// This struct is not documented.
#[allow(missing_docs)]

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct GimbalCmd {

    // This member is not documented.
    #[allow(missing_docs)]
    pub header: std_msgs::msg::Header,


    // This member is not documented.
    #[allow(missing_docs)]
    pub pitch: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub yaw: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub yaw_diff: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub pitch_diff: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub distance: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub fire_advice: bool,

}



impl Default for GimbalCmd {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::GimbalCmd::default())
  }
}

impl rosidl_runtime_rs::Message for GimbalCmd {
  type RmwMsg = super::msg::rmw::GimbalCmd;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        header: std_msgs::msg::Header::into_rmw_message(std::borrow::Cow::Owned(msg.header)).into_owned(),
        pitch: msg.pitch,
        yaw: msg.yaw,
        yaw_diff: msg.yaw_diff,
        pitch_diff: msg.pitch_diff,
        distance: msg.distance,
        fire_advice: msg.fire_advice,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        header: std_msgs::msg::Header::into_rmw_message(std::borrow::Cow::Borrowed(&msg.header)).into_owned(),
      pitch: msg.pitch,
      yaw: msg.yaw,
      yaw_diff: msg.yaw_diff,
      pitch_diff: msg.pitch_diff,
      distance: msg.distance,
      fire_advice: msg.fire_advice,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      header: std_msgs::msg::Header::from_rmw_message(msg.header),
      pitch: msg.pitch,
      yaw: msg.yaw,
      yaw_diff: msg.yaw_diff,
      pitch_diff: msg.pitch_diff,
      distance: msg.distance,
      fire_advice: msg.fire_advice,
    }
  }
}


// Corresponds to roborts_msgs__msg__Target

// This struct is not documented.
#[allow(missing_docs)]

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct Target {

    // This member is not documented.
    #[allow(missing_docs)]
    pub header: std_msgs::msg::Header,


    // This member is not documented.
    #[allow(missing_docs)]
    pub tracking: bool,


    // This member is not documented.
    #[allow(missing_docs)]
    pub id: std::string::String,


    // This member is not documented.
    #[allow(missing_docs)]
    pub armors_num: i32,


    // This member is not documented.
    #[allow(missing_docs)]
    pub position: geometry_msgs::msg::Point,


    // This member is not documented.
    #[allow(missing_docs)]
    pub velocity: geometry_msgs::msg::Vector3,


    // This member is not documented.
    #[allow(missing_docs)]
    pub yaw: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub v_yaw: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub radius_1: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub radius_2: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub dz: f64,

}



impl Default for Target {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::Target::default())
  }
}

impl rosidl_runtime_rs::Message for Target {
  type RmwMsg = super::msg::rmw::Target;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        header: std_msgs::msg::Header::into_rmw_message(std::borrow::Cow::Owned(msg.header)).into_owned(),
        tracking: msg.tracking,
        id: msg.id.as_str().into(),
        armors_num: msg.armors_num,
        position: geometry_msgs::msg::Point::into_rmw_message(std::borrow::Cow::Owned(msg.position)).into_owned(),
        velocity: geometry_msgs::msg::Vector3::into_rmw_message(std::borrow::Cow::Owned(msg.velocity)).into_owned(),
        yaw: msg.yaw,
        v_yaw: msg.v_yaw,
        radius_1: msg.radius_1,
        radius_2: msg.radius_2,
        dz: msg.dz,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        header: std_msgs::msg::Header::into_rmw_message(std::borrow::Cow::Borrowed(&msg.header)).into_owned(),
      tracking: msg.tracking,
        id: msg.id.as_str().into(),
      armors_num: msg.armors_num,
        position: geometry_msgs::msg::Point::into_rmw_message(std::borrow::Cow::Borrowed(&msg.position)).into_owned(),
        velocity: geometry_msgs::msg::Vector3::into_rmw_message(std::borrow::Cow::Borrowed(&msg.velocity)).into_owned(),
      yaw: msg.yaw,
      v_yaw: msg.v_yaw,
      radius_1: msg.radius_1,
      radius_2: msg.radius_2,
      dz: msg.dz,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      header: std_msgs::msg::Header::from_rmw_message(msg.header),
      tracking: msg.tracking,
      id: msg.id.to_string(),
      armors_num: msg.armors_num,
      position: geometry_msgs::msg::Point::from_rmw_message(msg.position),
      velocity: geometry_msgs::msg::Vector3::from_rmw_message(msg.velocity),
      yaw: msg.yaw,
      v_yaw: msg.v_yaw,
      radius_1: msg.radius_1,
      radius_2: msg.radius_2,
      dz: msg.dz,
    }
  }
}


// Corresponds to roborts_msgs__msg__Rpy

// This struct is not documented.
#[allow(missing_docs)]

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct Rpy {

    // This member is not documented.
    #[allow(missing_docs)]
    pub roll: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub pitch: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub yaw: f64,

}



impl Default for Rpy {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::Rpy::default())
  }
}

impl rosidl_runtime_rs::Message for Rpy {
  type RmwMsg = super::msg::rmw::Rpy;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        roll: msg.roll,
        pitch: msg.pitch,
        yaw: msg.yaw,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      roll: msg.roll,
      pitch: msg.pitch,
      yaw: msg.yaw,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      roll: msg.roll,
      pitch: msg.pitch,
      yaw: msg.yaw,
    }
  }
}


// Corresponds to roborts_msgs__msg__AimingPoint

// This struct is not documented.
#[allow(missing_docs)]

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct AimingPoint {

    // This member is not documented.
    #[allow(missing_docs)]
    pub aim_x: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub aim_y: f64,


    // This member is not documented.
    #[allow(missing_docs)]
    pub aim_z: f64,

}



impl Default for AimingPoint {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::AimingPoint::default())
  }
}

impl rosidl_runtime_rs::Message for AimingPoint {
  type RmwMsg = super::msg::rmw::AimingPoint;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        aim_x: msg.aim_x,
        aim_y: msg.aim_y,
        aim_z: msg.aim_z,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      aim_x: msg.aim_x,
      aim_y: msg.aim_y,
      aim_z: msg.aim_z,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      aim_x: msg.aim_x,
      aim_y: msg.aim_y,
      aim_z: msg.aim_z,
    }
  }
}


// Corresponds to roborts_msgs__msg__GameStatus
/// game status

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct GameStatus {

    // This member is not documented.
    #[allow(missing_docs)]
    pub game_status: u8,


    // This member is not documented.
    #[allow(missing_docs)]
    pub remaining_time: u16,

}

impl GameStatus {

    // This constant is not documented.
    #[allow(missing_docs)]
    pub const READY: u8 = 0;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const PREPARATION: u8 = 1;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const INITIALIZE: u8 = 2;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const FIVE_SEC_CD: u8 = 3;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const GAME: u8 = 4;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const END: u8 = 5;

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
        game_status: msg.game_status,
        remaining_time: msg.remaining_time,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      game_status: msg.game_status,
      remaining_time: msg.remaining_time,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      game_status: msg.game_status,
      remaining_time: msg.remaining_time,
    }
  }
}


// Corresponds to roborts_msgs__msg__GameResult
/// game result

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct GameResult {

    // This member is not documented.
    #[allow(missing_docs)]
    pub result: u8,

}

impl GameResult {

    // This constant is not documented.
    #[allow(missing_docs)]
    pub const DRAW: u8 = 0;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const RED_WIN: u8 = 1;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const BLUE_WIN: u8 = 2;

}


impl Default for GameResult {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::GameResult::default())
  }
}

impl rosidl_runtime_rs::Message for GameResult {
  type RmwMsg = super::msg::rmw::GameResult;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        result: msg.result,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      result: msg.result,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      result: msg.result,
    }
  }
}


// Corresponds to roborts_msgs__msg__GameRobotHP

// This struct is not documented.
#[allow(missing_docs)]

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct GameRobotHP {

    // This member is not documented.
    #[allow(missing_docs)]
    pub ally_1_robot_hp: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub ally_2_robot_hp: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub ally_3_robot_hp: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub ally_4_robot_hp: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub reserved: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub ally_7_robot_hp: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub ally_outpost_hp: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub ally_base_hp: u16,

}



impl Default for GameRobotHP {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::GameRobotHP::default())
  }
}

impl rosidl_runtime_rs::Message for GameRobotHP {
  type RmwMsg = super::msg::rmw::GameRobotHP;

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


// Corresponds to roborts_msgs__msg__GameRobotBullet
/// game robot bullet

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct GameRobotBullet {

    // This member is not documented.
    #[allow(missing_docs)]
    pub red1: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub red2: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub blue1: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub blue2: u16,

}



impl Default for GameRobotBullet {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::GameRobotBullet::default())
  }
}

impl rosidl_runtime_rs::Message for GameRobotBullet {
  type RmwMsg = super::msg::rmw::GameRobotBullet;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        red1: msg.red1,
        red2: msg.red2,
        blue1: msg.blue1,
        blue2: msg.blue2,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      red1: msg.red1,
      red2: msg.red2,
      blue1: msg.blue1,
      blue2: msg.blue2,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      red1: msg.red1,
      red2: msg.red2,
      blue1: msg.blue1,
      blue2: msg.blue2,
    }
  }
}


// Corresponds to roborts_msgs__msg__GameZone
/// game zone

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct GameZone {

    // This member is not documented.
    #[allow(missing_docs)]
    pub type_: u8,


    // This member is not documented.
    #[allow(missing_docs)]
    pub active: bool,

}

impl GameZone {

    // This constant is not documented.
    #[allow(missing_docs)]
    pub const RED_HP_RECOVERY: u8 = 1;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const RED_BULLET_SUPPLY: u8 = 2;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const BLUE_HP_RECOVERY: u8 = 3;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const BLUE_BULLET_SUPPLY: u8 = 4;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const DISABLE_SHOOTING: u8 = 5;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const DISABLE_MOVEMENT: u8 = 6;

}


impl Default for GameZone {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::GameZone::default())
  }
}

impl rosidl_runtime_rs::Message for GameZone {
  type RmwMsg = super::msg::rmw::GameZone;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        type_: msg.type_,
        active: msg.active,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      type_: msg.type_,
      active: msg.active,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      type_: msg.type_,
      active: msg.active,
    }
  }
}


// Corresponds to roborts_msgs__msg__GameZoneArray
/// game zone array

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct GameZoneArray {

    // This member is not documented.
    #[allow(missing_docs)]
    pub zone: [super::msg::GameZone; 6],

}



impl Default for GameZoneArray {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::GameZoneArray::default())
  }
}

impl rosidl_runtime_rs::Message for GameZoneArray {
  type RmwMsg = super::msg::rmw::GameZoneArray;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        zone: msg.zone
          .map(|elem| super::msg::GameZone::into_rmw_message(std::borrow::Cow::Owned(elem)).into_owned()),
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        zone: msg.zone
          .iter()
          .map(|elem| super::msg::GameZone::into_rmw_message(std::borrow::Cow::Borrowed(elem)).into_owned())
          .collect::<Vec<_>>()
          .try_into()
          .unwrap(),
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      zone: msg.zone
        .map(super::msg::GameZone::from_rmw_message),
    }
  }
}


// Corresponds to roborts_msgs__msg__RobotStatus

// This struct is not documented.
#[allow(missing_docs)]

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct RobotStatus {

    // This member is not documented.
    #[allow(missing_docs)]
    pub robot_id: u8,


    // This member is not documented.
    #[allow(missing_docs)]
    pub robot_level: u8,


    // This member is not documented.
    #[allow(missing_docs)]
    pub current_hp: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub maximum_hp: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub shooter_barrel_cooling_value: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub shooter_barrel_heat_limit: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub chassis_power_limit: u16,


    // This member is not documented.
    #[allow(missing_docs)]
    pub power_management_gimbal_output: bool,


    // This member is not documented.
    #[allow(missing_docs)]
    pub power_management_chassis_output: bool,


    // This member is not documented.
    #[allow(missing_docs)]
    pub power_management_shooter_output: bool,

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
        robot_level: msg.robot_level,
        current_hp: msg.current_hp,
        maximum_hp: msg.maximum_hp,
        shooter_barrel_cooling_value: msg.shooter_barrel_cooling_value,
        shooter_barrel_heat_limit: msg.shooter_barrel_heat_limit,
        chassis_power_limit: msg.chassis_power_limit,
        power_management_gimbal_output: msg.power_management_gimbal_output,
        power_management_chassis_output: msg.power_management_chassis_output,
        power_management_shooter_output: msg.power_management_shooter_output,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      robot_id: msg.robot_id,
      robot_level: msg.robot_level,
      current_hp: msg.current_hp,
      maximum_hp: msg.maximum_hp,
      shooter_barrel_cooling_value: msg.shooter_barrel_cooling_value,
      shooter_barrel_heat_limit: msg.shooter_barrel_heat_limit,
      chassis_power_limit: msg.chassis_power_limit,
      power_management_gimbal_output: msg.power_management_gimbal_output,
      power_management_chassis_output: msg.power_management_chassis_output,
      power_management_shooter_output: msg.power_management_shooter_output,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      robot_id: msg.robot_id,
      robot_level: msg.robot_level,
      current_hp: msg.current_hp,
      maximum_hp: msg.maximum_hp,
      shooter_barrel_cooling_value: msg.shooter_barrel_cooling_value,
      shooter_barrel_heat_limit: msg.shooter_barrel_heat_limit,
      chassis_power_limit: msg.chassis_power_limit,
      power_management_gimbal_output: msg.power_management_gimbal_output,
      power_management_chassis_output: msg.power_management_chassis_output,
      power_management_shooter_output: msg.power_management_shooter_output,
    }
  }
}


// Corresponds to roborts_msgs__msg__RobotHeat
/// 2026 RoboMaster裁判系统协议

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct RobotHeat {

    // This member is not documented.
    #[allow(missing_docs)]
    pub buffer_energy: u16,

    /// 17mm发射机构的射击热量
    pub shooter_17mm_barrel_heat: u16,

    /// 42mm发射机构的射击热量
    pub shooter_42mm_barrel_heat: u16,

}



impl Default for RobotHeat {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::RobotHeat::default())
  }
}

impl rosidl_runtime_rs::Message for RobotHeat {
  type RmwMsg = super::msg::rmw::RobotHeat;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        buffer_energy: msg.buffer_energy,
        shooter_17mm_barrel_heat: msg.shooter_17mm_barrel_heat,
        shooter_42mm_barrel_heat: msg.shooter_42mm_barrel_heat,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      buffer_energy: msg.buffer_energy,
      shooter_17mm_barrel_heat: msg.shooter_17mm_barrel_heat,
      shooter_42mm_barrel_heat: msg.shooter_42mm_barrel_heat,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      buffer_energy: msg.buffer_energy,
      shooter_17mm_barrel_heat: msg.shooter_17mm_barrel_heat,
      shooter_42mm_barrel_heat: msg.shooter_42mm_barrel_heat,
    }
  }
}


// Corresponds to roborts_msgs__msg__RobotDamage
/// robot damage

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct RobotDamage {

    // This member is not documented.
    #[allow(missing_docs)]
    pub damage_type: u8,


    // This member is not documented.
    #[allow(missing_docs)]
    pub damage_source: u8,

}

impl RobotDamage {

    // This constant is not documented.
    #[allow(missing_docs)]
    pub const ARMOR: u8 = 0;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const OFFLINE: u8 = 1;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const EXCEED_SHOOT_SPEED: u8 = 2;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const EXCEED_SHOOT_HEAT: u8 = 3;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const EXCEED_CHASSIS_POWER: u8 = 4;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const OBSTACLE_COLLISION: u8 = 5;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const FORWARD: u8 = 0;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const LEFT: u8 = 1;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const BACKWARD: u8 = 2;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const RIGHT: u8 = 3;

}


impl Default for RobotDamage {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::RobotDamage::default())
  }
}

impl rosidl_runtime_rs::Message for RobotDamage {
  type RmwMsg = super::msg::rmw::RobotDamage;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        damage_type: msg.damage_type,
        damage_source: msg.damage_source,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      damage_type: msg.damage_type,
      damage_source: msg.damage_source,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      damage_type: msg.damage_type,
      damage_source: msg.damage_source,
    }
  }
}


// Corresponds to roborts_msgs__msg__RobotShoot
/// robot shoot data

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct RobotShoot {

    // This member is not documented.
    #[allow(missing_docs)]
    pub frequency: u8,


    // This member is not documented.
    #[allow(missing_docs)]
    pub speed: f64,

}



impl Default for RobotShoot {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::RobotShoot::default())
  }
}

impl rosidl_runtime_rs::Message for RobotShoot {
  type RmwMsg = super::msg::rmw::RobotShoot;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        frequency: msg.frequency,
        speed: msg.speed,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      frequency: msg.frequency,
      speed: msg.speed,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      frequency: msg.frequency,
      speed: msg.speed,
    }
  }
}


// Corresponds to roborts_msgs__msg__LurkStatus
/// lurking status

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct LurkStatus {

    // This member is not documented.
    #[allow(missing_docs)]
    pub lurk_mode: u8,

}

impl LurkStatus {

    // This constant is not documented.
    #[allow(missing_docs)]
    pub const LURK_STATUS_NORMAL: u8 = 0;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const LURK_STATUS_READY: u8 = 1;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const LURK_STATUS_LURKING: u8 = 2;

}


impl Default for LurkStatus {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::LurkStatus::default())
  }
}

impl rosidl_runtime_rs::Message for LurkStatus {
  type RmwMsg = super::msg::rmw::LurkStatus;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        lurk_mode: msg.lurk_mode,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      lurk_mode: msg.lurk_mode,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      lurk_mode: msg.lurk_mode,
    }
  }
}


// Corresponds to roborts_msgs__msg__RobotSentryStatus

// This struct is not documented.
#[allow(missing_docs)]

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct RobotSentryStatus {
    /// bit 0-10: 除远程兑换外，哨兵机器人成功兑换的允许发弹量
    pub allowed_fire_count: u32,

    /// bit 11-14: 哨兵机器人成功远程兑换允许发弹量的次数
    pub remote_fire_exchange_count: u8,

    /// bit 15-18: 哨兵机器人成功远程兑换血量的次数
    pub remote_health_exchange_count: u8,

    /// bit 19: 是否可以确认免费复活
    pub can_confirm_free_revive: bool,

    /// bit 20: 是否可以兑换立即复活
    pub can_exchange_immediate_revive: bool,

    /// bit 21-30: 兑换立即复活需要的金币数
    pub immediate_revive_cost: u16,

    /// bit 31: 保留
    pub reserved: u8,

    /// bit 0: 哨兵当前是否处于脱战状态
    pub is_out_of_combat: bool,

    /// bit 1-11: 队伍 17mm 允许发弹量的剩余可兑换数
    pub team_17mm_fire_remaining: u16,

    /// bit 12-15: 保留
    pub reserved_1: u8,

}



impl Default for RobotSentryStatus {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::RobotSentryStatus::default())
  }
}

impl rosidl_runtime_rs::Message for RobotSentryStatus {
  type RmwMsg = super::msg::rmw::RobotSentryStatus;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        allowed_fire_count: msg.allowed_fire_count,
        remote_fire_exchange_count: msg.remote_fire_exchange_count,
        remote_health_exchange_count: msg.remote_health_exchange_count,
        can_confirm_free_revive: msg.can_confirm_free_revive,
        can_exchange_immediate_revive: msg.can_exchange_immediate_revive,
        immediate_revive_cost: msg.immediate_revive_cost,
        reserved: msg.reserved,
        is_out_of_combat: msg.is_out_of_combat,
        team_17mm_fire_remaining: msg.team_17mm_fire_remaining,
        reserved_1: msg.reserved_1,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      allowed_fire_count: msg.allowed_fire_count,
      remote_fire_exchange_count: msg.remote_fire_exchange_count,
      remote_health_exchange_count: msg.remote_health_exchange_count,
      can_confirm_free_revive: msg.can_confirm_free_revive,
      can_exchange_immediate_revive: msg.can_exchange_immediate_revive,
      immediate_revive_cost: msg.immediate_revive_cost,
      reserved: msg.reserved,
      is_out_of_combat: msg.is_out_of_combat,
      team_17mm_fire_remaining: msg.team_17mm_fire_remaining,
      reserved_1: msg.reserved_1,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      allowed_fire_count: msg.allowed_fire_count,
      remote_fire_exchange_count: msg.remote_fire_exchange_count,
      remote_health_exchange_count: msg.remote_health_exchange_count,
      can_confirm_free_revive: msg.can_confirm_free_revive,
      can_exchange_immediate_revive: msg.can_exchange_immediate_revive,
      immediate_revive_cost: msg.immediate_revive_cost,
      reserved: msg.reserved,
      is_out_of_combat: msg.is_out_of_combat,
      team_17mm_fire_remaining: msg.team_17mm_fire_remaining,
      reserved_1: msg.reserved_1,
    }
  }
}


