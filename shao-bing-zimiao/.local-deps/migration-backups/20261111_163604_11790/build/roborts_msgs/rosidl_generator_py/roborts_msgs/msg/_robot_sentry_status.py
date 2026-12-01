# generated from rosidl_generator_py/resource/_idl.py.em
# with input from roborts_msgs:msg/RobotSentryStatus.idl
# generated code does not contain a copyright notice


# Import statements for member types

import builtins  # noqa: E402, I100

import rosidl_parser.definition  # noqa: E402, I100


class Metaclass_RobotSentryStatus(type):
    """Metaclass of message 'RobotSentryStatus'."""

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
                'roborts_msgs.msg.RobotSentryStatus')
            logger.debug(
                'Failed to import needed modules for type support:\n' +
                traceback.format_exc())
        else:
            cls._CREATE_ROS_MESSAGE = module.create_ros_message_msg__msg__robot_sentry_status
            cls._CONVERT_FROM_PY = module.convert_from_py_msg__msg__robot_sentry_status
            cls._CONVERT_TO_PY = module.convert_to_py_msg__msg__robot_sentry_status
            cls._TYPE_SUPPORT = module.type_support_msg__msg__robot_sentry_status
            cls._DESTROY_ROS_MESSAGE = module.destroy_ros_message_msg__msg__robot_sentry_status

    @classmethod
    def __prepare__(cls, name, bases, **kwargs):
        # list constant names here so that they appear in the help text of
        # the message class under "Data and other attributes defined here:"
        # as well as populate each message instance
        return {
        }


