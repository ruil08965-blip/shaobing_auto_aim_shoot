#[cfg(feature = "serde")]
use serde::{Deserialize, Serialize};




// Corresponds to roborts_msgs__srv__FricWhl_Request

// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct FricWhl_Request {

    // This member is not documented.
    #[allow(missing_docs)]
    pub open: bool,

}



impl Default for FricWhl_Request {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::srv::rmw::FricWhl_Request::default())
  }
}

impl rosidl_runtime_rs::Message for FricWhl_Request {
  type RmwMsg = super::srv::rmw::FricWhl_Request;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        open: msg.open,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      open: msg.open,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      open: msg.open,
    }
  }
}


// Corresponds to roborts_msgs__srv__FricWhl_Response

// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct FricWhl_Response {

    // This member is not documented.
    #[allow(missing_docs)]
    pub received: bool,

}



impl Default for FricWhl_Response {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::srv::rmw::FricWhl_Response::default())
  }
}

impl rosidl_runtime_rs::Message for FricWhl_Response {
  type RmwMsg = super::srv::rmw::FricWhl_Response;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        received: msg.received,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      received: msg.received,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      received: msg.received,
    }
  }
}


// Corresponds to roborts_msgs__srv__ShootCmd_Request

// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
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
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::srv::rmw::ShootCmd_Request::default())
  }
}

impl rosidl_runtime_rs::Message for ShootCmd_Request {
  type RmwMsg = super::srv::rmw::ShootCmd_Request;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        mode: msg.mode,
        number: msg.number,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      mode: msg.mode,
      number: msg.number,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      mode: msg.mode,
      number: msg.number,
    }
  }
}


// Corresponds to roborts_msgs__srv__ShootCmd_Response

// This struct is not documented.
#[allow(missing_docs)]

#[allow(non_camel_case_types)]
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ShootCmd_Response {

    // This member is not documented.
    #[allow(missing_docs)]
    pub received: bool,

}



impl Default for ShootCmd_Response {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::srv::rmw::ShootCmd_Response::default())
  }
}

impl rosidl_runtime_rs::Message for ShootCmd_Response {
  type RmwMsg = super::srv::rmw::ShootCmd_Response;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        received: msg.received,
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      received: msg.received,
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      received: msg.received,
    }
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


