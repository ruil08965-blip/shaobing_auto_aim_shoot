#[cfg(feature = "serde")]
use serde::{Deserialize, Serialize};


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GimbalAngle() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__GimbalAngle__init(msg: *mut GimbalAngle) -> bool;
    fn roborts_msgs__msg__GimbalAngle__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<GimbalAngle>, size: usize) -> bool;
    fn roborts_msgs__msg__GimbalAngle__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<GimbalAngle>);
    fn roborts_msgs__msg__GimbalAngle__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<GimbalAngle>, out_seq: *mut rosidl_runtime_rs::Sequence<GimbalAngle>) -> bool;
}

// Corresponds to roborts_msgs__msg__GimbalAngle
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// gimbal feedback angle data

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__GimbalAngle__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__GimbalAngle__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for GimbalAngle {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GimbalAngle__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GimbalAngle__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GimbalAngle__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for GimbalAngle {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for GimbalAngle where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/GimbalAngle";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GimbalAngle() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GimbalCmd() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__GimbalCmd__init(msg: *mut GimbalCmd) -> bool;
    fn roborts_msgs__msg__GimbalCmd__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<GimbalCmd>, size: usize) -> bool;
    fn roborts_msgs__msg__GimbalCmd__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<GimbalCmd>);
    fn roborts_msgs__msg__GimbalCmd__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<GimbalCmd>, out_seq: *mut rosidl_runtime_rs::Sequence<GimbalCmd>) -> bool;
}

// Corresponds to roborts_msgs__msg__GimbalCmd
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct GimbalCmd {

    // This member is not documented.
    #[allow(missing_docs)]
    pub header: std_msgs::msg::rmw::Header,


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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__GimbalCmd__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__GimbalCmd__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for GimbalCmd {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GimbalCmd__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GimbalCmd__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GimbalCmd__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for GimbalCmd {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for GimbalCmd where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/GimbalCmd";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GimbalCmd() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__Target() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__Target__init(msg: *mut Target) -> bool;
    fn roborts_msgs__msg__Target__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<Target>, size: usize) -> bool;
    fn roborts_msgs__msg__Target__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<Target>);
    fn roborts_msgs__msg__Target__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<Target>, out_seq: *mut rosidl_runtime_rs::Sequence<Target>) -> bool;
}

// Corresponds to roborts_msgs__msg__Target
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct Target {

    // This member is not documented.
    #[allow(missing_docs)]
    pub header: std_msgs::msg::rmw::Header,


    // This member is not documented.
    #[allow(missing_docs)]
    pub tracking: bool,


    // This member is not documented.
    #[allow(missing_docs)]
    pub id: rosidl_runtime_rs::String,


    // This member is not documented.
    #[allow(missing_docs)]
    pub armors_num: i32,


    // This member is not documented.
    #[allow(missing_docs)]
    pub position: geometry_msgs::msg::rmw::Point,


    // This member is not documented.
    #[allow(missing_docs)]
    pub velocity: geometry_msgs::msg::rmw::Vector3,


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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__Target__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__Target__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for Target {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__Target__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__Target__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__Target__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for Target {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for Target where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/Target";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__Target() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__Rpy() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__Rpy__init(msg: *mut Rpy) -> bool;
    fn roborts_msgs__msg__Rpy__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<Rpy>, size: usize) -> bool;
    fn roborts_msgs__msg__Rpy__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<Rpy>);
    fn roborts_msgs__msg__Rpy__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<Rpy>, out_seq: *mut rosidl_runtime_rs::Sequence<Rpy>) -> bool;
}

// Corresponds to roborts_msgs__msg__Rpy
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__Rpy__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__Rpy__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for Rpy {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__Rpy__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__Rpy__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__Rpy__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for Rpy {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for Rpy where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/Rpy";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__Rpy() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__AimingPoint() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__AimingPoint__init(msg: *mut AimingPoint) -> bool;
    fn roborts_msgs__msg__AimingPoint__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<AimingPoint>, size: usize) -> bool;
    fn roborts_msgs__msg__AimingPoint__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<AimingPoint>);
    fn roborts_msgs__msg__AimingPoint__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<AimingPoint>, out_seq: *mut rosidl_runtime_rs::Sequence<AimingPoint>) -> bool;
}

// Corresponds to roborts_msgs__msg__AimingPoint
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__AimingPoint__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__AimingPoint__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for AimingPoint {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__AimingPoint__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__AimingPoint__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__AimingPoint__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for AimingPoint {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for AimingPoint where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/AimingPoint";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__AimingPoint() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GameStatus() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__GameStatus__init(msg: *mut GameStatus) -> bool;
    fn roborts_msgs__msg__GameStatus__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<GameStatus>, size: usize) -> bool;
    fn roborts_msgs__msg__GameStatus__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<GameStatus>);
    fn roborts_msgs__msg__GameStatus__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<GameStatus>, out_seq: *mut rosidl_runtime_rs::Sequence<GameStatus>) -> bool;
}

