# generated from rosidl_generator_py/resource/_idl.py.em
# with input from roborts_msgs:msg/RobotDamage.idl
# generated code does not contain a copyright notice


# Import statements for member types

import builtins  # noqa: E402, I100

import rosidl_parser.definition  # noqa: E402, I100


class Metaclass_RobotDamage(type):
    """Metaclass of message 'RobotDamage'."""

    _CREATE_ROS_MESSAGE = None
    _CONVERT_FROM_PY = None
    _CONVERT_TO_PY = None
    _DESTROY_ROS_MESSAGE = None
    _TYPE_SUPPORT = None

    __constants = {
        'ARMOR': 0,
        'OFFLINE': 1,
        'EXCEED_SHOOT_SPEED': 2,
        'EXCEED_SHOOT_HEAT': 3,
        'EXCEED_CHASSIS_POWER': 4,
        'OBSTACLE_COLLISION': 5,
        'FORWARD': 0,
        'LEFT': 1,
        'BACKWARD': 2,
        'RIGHT': 3,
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
                'roborts_msgs.msg.RobotDamage')
            logger.debug(
                'Failed to import needed modules for type support:\n' +
                traceback.format_exc())
        else:
            cls._CREATE_ROS_MESSAGE = module.create_ros_message_msg__msg__robot_damage
            cls._CONVERT_FROM_PY = module.convert_from_py_msg__msg__robot_damage
            cls._CONVERT_TO_PY = module.convert_to_py_msg__msg__robot_damage
            cls._TYPE_SUPPORT = module.type_support_msg__msg__robot_damage
            cls._DESTROY_ROS_MESSAGE = module.destroy_ros_message_msg__msg__robot_damage

    @classmethod
    def __prepare__(cls, name, bases, **kwargs):
        # list constant names here so that they appear in the help text of
        # the message class under "Data and other attributes defined here:"
        # as well as populate each message instance
        return {
            'ARMOR': cls.__constants['ARMOR'],
            'OFFLINE': cls.__constants['OFFLINE'],
            'EXCEED_SHOOT_SPEED': cls.__constants['EXCEED_SHOOT_SPEED'],
            'EXCEED_SHOOT_HEAT': cls.__constants['EXCEED_SHOOT_HEAT'],
            'EXCEED_CHASSIS_POWER': cls.__constants['EXCEED_CHASSIS_POWER'],
            'OBSTACLE_COLLISION': cls.__constants['OBSTACLE_COLLISION'],
            'FORWARD': cls.__constants['FORWARD'],
            'LEFT': cls.__constants['LEFT'],
            'BACKWARD': cls.__constants['BACKWARD'],
            'RIGHT': cls.__constants['RIGHT'],
        }

    @property
    def ARMOR(self):
        """Message constant 'ARMOR'."""
        return Metaclass_RobotDamage.__constants['ARMOR']

    @property
    def OFFLINE(self):
        """Message constant 'OFFLINE'."""
        return Metaclass_RobotDamage.__constants['OFFLINE']

    @property
    def EXCEED_SHOOT_SPEED(self):
        """Message constant 'EXCEED_SHOOT_SPEED'."""
        return Metaclass_RobotDamage.__constants['EXCEED_SHOOT_SPEED']

    @property
    def EXCEED_SHOOT_HEAT(self):
        """Message constant 'EXCEED_SHOOT_HEAT'."""
        return Metaclass_RobotDamage.__constants['EXCEED_SHOOT_HEAT']

    @property
    def EXCEED_CHASSIS_POWER(self):
        """Message constant 'EXCEED_CHASSIS_POWER'."""
        return Metaclass_RobotDamage.__constants['EXCEED_CHASSIS_POWER']

    @property
    def OBSTACLE_COLLISION(self):
        """Message constant 'OBSTACLE_COLLISION'."""
        return Metaclass_RobotDamage.__constants['OBSTACLE_COLLISION']

    @property
    def FORWARD(self):
        """Message constant 'FORWARD'."""
        return Metaclass_RobotDamage.__constants['FORWARD']

    @property
    def LEFT(self):
        """Message constant 'LEFT'."""
        return Metaclass_RobotDamage.__constants['LEFT']

    @property
    def BACKWARD(self):
        """Message constant 'BACKWARD'."""
        return Metaclass_RobotDamage.__constants['BACKWARD']

    @property
    def RIGHT(self):
        """Message constant 'RIGHT'."""
        return Metaclass_RobotDamage.__constants['RIGHT']


class RobotDamage(metaclass=Metaclass_RobotDamage):
    """
    Message class 'RobotDamage'.

    Constants:
      ARMOR
      OFFLINE
      EXCEED_SHOOT_SPEED
      EXCEED_SHOOT_HEAT
      EXCEED_CHASSIS_POWER
      OBSTACLE_COLLISION
      FORWARD
      LEFT
      BACKWARD
      RIGHT
    """

    __slots__ = [
        '_damage_type',
        '_damage_source',
    ]

    _fields_and_field_types = {
        'damage_type': 'uint8',
        'damage_source': 'uint8',
    }

    SLOT_TYPES = (
        rosidl_parser.definition.BasicType('uint8'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint8'),  # noqa: E501
    )

    def __init__(self, **kwargs):
        assert all('_' + key in self.__slots__ for key in kwargs.keys()), \
            'Invalid arguments passed to constructor: %s' % \
            ', '.join(sorted(k for k in kwargs.keys() if '_' + k not in self.__slots__))
        self.damage_type = kwargs.get('damage_type', int())
        self.damage_source = kwargs.get('damage_source', int())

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
        if self.damage_type != other.damage_type:
            return False
        if self.damage_source != other.damage_source:
            return False
        return True

    @classmethod
    def get_fields_and_field_types(cls):
        from copy import copy
        return copy(cls._fields_and_field_types)

    @builtins.property
    def damage_type(self):
        """Message field 'damage_type'."""
        return self._damage_type

    @damage_type.setter
    def damage_type(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'damage_type' field must be of type 'int'"
            assert value >= 0 and value < 256, \
                "The 'damage_type' field must be an unsigned integer in [0, 255]"
        self._damage_type = value

    @builtins.property
    def damage_source(self):
        """Message field 'damage_source'."""
        return self._damage_source

    @damage_source.setter
    def damage_source(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'damage_source' field must be of type 'int'"
            assert value >= 0 and value < 256, \
                "The 'damage_source' field must be an unsigned integer in [0, 255]"
        self._damage_source = value
