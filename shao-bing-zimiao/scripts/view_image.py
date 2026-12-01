#!/usr/bin/env python3
"""Display a ROS image at 720p, preferring a compressed publisher when available."""

import argparse
from collections import deque
import math
import threading
import time

import cv2
import numpy as np
from cv_bridge import CvBridge
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.executors import SingleThreadedExecutor
from rclpy.qos import DurabilityPolicy, HistoryPolicy, QoSProfile, ReliabilityPolicy
from sensor_msgs.msg import CompressedImage, Image


class PreviewFPS:
    """One-second rate of new frames submitted to the viewer, using monotonic time."""

    def __init__(self):
        self.started = None
        self.frames = deque()

    def record(self, now):
        if self.started is None:
            self.started = now
        self.frames.append(now)
        self._expire(now)

    def _expire(self, now):
        while self.frames and self.frames[0] <= now - 1.0:
            self.frames.popleft()

    def value(self, now):
        self._expire(now)
        if self.started is None or now <= self.started:
            return 0.0
        elapsed = now - self.started
        # The first frame establishes the clock; it is not a completed interval.
        if elapsed < 1.0:
            return max(0, len(self.frames) - 1) / elapsed
        return float(len(self.frames))


class PreviewFrameSlot:
    """One pending image, ordered by integer ROS stamp within a preview epoch.

    Zero stamps have no ordering information and pass in arrival order. A transport
    change or disjoint nonempty graph publisher-GID set begins a new epoch. Within
    an epoch, equal/older positive stamps are rejected before replacing the slot.

    A >=1 s backward jump also starts an epoch immediately. Smaller clock resets
    recover once no positive stamp has been accepted for 1 s (monotonic time).
    These are metadata-only recovery bounds, never a delay for normal frames.
    An old packet at either boundary is indistinguishable from a clock reset;
    ordering is therefore guaranteed within an epoch, not across these resets.
    """

    BACKWARD_JUMP_NS = 1_000_000_000
    RESET_AFTER_SECONDS = 1.0

    def __init__(self):
        self.ready = threading.Event()
        self._lock = threading.Lock()
        self._pending = None
        self._endpoint = None
        self._publisher_gids = frozenset()
        self._newest_stamp_ns = None
        self._last_positive_at = None

    def set_context(self, endpoint, publisher_gids):
        """Use the graph's whole publisher set, never individual packet GIDs."""
        publisher_gids = frozenset(publisher_gids)
        with self._lock:
            changed = endpoint != self._endpoint
            restarted = (publisher_gids and self._publisher_gids and
                         publisher_gids.isdisjoint(self._publisher_gids))
            if changed or restarted:
                self._pending = None
                self.ready.clear()
                self._newest_stamp_ns = None
                self._last_positive_at = None
            if changed or publisher_gids:
                # Keep the last nonempty set through temporary graph absence.
                self._publisher_gids = publisher_gids
            self._endpoint = endpoint

    def offer(self, message, endpoint, now=None):
        """Accept immediately or discard; retain at most one undecoded image."""
        if now is None:
            now = time.monotonic()
        stamp = message.header.stamp
        stamp_ns = int(stamp.sec) * 1_000_000_000 + int(stamp.nanosec)
        with self._lock:
            if endpoint != self._endpoint:
                return False
            if stamp_ns > 0:
                if self._newest_stamp_ns is not None and stamp_ns <= self._newest_stamp_ns:
                    jumped_back = self._newest_stamp_ns - stamp_ns >= self.BACKWARD_JUMP_NS
                    epoch_stalled = now - self._last_positive_at >= self.RESET_AFTER_SECONDS
                    if not (jumped_back or epoch_stalled):
                        return False
                self._newest_stamp_ns = stamp_ns
                self._last_positive_at = now
            self._pending = (message, endpoint)
            self.ready.set()
            return True

    def take(self):
        with self._lock:
            pending = self._pending
            self._pending = None
            self.ready.clear()
            return pending


def draw_preview_fps(preview, fps):
    """Draw in display coordinates, including when the decoded array is read-only."""
    if not preview.flags.writeable:
        preview = preview.copy()
    right = preview.shape[1] - 12
    left = right - 190
    cv2.rectangle(preview, (left - 8, 8), (right, 46), (0, 0, 0), -1)
    cv2.putText(preview, f'FPS: {fps:.1f}', (left, 36),
                cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 0), 2, cv2.LINE_AA)
    return preview


