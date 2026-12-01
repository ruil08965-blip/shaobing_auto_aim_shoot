# generated from rosidl_generator_py/resource/_idl.py.em
# with input from roborts_msgs:msg/RobotHeat.idl
# generated code does not contain a copyright notice


# Import statements for member types

import builtins  # noqa: E402, I100

import rosidl_parser.definition  # noqa: E402, I100


class Metaclass_RobotHeat(type):
    """Metaclass of message 'RobotHeat'."""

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
                'roborts_msgs.msg.RobotHeat')
            logger.debug(
                'Failed to import needed modules for type support:\n' +
                traceback.format_exc())
        else:
            cls._CREATE_ROS_MESSAGE = module.create_ros_message_msg__msg__robot_heat
            cls._CONVERT_FROM_PY = module.convert_from_py_msg__msg__robot_heat
            cls._CONVERT_TO_PY = module.convert_to_py_msg__msg__robot_heat
            cls._TYPE_SUPPORT = module.type_support_msg__msg__robot_heat
            cls._DESTROY_ROS_MESSAGE = module.destroy_ros_message_msg__msg__robot_heat

    @classmethod
    def __prepare__(cls, name, bases, **kwargs):
        # list constant names here so that they appear in the help text of
        # the message class under "Data and other attributes defined here:"
        # as well as populate each message instance
        return {
        }


class RobotHeat(metaclass=Metaclass_RobotHeat):
    """Message class 'RobotHeat'."""

    __slots__ = [
        '_buffer_energy',
        '_shooter_17mm_barrel_heat',
        '_shooter_42mm_barrel_heat',
    ]

    _fields_and_field_types = {
        'buffer_energy': 'uint16',
        'shooter_17mm_barrel_heat': 'uint16',
        'shooter_42mm_barrel_heat': 'uint16',
    }

    SLOT_TYPES = (
        rosidl_parser.definition.BasicType('uint16'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint16'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint16'),  # noqa: E501
    )

    def __init__(self, **kwargs):
        assert all('_' + key in self.__slots__ for key in kwargs.keys()), \
            'Invalid arguments passed to constructor: %s' % \
            ', '.join(sorted(k for k in kwargs.keys() if '_' + k not in self.__slots__))
        self.buffer_energy = kwargs.get('buffer_energy', int())
        self.shooter_17mm_barrel_heat = kwargs.get('shooter_17mm_barrel_heat', int())
        self.shooter_42mm_barrel_heat = kwargs.get('shooter_42mm_barrel_heat', int())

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
        if self.buffer_energy != other.buffer_energy:
            return False
        if self.shooter_17mm_barrel_heat != other.shooter_17mm_barrel_heat:
            return False
        if self.shooter_42mm_barrel_heat != other.shooter_42mm_barrel_heat:
            return False
        return True

    @classmethod
    def get_fields_and_field_types(cls):
        from copy import copy
        return copy(cls._fields_and_field_types)

    @builtins.property
    def buffer_energy(self):
        """Message field 'buffer_energy'."""
        return self._buffer_energy

    @buffer_energy.setter
    def buffer_energy(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'buffer_energy' field must be of type 'int'"
            assert value >= 0 and value < 65536, \
                "The 'buffer_energy' field must be an unsigned integer in [0, 65535]"
        self._buffer_energy = value

    @builtins.property
    def shooter_17mm_barrel_heat(self):
        """Message field 'shooter_17mm_barrel_heat'."""
        return self._shooter_17mm_barrel_heat

    @shooter_17mm_barrel_heat.setter
    def shooter_17mm_barrel_heat(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'shooter_17mm_barrel_heat' field must be of type 'int'"
            assert value >= 0 and value < 65536, \
                "The 'shooter_17mm_barrel_heat' field must be an unsigned integer in [0, 65535]"
        self._shooter_17mm_barrel_heat = value

    @builtins.property
    def shooter_42mm_barrel_heat(self):
        """Message field 'shooter_42mm_barrel_heat'."""
        return self._shooter_42mm_barrel_heat

    @shooter_42mm_barrel_heat.setter
    def shooter_42mm_barrel_heat(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'shooter_42mm_barrel_heat' field must be of type 'int'"
            assert value >= 0 and value < 65536, \
                "The 'shooter_42mm_barrel_heat' field must be an unsigned integer in [0, 65535]"
        self._shooter_42mm_barrel_heat = value
