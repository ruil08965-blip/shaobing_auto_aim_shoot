#[cfg(feature = "serde")]
use serde::{Deserialize, Serialize};


#[link(name = "rm_decision_interfaces__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__AllRobotHP() -> *const std::ffi::c_void;
}

#[link(name = "rm_decision_interfaces__rosidl_generator_c")]
extern "C" {
    fn rm_decision_interfaces__msg__AllRobotHP__init(msg: *mut AllRobotHP) -> bool;
    fn rm_decision_interfaces__msg__AllRobotHP__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<AllRobotHP>, size: usize) -> bool;
    fn rm_decision_interfaces__msg__AllRobotHP__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<AllRobotHP>);
    fn rm_decision_interfaces__msg__AllRobotHP__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<AllRobotHP>, out_seq: *mut rosidl_runtime_rs::Sequence<AllRobotHP>) -> bool;
}

// Corresponds to rm_decision_interfaces__msg__AllRobotHP
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// v2026.1.2.0 0x0003 机器人血量数据
/// 严格匹配2026官方RoboMaster协议

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !rm_decision_interfaces__msg__AllRobotHP__init(&mut msg as *mut _) {
        panic!("Call to rm_decision_interfaces__msg__AllRobotHP__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for AllRobotHP {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__AllRobotHP__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__AllRobotHP__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__AllRobotHP__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for AllRobotHP {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for AllRobotHP where Self: Sized {
  const TYPE_NAME: &'static str = "rm_decision_interfaces/msg/AllRobotHP";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__AllRobotHP() }
  }
}


#[link(name = "rm_decision_interfaces__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__RobotStatus() -> *const std::ffi::c_void;
}

#[link(name = "rm_decision_interfaces__rosidl_generator_c")]
extern "C" {
    fn rm_decision_interfaces__msg__RobotStatus__init(msg: *mut RobotStatus) -> bool;
    fn rm_decision_interfaces__msg__RobotStatus__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<RobotStatus>, size: usize) -> bool;
    fn rm_decision_interfaces__msg__RobotStatus__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<RobotStatus>);
    fn rm_decision_interfaces__msg__RobotStatus__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<RobotStatus>, out_seq: *mut rosidl_runtime_rs::Sequence<RobotStatus>) -> bool;
}

// Corresponds to rm_decision_interfaces__msg__RobotStatus
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// v1.6.1 0x0201 机器人性能体系数据

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !rm_decision_interfaces__msg__RobotStatus__init(&mut msg as *mut _) {
        panic!("Call to rm_decision_interfaces__msg__RobotStatus__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for RobotStatus {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__RobotStatus__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__RobotStatus__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__RobotStatus__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for RobotStatus {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for RobotStatus where Self: Sized {
  const TYPE_NAME: &'static str = "rm_decision_interfaces/msg/RobotStatus";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__RobotStatus() }
  }
}


#[link(name = "rm_decision_interfaces__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__FriendLocation() -> *const std::ffi::c_void;
}

#[link(name = "rm_decision_interfaces__rosidl_generator_c")]
extern "C" {
    fn rm_decision_interfaces__msg__FriendLocation__init(msg: *mut FriendLocation) -> bool;
    fn rm_decision_interfaces__msg__FriendLocation__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<FriendLocation>, size: usize) -> bool;
    fn rm_decision_interfaces__msg__FriendLocation__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<FriendLocation>);
    fn rm_decision_interfaces__msg__FriendLocation__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<FriendLocation>, out_seq: *mut rosidl_runtime_rs::Sequence<FriendLocation>) -> bool;
}

// Corresponds to rm_decision_interfaces__msg__FriendLocation
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// 仅 RMUC 使用
/// v1.6.1 0x020B 地面机器人位置数据

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !rm_decision_interfaces__msg__FriendLocation__init(&mut msg as *mut _) {
        panic!("Call to rm_decision_interfaces__msg__FriendLocation__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for FriendLocation {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__FriendLocation__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__FriendLocation__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__FriendLocation__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for FriendLocation {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for FriendLocation where Self: Sized {
  const TYPE_NAME: &'static str = "rm_decision_interfaces/msg/FriendLocation";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__FriendLocation() }
  }
}


#[link(name = "rm_decision_interfaces__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__GameStatus() -> *const std::ffi::c_void;
}

#[link(name = "rm_decision_interfaces__rosidl_generator_c")]
extern "C" {
    fn rm_decision_interfaces__msg__GameStatus__init(msg: *mut GameStatus) -> bool;
    fn rm_decision_interfaces__msg__GameStatus__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<GameStatus>, size: usize) -> bool;
    fn rm_decision_interfaces__msg__GameStatus__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<GameStatus>);
    fn rm_decision_interfaces__msg__GameStatus__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<GameStatus>, out_seq: *mut rosidl_runtime_rs::Sequence<GameStatus>) -> bool;
}