class RobotSentryStatus(metaclass=Metaclass_RobotSentryStatus):
    """Message class 'RobotSentryStatus'."""

    __slots__ = [
        '_allowed_fire_count',
        '_remote_fire_exchange_count',
        '_remote_health_exchange_count',
        '_can_confirm_free_revive',
        '_can_exchange_immediate_revive',
        '_immediate_revive_cost',
        '_reserved',
        '_is_out_of_combat',
        '_team_17mm_fire_remaining',
        '_reserved_1',
    ]

    _fields_and_field_types = {
        'allowed_fire_count': 'uint32',
        'remote_fire_exchange_count': 'uint8',
        'remote_health_exchange_count': 'uint8',
        'can_confirm_free_revive': 'boolean',
        'can_exchange_immediate_revive': 'boolean',
        'immediate_revive_cost': 'uint16',
        'reserved': 'uint8',
        'is_out_of_combat': 'boolean',
        'team_17mm_fire_remaining': 'uint16',
        'reserved_1': 'uint8',
    }

    SLOT_TYPES = (
        rosidl_parser.definition.BasicType('uint32'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint8'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint8'),  # noqa: E501
        rosidl_parser.definition.BasicType('boolean'),  # noqa: E501
        rosidl_parser.definition.BasicType('boolean'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint16'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint8'),  # noqa: E501
        rosidl_parser.definition.BasicType('boolean'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint16'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint8'),  # noqa: E501
    )

    def __init__(self, **kwargs):
        assert all('_' + key in self.__slots__ for key in kwargs.keys()), \
            'Invalid arguments passed to constructor: %s' % \
            ', '.join(sorted(k for k in kwargs.keys() if '_' + k not in self.__slots__))
        self.allowed_fire_count = kwargs.get('allowed_fire_count', int())
        self.remote_fire_exchange_count = kwargs.get('remote_fire_exchange_count', int())
        self.remote_health_exchange_count = kwargs.get('remote_health_exchange_count', int())
        self.can_confirm_free_revive = kwargs.get('can_confirm_free_revive', bool())
        self.can_exchange_immediate_revive = kwargs.get('can_exchange_immediate_revive', bool())
        self.immediate_revive_cost = kwargs.get('immediate_revive_cost', int())
        self.reserved = kwargs.get('reserved', int())
        self.is_out_of_combat = kwargs.get('is_out_of_combat', bool())
        self.team_17mm_fire_remaining = kwargs.get('team_17mm_fire_remaining', int())
        self.reserved_1 = kwargs.get('reserved_1', int())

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
        if self.allowed_fire_count != other.allowed_fire_count:
            return False
        if self.remote_fire_exchange_count != other.remote_fire_exchange_count:
            return False
        if self.remote_health_exchange_count != other.remote_health_exchange_count:
            return False
        if self.can_confirm_free_revive != other.can_confirm_free_revive:
            return False
        if self.can_exchange_immediate_revive != other.can_exchange_immediate_revive:
            return False
        if self.immediate_revive_cost != other.immediate_revive_cost:
            return False
        if self.reserved != other.reserved:
            return False
        if self.is_out_of_combat != other.is_out_of_combat:
            return False
        if self.team_17mm_fire_remaining != other.team_17mm_fire_remaining:
            return False
        if self.reserved_1 != other.reserved_1:
            return False
        return True

    @classmethod
    def get_fields_and_field_types(cls):
        from copy import copy
        return copy(cls._fields_and_field_types)

    @builtins.property
    def allowed_fire_count(self):
        """Message field 'allowed_fire_count'."""
        return self._allowed_fire_count

    @allowed_fire_count.setter
    def allowed_fire_count(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'allowed_fire_count' field must be of type 'int'"
            assert value >= 0 and value < 4294967296, \
                "The 'allowed_fire_count' field must be an unsigned integer in [0, 4294967295]"
        self._allowed_fire_count = value

    @builtins.property
    def remote_fire_exchange_count(self):
        """Message field 'remote_fire_exchange_count'."""
        return self._remote_fire_exchange_count

    @remote_fire_exchange_count.setter
    def remote_fire_exchange_count(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'remote_fire_exchange_count' field must be of type 'int'"
            assert value >= 0 and value < 256, \
                "The 'remote_fire_exchange_count' field must be an unsigned integer in [0, 255]"
        self._remote_fire_exchange_count = value

    @builtins.property
    def remote_health_exchange_count(self):
        """Message field 'remote_health_exchange_count'."""
        return self._remote_health_exchange_count

    @remote_health_exchange_count.setter
    def remote_health_exchange_count(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'remote_health_exchange_count' field must be of type 'int'"
            assert value >= 0 and value < 256, \
                "The 'remote_health_exchange_count' field must be an unsigned integer in [0, 255]"
        self._remote_health_exchange_count = value

    @builtins.property
    def can_confirm_free_revive(self):
        """Message field 'can_confirm_free_revive'."""
        return self._can_confirm_free_revive

    @can_confirm_free_revive.setter
    def can_confirm_free_revive(self, value):
        if __debug__:
            assert \
                isinstance(value, bool), \
                "The 'can_confirm_free_revive' field must be of type 'bool'"
        self._can_confirm_free_revive = value

    @builtins.property
    def can_exchange_immediate_revive(self):
        """Message field 'can_exchange_immediate_revive'."""
        return self._can_exchange_immediate_revive

    @can_exchange_immediate_revive.setter
    def can_exchange_immediate_revive(self, value):
        if __debug__:
            assert \
                isinstance(value, bool), \
                "The 'can_exchange_immediate_revive' field must be of type 'bool'"
        self._can_exchange_immediate_revive = value

    @builtins.property
    def immediate_revive_cost(self):
        """Message field 'immediate_revive_cost'."""
        return self._immediate_revive_cost

    @immediate_revive_cost.setter
    def immediate_revive_cost(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'immediate_revive_cost' field must be of type 'int'"
            assert value >= 0 and value < 65536, \
                "The 'immediate_revive_cost' field must be an unsigned integer in [0, 65535]"
        self._immediate_revive_cost = value

    @builtins.property
    def reserved(self):
        """Message field 'reserved'."""
        return self._reserved

    @reserved.setter
    def reserved(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'reserved' field must be of type 'int'"
            assert value >= 0 and value < 256, \
                "The 'reserved' field must be an unsigned integer in [0, 255]"
        self._reserved = value

    @builtins.property
    def is_out_of_combat(self):
        """Message field 'is_out_of_combat'."""
        return self._is_out_of_combat

    @is_out_of_combat.setter
    def is_out_of_combat(self, value):
        if __debug__:
            assert \
                isinstance(value, bool), \
                "The 'is_out_of_combat' field must be of type 'bool'"
        self._is_out_of_combat = value

    @builtins.property
    def team_17mm_fire_remaining(self):
        """Message field 'team_17mm_fire_remaining'."""
        return self._team_17mm_fire_remaining

    @team_17mm_fire_remaining.setter
    def team_17mm_fire_remaining(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'team_17mm_fire_remaining' field must be of type 'int'"
            assert value >= 0 and value < 65536, \
                "The 'team_17mm_fire_remaining' field must be an unsigned integer in [0, 65535]"
        self._team_17mm_fire_remaining = value

    @builtins.property
    def reserved_1(self):
        """Message field 'reserved_1'."""
        return self._reserved_1

    @reserved_1.setter
    def reserved_1(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'reserved_1' field must be of type 'int'"
            assert value >= 0 and value < 256, \
                "The 'reserved_1' field must be an unsigned integer in [0, 255]"
        self._reserved_1 = value