// Corresponds to roborts_msgs__msg__GameStatus
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// game status

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__GameStatus__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__GameStatus__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for GameStatus {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameStatus__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameStatus__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameStatus__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for GameStatus {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for GameStatus where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/GameStatus";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GameStatus() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GameResult() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__GameResult__init(msg: *mut GameResult) -> bool;
    fn roborts_msgs__msg__GameResult__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<GameResult>, size: usize) -> bool;
    fn roborts_msgs__msg__GameResult__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<GameResult>);
    fn roborts_msgs__msg__GameResult__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<GameResult>, out_seq: *mut rosidl_runtime_rs::Sequence<GameResult>) -> bool;
}

// Corresponds to roborts_msgs__msg__GameResult
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// game result

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__GameResult__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__GameResult__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for GameResult {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameResult__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameResult__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameResult__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for GameResult {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for GameResult where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/GameResult";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GameResult() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GameRobotHP() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__GameRobotHP__init(msg: *mut GameRobotHP) -> bool;
    fn roborts_msgs__msg__GameRobotHP__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<GameRobotHP>, size: usize) -> bool;
    fn roborts_msgs__msg__GameRobotHP__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<GameRobotHP>);
    fn roborts_msgs__msg__GameRobotHP__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<GameRobotHP>, out_seq: *mut rosidl_runtime_rs::Sequence<GameRobotHP>) -> bool;
}

// Corresponds to roborts_msgs__msg__GameRobotHP
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__GameRobotHP__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__GameRobotHP__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for GameRobotHP {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameRobotHP__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameRobotHP__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameRobotHP__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for GameRobotHP {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for GameRobotHP where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/GameRobotHP";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GameRobotHP() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GameRobotBullet() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__GameRobotBullet__init(msg: *mut GameRobotBullet) -> bool;
    fn roborts_msgs__msg__GameRobotBullet__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<GameRobotBullet>, size: usize) -> bool;
    fn roborts_msgs__msg__GameRobotBullet__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<GameRobotBullet>);
    fn roborts_msgs__msg__GameRobotBullet__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<GameRobotBullet>, out_seq: *mut rosidl_runtime_rs::Sequence<GameRobotBullet>) -> bool;
}

// Corresponds to roborts_msgs__msg__GameRobotBullet
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// game robot bullet

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__GameRobotBullet__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__GameRobotBullet__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for GameRobotBullet {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameRobotBullet__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameRobotBullet__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameRobotBullet__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for GameRobotBullet {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for GameRobotBullet where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/GameRobotBullet";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GameRobotBullet() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GameZone() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__GameZone__init(msg: *mut GameZone) -> bool;
    fn roborts_msgs__msg__GameZone__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<GameZone>, size: usize) -> bool;
    fn roborts_msgs__msg__GameZone__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<GameZone>);
    fn roborts_msgs__msg__GameZone__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<GameZone>, out_seq: *mut rosidl_runtime_rs::Sequence<GameZone>) -> bool;
}

// Corresponds to roborts_msgs__msg__GameZone
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// game zone

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__GameZone__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__GameZone__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for GameZone {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameZone__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameZone__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameZone__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for GameZone {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for GameZone where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/GameZone";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GameZone() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GameZoneArray() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__GameZoneArray__init(msg: *mut GameZoneArray) -> bool;
    fn roborts_msgs__msg__GameZoneArray__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<GameZoneArray>, size: usize) -> bool;
    fn roborts_msgs__msg__GameZoneArray__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<GameZoneArray>);
    fn roborts_msgs__msg__GameZoneArray__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<GameZoneArray>, out_seq: *mut rosidl_runtime_rs::Sequence<GameZoneArray>) -> bool;
}

// Corresponds to roborts_msgs__msg__GameZoneArray
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// game zone array

#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct GameZoneArray {

    // This member is not documented.
    #[allow(missing_docs)]
    pub zone: [super::super::msg::rmw::GameZone; 6],

}



impl Default for GameZoneArray {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__GameZoneArray__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__GameZoneArray__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for GameZoneArray {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameZoneArray__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameZoneArray__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__GameZoneArray__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for GameZoneArray {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for GameZoneArray where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/GameZoneArray";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__GameZoneArray() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__RobotStatus() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__RobotStatus__init(msg: *mut RobotStatus) -> bool;
    fn roborts_msgs__msg__RobotStatus__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<RobotStatus>, size: usize) -> bool;
    fn roborts_msgs__msg__RobotStatus__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<RobotStatus>);
    fn roborts_msgs__msg__RobotStatus__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<RobotStatus>, out_seq: *mut rosidl_runtime_rs::Sequence<RobotStatus>) -> bool;
}

