# generated from rosidl_generator_py/resource/_idl.py.em
# with input from roborts_msgs:srv/ShootCmd.idl
# generated code does not contain a copyright notice


# Import statements for member types

import builtins  # noqa: E402, I100

import rosidl_parser.definition  # noqa: E402, I100


class Metaclass_ShootCmd_Request(type):
    """Metaclass of message 'ShootCmd_Request'."""

    _CREATE_ROS_MESSAGE = None
    _CONVERT_FROM_PY = None
    _CONVERT_TO_PY = None
    _DESTROY_ROS_MESSAGE = None
    _TYPE_SUPPORT = None

    __constants = {
        'STOP': 0,
        'ONCE': 1,
        'CONTINUOUS': 2,
    }

    @classmethod
    def __import_type_support__(cls):
        try:
            from rosidl_generator_py import import_type_support
            module = import_type_support('roborts_msgs')
        except ImportError:
            import logging
            import traceback
            logger = logging.getLogger(
                'roborts_msgs.srv.ShootCmd_Request')
            logger.debug(
                'Failed to import needed modules for type support:\n' +
                traceback.format_exc())
        else:
            cls._CREATE_ROS_MESSAGE = module.create_ros_message_msg__srv__shoot_cmd__request
            cls._CONVERT_FROM_PY = module.convert_from_py_msg__srv__shoot_cmd__request
            cls._CONVERT_TO_PY = module.convert_to_py_msg__srv__shoot_cmd__request
            cls._TYPE_SUPPORT = module.type_support_msg__srv__shoot_cmd__request
            cls._DESTROY_ROS_MESSAGE = module.destroy_ros_message_msg__srv__shoot_cmd__request

    @classmethod
    def __prepare__(cls, name, bases, **kwargs):
        # list constant names here so that they appear in the help text of
        # the message class under "Data and other attributes defined here:"
        # as well as populate each message instance
        return {
            'STOP': cls.__constants['STOP'],
            'ONCE': cls.__constants['ONCE'],
            'CONTINUOUS': cls.__constants['CONTINUOUS'],
        }

    @property
    def STOP(self):
        """Message constant 'STOP'."""
        return Metaclass_ShootCmd_Request.__constants['STOP']

    @property
    def ONCE(self):
        """Message constant 'ONCE'."""
        return Metaclass_ShootCmd_Request.__constants['ONCE']

    @property
    def CONTINUOUS(self):
        """Message constant 'CONTINUOUS'."""
        return Metaclass_ShootCmd_Request.__constants['CONTINUOUS']


