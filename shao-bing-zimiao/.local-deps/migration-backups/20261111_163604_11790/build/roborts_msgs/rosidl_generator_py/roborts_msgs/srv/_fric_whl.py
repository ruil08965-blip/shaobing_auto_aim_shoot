# generated from rosidl_generator_py/resource/_idl.py.em
# with input from roborts_msgs:srv/FricWhl.idl
# generated code does not contain a copyright notice


# Import statements for member types

import builtins  # noqa: E402, I100

import rosidl_parser.definition  # noqa: E402, I100


class Metaclass_FricWhl_Request(type):
    """Metaclass of message 'FricWhl_Request'."""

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
                'roborts_msgs.srv.FricWhl_Request')
            logger.debug(
                'Failed to import needed modules for type support:\n' +
                traceback.format_exc())
        else:
            cls._CREATE_ROS_MESSAGE = module.create_ros_message_msg__srv__fric_whl__request
            cls._CONVERT_FROM_PY = module.convert_from_py_msg__srv__fric_whl__request
            cls._CONVERT_TO_PY = module.convert_to_py_msg__srv__fric_whl__request
            cls._TYPE_SUPPORT = module.type_support_msg__srv__fric_whl__request
            cls._DESTROY_ROS_MESSAGE = module.destroy_ros_message_msg__srv__fric_whl__request

    @classmethod
    def __prepare__(cls, name, bases, **kwargs):
        # list constant names here so that they appear in the help text of
        # the message class under "Data and other attributes defined here:"
        # as well as populate each message instance
        return {
        }


class FricWhl_Request(metaclass=Metaclass_FricWhl_Request):
    """Message class 'FricWhl_Request'."""

    __slots__ = [
        '_open',
    ]

    _fields_and_field_types = {
        'open': 'boolean',
    }

    SLOT_TYPES = (
        rosidl_parser.definition.BasicType('boolean'),  # noqa: E501
    )

    def __init__(self, **kwargs):
        assert all('_' + key in self.__slots__ for key in kwargs.keys()), \
            'Invalid arguments passed to constructor: %s' % \
            ', '.join(sorted(k for k in kwargs.keys() if '_' + k not in self.__slots__))
        self.open = kwargs.get('open', bool())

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
        if self.open != other.open:
            return False
        return True

    @classmethod
    def get_fields_and_field_types(cls):
        from copy import copy
        return copy(cls._fields_and_field_types)

    @builtins.property  # noqa: A003
    def open(self):  # noqa: A003
        """Message field 'open'."""
        return self._open

    @open.setter  # noqa: A003
    def open(self, value):  # noqa: A003
        if __debug__:
            assert \
                isinstance(value, bool), \
                "The 'open' field must be of type 'bool'"
        self._open = value


# Import statements for member types

# already imported above
# import builtins

# already imported above
# import rosidl_parser.definition


class Metaclass_FricWhl_Response(type):
    """Metaclass of message 'FricWhl_Response'."""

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
                'roborts_msgs.srv.FricWhl_Response')
            logger.debug(
                'Failed to import needed modules for type support:\n' +
                traceback.format_exc())
        else:
            cls._CREATE_ROS_MESSAGE = module.create_ros_message_msg__srv__fric_whl__response
            cls._CONVERT_FROM_PY = module.convert_from_py_msg__srv__fric_whl__response
            cls._CONVERT_TO_PY = module.convert_to_py_msg__srv__fric_whl__response
            cls._TYPE_SUPPORT = module.type_support_msg__srv__fric_whl__response
            cls._DESTROY_ROS_MESSAGE = module.destroy_ros_message_msg__srv__fric_whl__response

    @classmethod
    def __prepare__(cls, name, bases, **kwargs):
        # list constant names here so that they appear in the help text of
        # the message class under "Data and other attributes defined here:"
        # as well as populate each message instance
        return {
        }


class FricWhl_Response(metaclass=Metaclass_FricWhl_Response):
    """Message class 'FricWhl_Response'."""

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


class Metaclass_FricWhl(type):
    """Metaclass of service 'FricWhl'."""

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
                'roborts_msgs.srv.FricWhl')
            logger.debug(
                'Failed to import needed modules for type support:\n' +
                traceback.format_exc())
        else:
            cls._TYPE_SUPPORT = module.type_support_srv__srv__fric_whl

            from roborts_msgs.srv import _fric_whl
            if _fric_whl.Metaclass_FricWhl_Request._TYPE_SUPPORT is None:
                _fric_whl.Metaclass_FricWhl_Request.__import_type_support__()
            if _fric_whl.Metaclass_FricWhl_Response._TYPE_SUPPORT is None:
                _fric_whl.Metaclass_FricWhl_Response.__import_type_support__()


class FricWhl(metaclass=Metaclass_FricWhl):
    from roborts_msgs.srv._fric_whl import FricWhl_Request as Request
    from roborts_msgs.srv._fric_whl import FricWhl_Response as Response

    def __init__(self):
        raise NotImplementedError('Service classes can not be instantiated')
