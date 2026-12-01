# generated from rosidl_generator_py/resource/_idl.py.em
# with input from roborts_msgs:msg/GameRobotBullet.idl
# generated code does not contain a copyright notice


# Import statements for member types

import builtins  # noqa: E402, I100

import rosidl_parser.definition  # noqa: E402, I100


class Metaclass_GameRobotBullet(type):
    """Metaclass of message 'GameRobotBullet'."""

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
                'roborts_msgs.msg.GameRobotBullet')
            logger.debug(
                'Failed to import needed modules for type support:\n' +
                traceback.format_exc())
        else:
            cls._CREATE_ROS_MESSAGE = module.create_ros_message_msg__msg__game_robot_bullet
            cls._CONVERT_FROM_PY = module.convert_from_py_msg__msg__game_robot_bullet
            cls._CONVERT_TO_PY = module.convert_to_py_msg__msg__game_robot_bullet
            cls._TYPE_SUPPORT = module.type_support_msg__msg__game_robot_bullet
            cls._DESTROY_ROS_MESSAGE = module.destroy_ros_message_msg__msg__game_robot_bullet

    @classmethod
    def __prepare__(cls, name, bases, **kwargs):
        # list constant names here so that they appear in the help text of
        # the message class under "Data and other attributes defined here:"
        # as well as populate each message instance
        return {
        }


class GameRobotBullet(metaclass=Metaclass_GameRobotBullet):
    """Message class 'GameRobotBullet'."""

    __slots__ = [
        '_red1',
        '_red2',
        '_blue1',
        '_blue2',
    ]

    _fields_and_field_types = {
        'red1': 'uint16',
        'red2': 'uint16',
        'blue1': 'uint16',
        'blue2': 'uint16',
    }

    SLOT_TYPES = (
        rosidl_parser.definition.BasicType('uint16'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint16'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint16'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint16'),  # noqa: E501
    )

    def __init__(self, **kwargs):
        assert all('_' + key in self.__slots__ for key in kwargs.keys()), \
            'Invalid arguments passed to constructor: %s' % \
            ', '.join(sorted(k for k in kwargs.keys() if '_' + k not in self.__slots__))
        self.red1 = kwargs.get('red1', int())
        self.red2 = kwargs.get('red2', int())
        self.blue1 = kwargs.get('blue1', int())
        self.blue2 = kwargs.get('blue2', int())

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
        if self.red1 != other.red1:
            return False
        if self.red2 != other.red2:
            return False
        if self.blue1 != other.blue1:
            return False
        if self.blue2 != other.blue2:
            return False
        return True

    @classmethod
    def get_fields_and_field_types(cls):
        from copy import copy
        return copy(cls._fields_and_field_types)

    @builtins.property
    def red1(self):
        """Message field 'red1'."""
        return self._red1

    @red1.setter
    def red1(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'red1' field must be of type 'int'"
            assert value >= 0 and value < 65536, \
                "The 'red1' field must be an unsigned integer in [0, 65535]"
        self._red1 = value

    @builtins.property
    def red2(self):
        """Message field 'red2'."""
        return self._red2

    @red2.setter
    def red2(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'red2' field must be of type 'int'"
            assert value >= 0 and value < 65536, \
                "The 'red2' field must be an unsigned integer in [0, 65535]"
        self._red2 = value

    @builtins.property
    def blue1(self):
        """Message field 'blue1'."""
        return self._blue1

    @blue1.setter
    def blue1(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'blue1' field must be of type 'int'"
            assert value >= 0 and value < 65536, \
                "The 'blue1' field must be an unsigned integer in [0, 65535]"
        self._blue1 = value

    @builtins.property
    def blue2(self):
        """Message field 'blue2'."""
        return self._blue2

    @blue2.setter
    def blue2(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'blue2' field must be of type 'int'"
            assert value >= 0 and value < 65536, \
                "The 'blue2' field must be an unsigned integer in [0, 65535]"
        self._blue2 = value