// Corresponds to rm_decision_interfaces__msg__GameStatus
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// v1.6.1 0x0001 比赛状态数据

#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct GameStatus {
    /// 当前比赛阶段
    pub game_progress: u8,

    /// 当前阶段剩余时间
    pub stage_remain_time: u16,

}



impl Default for GameStatus {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !rm_decision_interfaces__msg__GameStatus__init(&mut msg as *mut _) {
        panic!("Call to rm_decision_interfaces__msg__GameStatus__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for GameStatus {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__GameStatus__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__GameStatus__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__GameStatus__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for GameStatus {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for GameStatus where Self: Sized {
  const TYPE_NAME: &'static str = "rm_decision_interfaces/msg/GameStatus";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__GameStatus() }
  }
}


#[link(name = "rm_decision_interfaces__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__RFID() -> *const std::ffi::c_void;
}

#[link(name = "rm_decision_interfaces__rosidl_generator_c")]
extern "C" {
    fn rm_decision_interfaces__msg__RFID__init(msg: *mut RFID) -> bool;
    fn rm_decision_interfaces__msg__RFID__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<RFID>, size: usize) -> bool;
    fn rm_decision_interfaces__msg__RFID__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<RFID>);
    fn rm_decision_interfaces__msg__RFID__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<RFID>, out_seq: *mut rosidl_runtime_rs::Sequence<RFID>) -> bool;
}

// Corresponds to rm_decision_interfaces__msg__RFID
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// v1.6.1 0x0209 机器人RFID状态（此处仅保留我方哨兵巡逻区）
/// 仅用于 RMUC

#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct RFID {

    // This member is not documented.
    #[allow(missing_docs)]
    pub rfid_patrol_status: bool,

}



impl Default for RFID {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !rm_decision_interfaces__msg__RFID__init(&mut msg as *mut _) {
        panic!("Call to rm_decision_interfaces__msg__RFID__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for RFID {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__RFID__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__RFID__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__RFID__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for RFID {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for RFID where Self: Sized {
  const TYPE_NAME: &'static str = "rm_decision_interfaces/msg/RFID";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__RFID() }
  }
}


#[link(name = "rm_decision_interfaces__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__RobotControl() -> *const std::ffi::c_void;
}

#[link(name = "rm_decision_interfaces__rosidl_generator_c")]
extern "C" {
    fn rm_decision_interfaces__msg__RobotControl__init(msg: *mut RobotControl) -> bool;
    fn rm_decision_interfaces__msg__RobotControl__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<RobotControl>, size: usize) -> bool;
    fn rm_decision_interfaces__msg__RobotControl__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<RobotControl>);
    fn rm_decision_interfaces__msg__RobotControl__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<RobotControl>, out_seq: *mut rosidl_runtime_rs::Sequence<RobotControl>) -> bool;
}

// Corresponds to rm_decision_interfaces__msg__RobotControl
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// 机器人控制命令（云台，底盘）

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !rm_decision_interfaces__msg__RobotControl__init(&mut msg as *mut _) {
        panic!("Call to rm_decision_interfaces__msg__RobotControl__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for RobotControl {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__RobotControl__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__RobotControl__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__RobotControl__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for RobotControl {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for RobotControl where Self: Sized {
  const TYPE_NAME: &'static str = "rm_decision_interfaces/msg/RobotControl";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__RobotControl() }
  }
}


#[link(name = "rm_decision_interfaces__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__DecisionNum() -> *const std::ffi::c_void;
}

#[link(name = "rm_decision_interfaces__rosidl_generator_c")]
extern "C" {
    fn rm_decision_interfaces__msg__DecisionNum__init(msg: *mut DecisionNum) -> bool;
    fn rm_decision_interfaces__msg__DecisionNum__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<DecisionNum>, size: usize) -> bool;
    fn rm_decision_interfaces__msg__DecisionNum__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<DecisionNum>);
    fn rm_decision_interfaces__msg__DecisionNum__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<DecisionNum>, out_seq: *mut rosidl_runtime_rs::Sequence<DecisionNum>) -> bool;
}

// Corresponds to rm_decision_interfaces__msg__DecisionNum
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct DecisionNum {
    /// 拨杆选择决策模式
    pub decision_num: u8,

}



impl Default for DecisionNum {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !rm_decision_interfaces__msg__DecisionNum__init(&mut msg as *mut _) {
        panic!("Call to rm_decision_interfaces__msg__DecisionNum__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for DecisionNum {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__DecisionNum__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__DecisionNum__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { rm_decision_interfaces__msg__DecisionNum__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for DecisionNum {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for DecisionNum where Self: Sized {
  const TYPE_NAME: &'static str = "rm_decision_interfaces/msg/DecisionNum";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__rm_decision_interfaces__msg__DecisionNum() }
  }
}