// Corresponds to roborts_msgs__msg__RobotStatus
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__RobotStatus__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__RobotStatus__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for RobotStatus {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotStatus__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotStatus__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotStatus__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for RobotStatus {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for RobotStatus where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/RobotStatus";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__RobotStatus() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__RobotHeat() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__RobotHeat__init(msg: *mut RobotHeat) -> bool;
    fn roborts_msgs__msg__RobotHeat__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<RobotHeat>, size: usize) -> bool;
    fn roborts_msgs__msg__RobotHeat__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<RobotHeat>);
    fn roborts_msgs__msg__RobotHeat__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<RobotHeat>, out_seq: *mut rosidl_runtime_rs::Sequence<RobotHeat>) -> bool;
}

// Corresponds to roborts_msgs__msg__RobotHeat
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// 2026 RoboMaster裁判系统协议

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__RobotHeat__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__RobotHeat__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for RobotHeat {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotHeat__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotHeat__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotHeat__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for RobotHeat {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for RobotHeat where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/RobotHeat";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__RobotHeat() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__RobotDamage() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__RobotDamage__init(msg: *mut RobotDamage) -> bool;
    fn roborts_msgs__msg__RobotDamage__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<RobotDamage>, size: usize) -> bool;
    fn roborts_msgs__msg__RobotDamage__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<RobotDamage>);
    fn roborts_msgs__msg__RobotDamage__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<RobotDamage>, out_seq: *mut rosidl_runtime_rs::Sequence<RobotDamage>) -> bool;
}

// Corresponds to roborts_msgs__msg__RobotDamage
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// robot damage

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__RobotDamage__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__RobotDamage__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for RobotDamage {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotDamage__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotDamage__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotDamage__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for RobotDamage {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for RobotDamage where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/RobotDamage";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__RobotDamage() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__RobotShoot() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__RobotShoot__init(msg: *mut RobotShoot) -> bool;
    fn roborts_msgs__msg__RobotShoot__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<RobotShoot>, size: usize) -> bool;
    fn roborts_msgs__msg__RobotShoot__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<RobotShoot>);
    fn roborts_msgs__msg__RobotShoot__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<RobotShoot>, out_seq: *mut rosidl_runtime_rs::Sequence<RobotShoot>) -> bool;
}

// Corresponds to roborts_msgs__msg__RobotShoot
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// robot shoot data

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__RobotShoot__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__RobotShoot__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for RobotShoot {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotShoot__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotShoot__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotShoot__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for RobotShoot {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for RobotShoot where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/RobotShoot";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__RobotShoot() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__LurkStatus() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__LurkStatus__init(msg: *mut LurkStatus) -> bool;
    fn roborts_msgs__msg__LurkStatus__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<LurkStatus>, size: usize) -> bool;
    fn roborts_msgs__msg__LurkStatus__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<LurkStatus>);
    fn roborts_msgs__msg__LurkStatus__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<LurkStatus>, out_seq: *mut rosidl_runtime_rs::Sequence<LurkStatus>) -> bool;
}

// Corresponds to roborts_msgs__msg__LurkStatus
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// lurking status

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__LurkStatus__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__LurkStatus__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for LurkStatus {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__LurkStatus__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__LurkStatus__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__LurkStatus__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for LurkStatus {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for LurkStatus where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/LurkStatus";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__LurkStatus() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__RobotSentryStatus() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__msg__RobotSentryStatus__init(msg: *mut RobotSentryStatus) -> bool;
    fn roborts_msgs__msg__RobotSentryStatus__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<RobotSentryStatus>, size: usize) -> bool;
    fn roborts_msgs__msg__RobotSentryStatus__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<RobotSentryStatus>);
    fn roborts_msgs__msg__RobotSentryStatus__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<RobotSentryStatus>, out_seq: *mut rosidl_runtime_rs::Sequence<RobotSentryStatus>) -> bool;
}

// Corresponds to roborts_msgs__msg__RobotSentryStatus
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[repr(C)]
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
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__msg__RobotSentryStatus__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__msg__RobotSentryStatus__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for RobotSentryStatus {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotSentryStatus__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotSentryStatus__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__msg__RobotSentryStatus__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for RobotSentryStatus {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for RobotSentryStatus where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/msg/RobotSentryStatus";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__msg__RobotSentryStatus() }
  }
}


