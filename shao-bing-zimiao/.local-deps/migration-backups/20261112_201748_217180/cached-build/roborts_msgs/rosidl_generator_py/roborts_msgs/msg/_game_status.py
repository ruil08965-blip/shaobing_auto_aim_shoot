# generated from rosidl_generator_py/resource/_idl.py.em
# with input from roborts_msgs:msg/GameStatus.idl
# generated code does not contain a copyright notice


# Import statements for member types

import builtins  # noqa: E402, I100

import rosidl_parser.definition  # noqa: E402, I100


class Metaclass_GameStatus(type):
    """Metaclass of message 'GameStatus'."""

    _CREATE_ROS_MESSAGE = None
    _CONVERT_FROM_PY = None
    _CONVERT_TO_PY = None
    _DESTROY_ROS_MESSAGE = None
    _TYPE_SUPPORT = None

    __constants = {
        'READY': 0,
        'PREPARATION': 1,
        'INITIALIZE': 2,
        'FIVE_SEC_CD': 3,
        'GAME': 4,
        'END': 5,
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
                'roborts_msgs.msg.GameStatus')
            logger.debug(
                'Failed to import needed modules for type support:\n' +
                traceback.format_exc())
        else:
            cls._CREATE_ROS_MESSAGE = module.create_ros_message_msg__msg__game_status
            cls._CONVERT_FROM_PY = module.convert_from_py_msg__msg__game_status
            cls._CONVERT_TO_PY = module.convert_to_py_msg__msg__game_status
            cls._TYPE_SUPPORT = module.type_support_msg__msg__game_status
            cls._DESTROY_ROS_MESSAGE = module.destroy_ros_message_msg__msg__game_status

    @classmethod
    def __prepare__(cls, name, bases, **kwargs):
        # list constant names here so that they appear in the help text of
        # the message class under "Data and other attributes defined here:"
        # as well as populate each message instance
        return {
            'READY': cls.__constants['READY'],
            'PREPARATION': cls.__constants['PREPARATION'],
            'INITIALIZE': cls.__constants['INITIALIZE'],
            'FIVE_SEC_CD': cls.__constants['FIVE_SEC_CD'],
            'GAME': cls.__constants['GAME'],
            'END': cls.__constants['END'],
        }

    @property
    def READY(self):
        """Message constant 'READY'."""
        return Metaclass_GameStatus.__constants['READY']

    @property
    def PREPARATION(self):
        """Message constant 'PREPARATION'."""
        return Metaclass_GameStatus.__constants['PREPARATION']

    @property
    def INITIALIZE(self):
        """Message constant 'INITIALIZE'."""
        return Metaclass_GameStatus.__constants['INITIALIZE']

    @property
    def FIVE_SEC_CD(self):
        """Message constant 'FIVE_SEC_CD'."""
        return Metaclass_GameStatus.__constants['FIVE_SEC_CD']

    @property
    def GAME(self):
        """Message constant 'GAME'."""
        return Metaclass_GameStatus.__constants['GAME']

    @property
    def END(self):
        """Message constant 'END'."""
        return Metaclass_GameStatus.__constants['END']


class GameStatus(metaclass=Metaclass_GameStatus):
    """
    Message class 'GameStatus'.

    Constants:
      READY
      PREPARATION
      INITIALIZE
      FIVE_SEC_CD
      GAME
      END
    """

    __slots__ = [
        '_game_status',
        '_remaining_time',
    ]

    _fields_and_field_types = {
        'game_status': 'uint8',
        'remaining_time': 'uint16',
    }

    SLOT_TYPES = (
        rosidl_parser.definition.BasicType('uint8'),  # noqa: E501
        rosidl_parser.definition.BasicType('uint16'),  # noqa: E501
    )

    def __init__(self, **kwargs):
        assert all('_' + key in self.__slots__ for key in kwargs.keys()), \
            'Invalid arguments passed to constructor: %s' % \
            ', '.join(sorted(k for k in kwargs.keys() if '_' + k not in self.__slots__))
        self.game_status = kwargs.get('game_status', int())
        self.remaining_time = kwargs.get('remaining_time', int())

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
        if self.game_status != other.game_status:
            return False
        if self.remaining_time != other.remaining_time:
            return False
        return True

    @classmethod
    def get_fields_and_field_types(cls):
        from copy import copy
        return copy(cls._fields_and_field_types)

    @builtins.property
    def game_status(self):
        """Message field 'game_status'."""
        return self._game_status

    @game_status.setter
    def game_status(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'game_status' field must be of type 'int'"
            assert value >= 0 and value < 256, \
                "The 'game_status' field must be an unsigned integer in [0, 255]"
        self._game_status = value

    @builtins.property
    def remaining_time(self):
        """Message field 'remaining_time'."""
        return self._remaining_time

    @remaining_time.setter
    def remaining_time(self, value):
        if __debug__:
            assert \
                isinstance(value, int), \
                "The 'remaining_time' field must be of type 'int'"
            assert value >= 0 and value < 65536, \
                "The 'remaining_time' field must be an unsigned integer in [0, 65535]"
        self._remaining_time = value
