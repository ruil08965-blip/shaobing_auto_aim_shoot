"""Small rclpy adapter for the original TEB example loop interfaces."""

import math
import time

import rclpy
from rclpy.executors import ExternalShutdownException

_node = None
ROSInterruptException = (KeyboardInterrupt, ExternalShutdownException)


def init_node(name, anonymous=False):
    global _node
    if not rclpy.ok():
        rclpy.init()
    if _node is None:
        _node = rclpy.create_node(name)


def node():
    if _node is None:
        init_node('teb_example')
    return _node


def Publisher(topic, message_type, queue_size=1):
    return node().create_publisher(message_type, topic, queue_size)


def Subscriber(topic, message_type, callback, queue_size=1):
    return node().create_subscription(message_type, topic, callback, queue_size)


def get_param(name, default):
    name = name.lstrip('~')
    if not node().has_parameter(name):
        return node().declare_parameter(name, default).value
    return node().get_parameter(name).value


def loginfo(message, *args):
    node().get_logger().info(message % args if args else message)


def is_shutdown():
    return not rclpy.ok()


class Time:
    @staticmethod
    def now():
        return node().get_clock().now().to_msg()


class Rate:
    def __init__(self, frequency):
        self.period = 1.0 / frequency

    def sleep(self):
        deadline = time.monotonic() + self.period
        while rclpy.ok() and time.monotonic() < deadline:
            rclpy.spin_once(node(), timeout_sec=min(0.05, deadline - time.monotonic()))


def seconds(duration):
    return duration.sec + duration.nanosec * 1e-9


def quaternion_from_euler(roll, pitch, yaw):
    cr, sr = math.cos(roll / 2), math.sin(roll / 2)
    cp, sp = math.cos(pitch / 2), math.sin(pitch / 2)
    cy, sy = math.cos(yaw / 2), math.sin(yaw / 2)
    return (sr * cp * cy - cr * sp * sy, cr * sp * cy + sr * cp * sy,
            cr * cp * sy - sr * sp * cy, cr * cp * cy + sr * sp * sy)


def euler_from_quaternion(values):
    x, y, z, w = values
    return (math.atan2(2 * (w * x + y * z), 1 - 2 * (x * x + y * y)),
            math.asin(max(-1.0, min(1.0, 2 * (w * y - z * x)))),
            math.atan2(2 * (w * z + x * y), 1 - 2 * (y * y + z * z)))