def fit_preview(image):
    """Fit decoded pixels inside 1280x720 without changing their aspect ratio."""
    height, width = image.shape[:2]
    scale = min(1280 / width, 720 / height)
    content_width = max(1, min(1280, round(width * scale)))
    content_height = max(1, min(720, round(height * scale)))
    left, top = (1280 - content_width) // 2, (720 - content_height) // 2
    if (width, height) == (1280, 720):
        return image, (content_width, content_height, left, top)
    resized = cv2.resize(image, (content_width, content_height),
                         interpolation=cv2.INTER_AREA if scale < 1 else cv2.INTER_LINEAR)
    preview = np.zeros((720, 1280, 3), dtype=np.uint8)
    preview[top:top + content_height, left:left + content_width] = resized
    return preview, (content_width, content_height, left, top)


def window_is_open(title):
    try:
        visible = cv2.getWindowProperty(title, cv2.WND_PROP_VISIBLE)
        if visible >= 0:
            return visible > 0
        # OpenCV 4.5 GTK returns -1 for unsupported visibility queries.
        # AUTOSIZE is supported there: 0 is a normal window, -1 is a missing window.
        return cv2.getWindowProperty(title, cv2.WND_PROP_AUTOSIZE) >= 0
    except cv2.error:
        return False


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('topic', nargs='?', default='/image_raw')
    parser.add_argument('--check', action='store_true', help='Decode one frame without opening a window')
    parser.add_argument('--timeout', type=float, default=10.0, help='Seconds to wait for the first image')
    parser.add_argument('--transport', choices=('auto', 'raw', 'compressed'), default='auto',
                        help='Prefer an available compressed publisher (default), or force a transport')
    args = parser.parse_args()
    if not math.isfinite(args.timeout) or args.timeout <= 0:
        parser.error('--timeout must be a positive finite number')
    topic = args.topic.rstrip('/')
    direct_compressed = topic.endswith('/compressed')
    if direct_compressed and args.transport == 'raw':
        parser.error('--transport raw requires a topic without the /compressed suffix')
    compressed_topic = topic if direct_compressed else topic + '/compressed'
    auto_transport = args.transport == 'auto' and not direct_compressed
    # Small preview operations suffer from OpenCV's default worker-pool overhead.
    cv2.setNumThreads(1)
    rclpy.init()
    node = rclpy.create_node('direct_image_viewer')
    bridge = CvBridge()
    frame_slot = PreviewFrameSlot()
    receiver_error = []
    subscription = None
    selection = None
    window_open = False
    title = 'ROS image: ' + args.topic + ' (Q / Esc to close)'
    qos = QoSProfile(history=HistoryPolicy.KEEP_LAST, depth=1,
                     reliability=ReliabilityPolicy.BEST_EFFORT,
                     durability=DurabilityPolicy.VOLATILE)

    def select_transport():
        nonlocal subscription, selection
        if auto_transport:
            compressed_publishers = node.get_publishers_info_by_topic(compressed_topic)
            raw_publishers = node.get_publishers_info_by_topic(topic)
            if any(info.topic_type == 'sensor_msgs/msg/CompressedImage'
                   for info in compressed_publishers):
                endpoint = (compressed_topic, 'compressed')
            elif any(info.topic_type == 'sensor_msgs/msg/Image' for info in raw_publishers):
                endpoint = (topic, 'raw')
            else:
                return
        else:
            endpoint = ((compressed_topic, 'compressed') if direct_compressed or
                        args.transport == 'compressed' else (topic, 'raw'))
            if endpoint[1] == 'compressed':
                compressed_publishers = node.get_publishers_info_by_topic(endpoint[0])
            else:
                raw_publishers = node.get_publishers_info_by_topic(endpoint[0])
        message_type_name = ('sensor_msgs/msg/CompressedImage' if endpoint[1] == 'compressed'
                             else 'sensor_msgs/msg/Image')
        publishers = compressed_publishers if endpoint[1] == 'compressed' else raw_publishers
        publisher_gids = {bytes(info.endpoint_gid) for info in publishers
                          if info.topic_type == message_type_name and any(info.endpoint_gid)}
        frame_slot.set_context(endpoint, publisher_gids)
        if endpoint == selection:
            return
        # Graph polling and callbacks share one executor. Destroy before creating
        # the replacement so auto never keeps both large streams subscribed.
        if subscription is not None:
            node.destroy_subscription(subscription)
        selection = endpoint

        def on_image(message):
            # Reject late/duplicate stamps before decode or pending-slot overwrite.
            # Decoding and all GUI work stay on the main thread.
            frame_slot.offer(message, endpoint)

        message_type = CompressedImage if endpoint[1] == 'compressed' else Image
        subscription = node.create_subscription(message_type, endpoint[0], on_image, qos)
        node.get_logger().info(f'Subscribed to {endpoint[0]} ({endpoint[1]})')

    select_transport()
    # Forced transports also observe publisher restarts; no extra image subscription.
    discovery_timer = node.create_timer(0.1, select_transport)
    executor = SingleThreadedExecutor()
    executor.add_node(node)

    def receive_images():
        try:
            executor.spin()
        except ExternalShutdownException:
            pass
        except Exception as error:
            receiver_error.append(error)
            frame_slot.ready.set()

    receiver = threading.Thread(target=receive_images, name='image-receiver', daemon=True)
    receiver.start()
    node.get_logger().info('Waiting for ' + args.topic)
    deadline = time.monotonic() + args.timeout
    decoded_any = False
    last_conversion_error = float('-inf')
    fps_counter = PreviewFPS()
    display_preview = None
    displayed_fps = 0.0
    last_fps_update = float('-inf')
    try:
        while rclpy.ok():
            new_display_frame = False
            frame_slot.ready.wait(timeout=0.01)
            received = frame_slot.take()
            if receiver_error:
                raise RuntimeError('Image receiver failed') from receiver_error[0]
            if received is not None:
                message, endpoint = received
                try:
                    if endpoint[1] == 'compressed':
                        encoded = np.frombuffer(message.data, dtype=np.uint8)
                        # Only JPEG and PNG are valid for the requested transport.
                        signature = bytes(encoded[:8])
                        if not (signature.startswith(b'\xff\xd8') or
                                signature == b'\x89PNG\r\n\x1a\n'):
                            raise ValueError('Expected a JPEG or PNG packet')
                        latest = cv2.imdecode(encoded, cv2.IMREAD_COLOR)
                        if latest is None or latest.size == 0:
                            raise ValueError('JPEG/PNG decoding produced no pixels')
                        encoding = message.format
                    else:
                        latest = bridge.imgmsg_to_cv2(message, desired_encoding='bgr8')
                        encoding = message.encoding
                    if latest.ndim != 3 or latest.shape[2] != 3 or not latest.size:
                        raise ValueError('Decoded image is not a nonempty BGR image')
                    preview, (width, height, left, top) = fit_preview(latest)
                except Exception as error:
                    if time.monotonic() - last_conversion_error >= 1:
                        node.get_logger().error(f'Image conversion failed: {error}')
                        last_conversion_error = time.monotonic()
                else:
                    decoded_any = True
                    dimensions = (f'source={latest.shape[1]}x{latest.shape[0]}, '
                                  f'preview={preview.shape[1]}x{preview.shape[0]}, '
                                  f'content={width}x{height} offset={left},{top}')
                    if args.check:
                        print(f'OK: {endpoint[0]}, {dimensions}, '
                              f'{encoding} -> BGR, shape={preview.shape}')
                        return
                    if not window_open:
                        cv2.namedWindow(title, cv2.WINDOW_NORMAL)
                        cv2.resizeWindow(title, 1280, 720)
                        window_open = True
                        node.get_logger().info(
                            f'Displaying {endpoint[0]}: {dimensions}; '
                            'press Q / Esc or close the window to exit')
                    display_preview = preview
                    fps_counter.record(time.monotonic())
                    new_display_frame = True
            if window_open:
                now = time.monotonic()
                refresh_fps = now - last_fps_update >= 0.25
                if refresh_fps:
                    displayed_fps = fps_counter.value(now)
                    last_fps_update = now
                if new_display_frame or refresh_fps:
                    display_preview = draw_preview_fps(display_preview, displayed_fps)
                    cv2.imshow(title, display_preview)
                if cv2.waitKey(1) & 0xFF in (ord('q'), ord('Q'), 27):
                    break
                if not window_is_open(title):
                    break
            if not decoded_any and time.monotonic() >= deadline:
                raise RuntimeError(
                    f'No valid image received on {args.topic}; keep the camera launch running')
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    except RuntimeError:
        # A signal may shut down rclpy while it is converting a received image.
        if rclpy.ok():
            raise
    finally:
        if window_open:
            cv2.destroyAllWindows()
        if discovery_timer is not None:
            node.destroy_timer(discovery_timer)
        executor.shutdown()
        receiver.join()
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