class ShootCmd_Request(metaclass=Metaclass_ShootCmd_Request):
    """
    Message class 'ShootCmd_Request'.

    Constants:
      STOP
      ONCE
      CONTINUOUS
    """

    __slots__ = [
        '_mode',
        '_number',
    ]

    _fields_and_field_types = {
        'mode': 'uint8',
        'number': 'uint8',
    }

    SLOT_TYPES = (
        rosidl_parser.definition.BasicType('uint8'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint8'),  # noqa: E501
    )

    def __init__(self, **kwargs):
        assert all('_' + key in self.__slots__ for key in kwargs.keys()), \
            'Invalid arguments passed to constructor: %s' % \
            ', '.join(sorted(k for k in kwargs.keys() if '_' + k not in self.__slots__))
        self.mode = kwargs.get('mode', int())
        self.number = kwargs.get('number', int())

    def __repr__(self):
        typename = self.__class__.__module__.split('.')
        typename.pop()
        typename.append(self.__class__.__name__)
        args = []
        for s, t in zip(self.__slots__, self.SLOT_TYPES):
            field = getattr(self, s)
            fieldstr = repr(field)
            # We use Python array type for fields that can be directly stored
            # in them, and "normal" sequences for everything else.  If it is
            # a type that we store in an array, strip off the 'array' portion.
            if (
                isinstance(t, rosidl_parser.definition.AbstractSequence) and
                isinstance(t.value_type, rosidl_parser.definition.BasicType) and
                t.value_type.typename in ['float', 'double', 'int8', 'uint8', 'int16', 'uint16', 'int32', 'uint32', 'int64', 'uint64']
            ):
                if len(field) == 0:
                    fieldstr = '[]'
                else:
                    assert fieldstr.startswith('array(')
                    prefix = "array('X', "
                    suffix = ')'
                    fieldstr = fieldstr[len(prefix):-len(suffix)]
            args.append(s[1:] + '=' + fieldstr)
        return '%s(%s)' % ('.'.join(typename), ', '.join(args))

    def __eq__(self, other):
        if not isinstance(other, self.__class__):
            return False
        if self.mode != other.mode:
            return False
        if self.number != other.number:
            return False
        return True

    @classmethod
    def get_fields_and_field_types(cls):
        from copy import copy
        return copy(cls._fields_and_field_types)

    @builtins.property
    def mode(self):
        """Message field 'mode'."""
        return self._mode

    @mode.setter
    def mode(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'mode' field must be of type 'int'"
            assert value >= 0 and value < 256, \
                "The 'mode' field must be an unsigned integer in [0, 255]"
        self._mode = value

    @builtins.property
    def number(self):
        """Message field 'number'."""
        return self._number

    @number.setter
    def number(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'number' field must be of type 'int'"
            assert value >= 0 and value < 256, \
                "The 'number' field must be an unsigned integer in [0, 255]"
        self._number = value


# Import statements for member types

# already imported above
# import builtins

# already imported above
# import rosidl_parser.definition


class Metaclass_ShootCmd_Response(type):
    """Metaclass of message 'ShootCmd_Response'."""

    _CREATE_ROS_MESSAGE = None
    _CONVERT_FROM_PY = None
    _CONVERT_TO_PY = None
    _DESTROY_ROS_MESSAGE = None
    _TYPE_SUPPORT = None

    __constants = {
    }

    @classmethod
    def __import_type_support__(cls):
        try:
            from rosidl_generator_py import import_type_support
            module = import_type_support('roborts_msgs')
        except ImportError:
            import logging
            import traceback
            logger = logging.getLogger(
                'roborts_msgs.srv.ShootCmd_Response')
            logger.debug(
                'Failed to import needed modules for type support:\n' +
                traceback.format_exc())
        else:
            cls._CREATE_ROS_MESSAGE = module.create_ros_message_msg__srv__shoot_cmd__response
            cls._CONVERT_FROM_PY = module.convert_from_py_msg__srv__shoot_cmd__response
            cls._CONVERT_TO_PY = module.convert_to_py_msg__srv__shoot_cmd__response
            cls._TYPE_SUPPORT = module.type_support_msg__srv__shoot_cmd__response
            cls._DESTROY_ROS_MESSAGE = module.destroy_ros_message_msg__srv__shoot_cmd__response

    @classmethod
    def __prepare__(cls, name, bases, **kwargs):
        # list constant names here so that they appear in the help text of
        # the message class under "Data and other attributes defined here:"
        # as well as populate each message instance
        return {
        }


class ShootCmd_Response(metaclass=Metaclass_ShootCmd_Response):
    """Message class 'ShootCmd_Response'."""

    __slots__ = [
        '_received',
    ]

    _fields_and_field_types = {
        'received': 'boolean',
    }

    SLOT_TYPES = (
        rosidl_parser.definition.BasicType('boolean'),  # noqa: E501
    )

    def __init__(self, **kwargs):
        assert all('_' + key in self.__slots__ for key in kwargs.keys()), \
            'Invalid arguments passed to constructor: %s' % \
            ', '.join(sorted(k for k in kwargs.keys() if '_' + k not in self.__slots__))
        self.received = kwargs.get('received', bool())

    def __repr__(self):
        typename = self.__class__.__module__.split('.')
        typename.pop()
        typename.append(self.__class__.__name__)
        args = []
        for s, t in zip(self.__slots__, self.SLOT_TYPES):
            field = getattr(self, s)
            fieldstr = repr(field)
            # We use Python array type for fields that can be directly stored
            # in them, and "normal" sequences for everything else.  If it is
            # a type that we store in an array, strip off the 'array' portion.
            if (
                isinstance(t, rosidl_parser.definition.AbstractSequence) and
                isinstance(t.value_type, rosidl_parser.definition.BasicType) and
                t.value_type.typename in ['float', 'double', 'int8', 'uint8', 'int16', 'uint16', 'int32', 'uint32', 'int64', 'uint64']
            ):
                if len(field) == 0:
                    fieldstr = '[]'
                else:
                    assert fieldstr.startswith('array(')
                    prefix = "array('X', "
                    suffix = ')'
                    fieldstr = fieldstr[len(prefix):-len(suffix)]
            args.append(s[1:] + '=' + fieldstr)
        return '%s(%s)' % ('.'.join(typename), ', '.join(args))

    def __eq__(self, other):
        if not isinstance(other, self.__class__):
            return False
        if self.received != other.received:
            return False
        return True

    @classmethod
    def get_fields_and_field_types(cls):
        from copy import copy
        return copy(cls._fields_and_field_types)

    @builtins.property
    def received(self):
        """Message field 'received'."""
        return self._received

    @received.setter
    def received(self, value):
        if __debug__:
            assert \
                isinstance(value, bool), \
                "The 'received' field must be of type 'bool'"
        self._received = value


class Metaclass_ShootCmd(type):
    """Metaclass of service 'ShootCmd'."""

    _TYPE_SUPPORT = None

    @classmethod
    def __import_type_support__(cls):
        try:
            from rosidl_generator_py import import_type_support
            module = import_type_support('roborts_msgs')
        except ImportError:
            import logging
            import traceback
            logger = logging.getLogger(
                'roborts_msgs.srv.ShootCmd')
            logger.debug(
                'Failed to import needed modules for type support:\n' +
                traceback.format_exc())
        else:
            cls._TYPE_SUPPORT = module.type_support_srv__srv__shoot_cmd

            from roborts_msgs.srv import _shoot_cmd
            if _shoot_cmd.Metaclass_ShootCmd_Request._TYPE_SUPPORT is None:
                _shoot_cmd.Metaclass_ShootCmd_Request.__import_type_support__()
            if _shoot_cmd.Metaclass_ShootCmd_Response._TYPE_SUPPORT is None:
                _shoot_cmd.Metaclass_ShootCmd_Response.__import_type_support__()


class ShootCmd(metaclass=Metaclass_ShootCmd):
    from roborts_msgs.srv._shoot_cmd import ShootCmd_Request as Request
    from roborts_msgs.srv._shoot_cmd import ShootCmd_Response as Response

    def __init__(self):
        raise NotImplementedError('Service classes can not be instantiated')
