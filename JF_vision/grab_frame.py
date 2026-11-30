#!/usr/bin/env python3
# 抓帧脚本
"""Grab a single frame from /image_raw and save it (no extra deps beyond rclpy)."""
import argparse
from pathlib import Path
import sys
import rclpy
from rclpy.node import Node
from sensor_msgs.msg import Image


class Grabber(Node):
    def __init__(self):
        super().__init__('frame_grabber')
        self.msg = None
        self.create_subscription(Image, '/image_raw', self.cb, 10)

    def cb(self, msg):
        if self.msg is None:
            self.msg = msg


def main(args=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        '--output', type=Path, default=Path(__file__).resolve().parent / 'frame_raw',
        help='Output filename stem; .pgm, .ppm or .bin is appended')
    options, ros_args = parser.parse_known_args(args)
    out = options.output.expanduser().resolve()
    out.parent.mkdir(parents=True, exist_ok=True)
    rclpy.init(args=[sys.argv[0], *ros_args])
    node = Grabber()
    while rclpy.ok() and node.msg is None:
        rclpy.spin_once(node, timeout_sec=1.0)

    msg = node.msg
    if msg is None:
        print('NO FRAME RECEIVED')
        rclpy.shutdown()
        return 1

    enc, w, h, step = msg.encoding, msg.width, msg.height, msg.step
    data = bytes(msg.data)
    print(f'encoding={enc} width={w} height={h} step={step} bytes={len(data)}')
    print(f'frame_id={msg.header.frame_id!r} stamp={msg.header.stamp.sec}.{msg.header.stamp.nanosec}')
    print(f'non-zero pixels: {sum(1 for b in data[:400000] if b)} / {min(len(data), 400000)}')

    out = str(out)
    if enc == 'mono8':
        with open(out + '.pgm', 'wb') as f:
            f.write(b'P5\n%d %d\n255\n' % (w, h))
            f.write(data)
        print('saved', out + '.pgm')
    elif enc in ('rgb8', 'bgr8'):
        with open(out + '.ppm', 'wb') as f:
            f.write(b'P6\n%d %d\n255\n' % (w, h))
            if enc == 'rgb8':
                f.write(data)
            else:
                swapped = bytearray(data)
                swapped[0::3], swapped[2::3] = data[2::3], data[0::3]
                f.write(bytes(swapped))
        print('saved', out + '.ppm')
    else:
        with open(out + '.bin', 'wb') as f:
            f.write(data)
        print('saved raw', out + '.bin', '(unsupported encoding for direct PPM/PGM write)')

    rclpy.shutdown()
    return 0


if __name__ == '__main__':
    sys.exit(main())
