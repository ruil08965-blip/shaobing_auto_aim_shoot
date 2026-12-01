#[cfg(feature = "serde")]
use serde::{Deserialize, Serialize};



#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__srv__FricWhl_Request() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__srv__FricWhl_Request__init(msg: *mut FricWhl_Request) -> bool;
    fn roborts_msgs__srv__FricWhl_Request__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<FricWhl_Request>, size: usize) -> bool;
    fn roborts_msgs__srv__FricWhl_Request__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<FricWhl_Request>);
    fn roborts_msgs__srv__FricWhl_Request__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<FricWhl_Request>, out_seq: *mut rosidl_runtime_rs::Sequence<FricWhl_Request>) -> bool;
}

// Corresponds to roborts_msgs__srv__FricWhl_Request
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct FricWhl_Request {

    // This member is not documented.
    #[allow(missing_docs)]
    pub open: bool,

}



impl Default for FricWhl_Request {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__srv__FricWhl_Request__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__srv__FricWhl_Request__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for FricWhl_Request {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__srv__FricWhl_Request__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__srv__FricWhl_Request__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__srv__FricWhl_Request__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for FricWhl_Request {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for FricWhl_Request where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/srv/FricWhl_Request";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__srv__FricWhl_Request() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__srv__FricWhl_Response() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__srv__FricWhl_Response__init(msg: *mut FricWhl_Response) -> bool;
    fn roborts_msgs__srv__FricWhl_Response__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<FricWhl_Response>, size: usize) -> bool;
    fn roborts_msgs__srv__FricWhl_Response__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<FricWhl_Response>);
    fn roborts_msgs__srv__FricWhl_Response__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<FricWhl_Response>, out_seq: *mut rosidl_runtime_rs::Sequence<FricWhl_Response>) -> bool;
}

// Corresponds to roborts_msgs__srv__FricWhl_Response
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct FricWhl_Response {

    // This member is not documented.
    #[allow(missing_docs)]
    pub received: bool,

}



impl Default for FricWhl_Response {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__srv__FricWhl_Response__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__srv__FricWhl_Response__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for FricWhl_Response {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__srv__FricWhl_Response__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__srv__FricWhl_Response__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__srv__FricWhl_Response__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for FricWhl_Response {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for FricWhl_Response where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/srv/FricWhl_Response";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__srv__FricWhl_Response() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__srv__ShootCmd_Request() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__srv__ShootCmd_Request__init(msg: *mut ShootCmd_Request) -> bool;
    fn roborts_msgs__srv__ShootCmd_Request__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<ShootCmd_Request>, size: usize) -> bool;
    fn roborts_msgs__srv__ShootCmd_Request__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<ShootCmd_Request>);
    fn roborts_msgs__srv__ShootCmd_Request__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<ShootCmd_Request>, out_seq: *mut rosidl_runtime_rs::Sequence<ShootCmd_Request>) -> bool;
}

// Corresponds to roborts_msgs__srv__ShootCmd_Request
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ShootCmd_Request {

    // This member is not documented.
    #[allow(missing_docs)]
    pub mode: u8,


    // This member is not documented.
    #[allow(missing_docs)]
    pub number: u8,

}

impl ShootCmd_Request {

    // This constant is not documented.
    #[allow(missing_docs)]
    pub const STOP: u8 = 0;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const ONCE: u8 = 1;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const CONTINUOUS: u8 = 2;

}


impl Default for ShootCmd_Request {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__srv__ShootCmd_Request__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__srv__ShootCmd_Request__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for ShootCmd_Request {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__srv__ShootCmd_Request__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__srv__ShootCmd_Request__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__srv__ShootCmd_Request__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for ShootCmd_Request {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for ShootCmd_Request where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/srv/ShootCmd_Request";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__srv__ShootCmd_Request() }
  }
}


#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__srv__ShootCmd_Response() -> *const std::ffi::c_void;
}

#[link(name = "roborts_msgs__rosidl_generator_c")]
extern "C" {
    fn roborts_msgs__srv__ShootCmd_Response__init(msg: *mut ShootCmd_Response) -> bool;
    fn roborts_msgs__srv__ShootCmd_Response__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<ShootCmd_Response>, size: usize) -> bool;
    fn roborts_msgs__srv__ShootCmd_Response__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<ShootCmd_Response>);
    fn roborts_msgs__srv__ShootCmd_Response__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<ShootCmd_Response>, out_seq: *mut rosidl_runtime_rs::Sequence<ShootCmd_Response>) -> bool;
}

// Corresponds to roborts_msgs__srv__ShootCmd_Response
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]


// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ShootCmd_Response {

    // This member is not documented.
    #[allow(missing_docs)]
    pub received: bool,

}



impl Default for ShootCmd_Response {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !roborts_msgs__srv__ShootCmd_Response__init(&mut msg as *mut _) {
        panic!("Call to roborts_msgs__srv__ShootCmd_Response__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for ShootCmd_Response {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__srv__ShootCmd_Response__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__srv__ShootCmd_Response__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { roborts_msgs__srv__ShootCmd_Response__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for ShootCmd_Response {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for ShootCmd_Response where Self: Sized {
  const TYPE_NAME: &'static str = "roborts_msgs/srv/ShootCmd_Response";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__roborts_msgs__srv__ShootCmd_Response() }
  }
}






#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_service_type_support_handle__roborts_msgs__srv__FricWhl() -> *const std::ffi::c_void;
}

// Corresponds to roborts_msgs__srv__FricWhl
#[allow(missing_docs, non_camel_case_types)]
pub struct FricWhl;

impl rosidl_runtime_rs::Service for FricWhl {
    type Request = FricWhl_Request;
    type Response = FricWhl_Response;

    fn get_type_support() -> *const std::ffi::c_void {
        // SAFETY: No preconditions for this function.
        unsafe { rosidl_typesupport_c__get_service_type_support_handle__roborts_msgs__srv__FricWhl() }
    }
}




#[link(name = "roborts_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_service_type_support_handle__roborts_msgs__srv__ShootCmd() -> *const std::ffi::c_void;
}

// Corresponds to roborts_msgs__srv__ShootCmd
#[allow(missing_docs, non_camel_case_types)]
pub struct ShootCmd;

impl rosidl_runtime_rs::Service for ShootCmd {
    type Request = ShootCmd_Request;
    type Response = ShootCmd_Response;

    fn get_type_support() -> *const std::ffi::c_void {
        // SAFETY: No preconditions for this function.
        unsafe { rosidl_typesupport_c__get_service_type_support_handle__roborts_msgs__srv__ShootCmd() }
    }
}


