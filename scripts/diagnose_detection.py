#!/usr/bin/env python3
"""Read-only detection diagnostics, with optional camera and TF snapshots."""

import argparse
from collections import Counter, OrderedDict
from datetime import datetime
import json
import math
from pathlib import Path
import time

import rclpy
from rcl_interfaces.srv import GetParameters
from rclpy.qos import qos_profile_sensor_data
from rm_interfaces.msg import Armors, DebugArmors
from rosidl_runtime_py.convert import message_to_ordereddict

try:
    from rm_interfaces.msg import TrackerDiagnostics
except ImportError:
    TrackerDiagnostics = None

try:
    from rm_interfaces.msg import PipelineTiming
except ImportError:
    PipelineTiming = None


TIMING_TOPICS = {
    '/camera_driver/timing': '相机取流',
    '/armor_detector/timing': '检测与结果发布',
    '/armor_detector/preview_timing': '异步预览',
}
TIMING_LABELS = {
    'sdk_wait_ms': 'SDK取帧调用等待', 'pixel_convert_ms': '像素转换',
    'image_publish_ms': '图像发布调用', 'tf_ms': 'TF查询',
    'detect_ms': '预处理、分类及二维关联', 'pnp_ms': 'PnP',
    'armors_publish_ms': 'Armors发布调用',
    'callback_to_result_ms': '图像回调至结果发布',
    'result_frame_age_ms': '结果发布时的图像帧龄',
    'queue_wait_ms': '预览队列等待', 'render_ms': '预览绘制及缩放',
    'preview_frame_age_ms': '预览发布后的图像帧龄',
}


def timing_snapshot(msg):
    """Keep one timing window; tolerate unknown labels and malformed arrays."""
    labels = list(msg.labels)
    arrays = {name: list(getattr(msg, name)) for name in ('mean_ms', 'p95_ms', 'max_ms')}
    errors = []
    if any(len(values) != len(labels) for values in arrays.values()):
        errors.append('计时标签与数值数组长度不一致')
    metrics = []
    for index, label in enumerate(labels):
        row = {'label': label, 'label_zh': TIMING_LABELS.get(label, label)}
        for name, values in arrays.items():
            value = values[index] if index < len(values) else None
            if value is None or not math.isfinite(value) or value < 0:
                errors.append(f'{label}.{name}缺失或不是非负有限毫秒数')
                value = None
            row[name] = value
        metrics.append(row)
    window = msg.window_seconds
    if not math.isfinite(window) or window < 0:
        errors.append('窗口时长无效')
        window = None
    return {
        'stage': msg.stage, 'sample_count': msg.sample_count,
        'window_seconds': window, 'metrics': metrics,
        'replaced_frames': msg.replaced_frames,
        'stamp': {'sec': msg.header.stamp.sec, 'nanosec': msg.header.stamp.nanosec},
        'frame_id': msg.header.frame_id, 'errors': errors,
    }


REJECTION_REASONS = {
    1: 'no_classifier',
    2: 'classifier_rejected',
    3: 'low_confidence',
    4: 'unlisted_number',
    5: 'invalid_geometry',
    6: 'aspect_too_small',
    7: 'aspect_too_large',
    8: 'fill_too_small',
    9: 'fill_too_large',
    10: 'registration_failed',
}
COARSE_REJECTIONS = (
    'small_area', 'large_area', 'short_side', 'boundary', 'axis_aspect',
    'candidate_limit', 'invalid_contour',
)
STAGE_FIELDS = (
    'foreground_components', 'classified_candidates', 'filtered_candidates',
    'selected_candidates', 'pose_outputs',
)
SELECTION_REASONS = {
    0: 'bypassed', 1: 'selected', 2: 'confirming', 3: 'no_candidates',
    4: 'invalid_candidates', 5: 'association_rejected', 6: 'ambiguous',
    7: 'invalid_context',
}
SELECTION_LABELS = {
    'bypassed': '选择器关闭', 'selected': '本帧目标已输出', 'confirming': '首次确认中',
    'no_candidates': '无候选', 'invalid_candidates': '候选坐标或类型无效',
    'association_rejected': '位置、尺度或角点关联拒绝', 'ambiguous': '候选歧义',
    'invalid_context': '时间戳或图像上下文异常',
}
TRACKER_REASONS = {
    0: 'no_input', 1: 'initializing', 2: 'confirming', 3: 'matched',
    4: 'no_same_id', 5: 'position_gate', 6: 'yaw_gate', 7: 'armor_jump',
    8: 'invalid_time', 9: 'gap_reset', 10: 'tf_error', 11: 'input_filtered',
    12: 'timeout',
}
TRACKER_STATES = {0: 'lost', 1: 'detecting', 2: 'tracking', 3: 'temporary_loss'}
STAGE_LABELS = {
    'no_foreground': '无数字前景', 'coarse_filters': '连通域粗筛拒绝',
    'classification': '数字分类未通过', 'candidate_filters': '类别或轮廓过滤拒绝',
    'temporal_confirmation': '首次连续确认中',
    'association_rejected': '二维位置、尺度或角点关联拒绝',
    'association_ambiguous': '二维候选歧义',
    'selection_invalid_candidates': '二维候选无效',
    'selection_invalid_context': '二维时间戳或图像上下文异常',
    'selection_no_candidates': '二维无可关联候选',
    'temporal_confirmation_or_association': '旧版二维确认或关联未输出',
    'pose_unavailable': '标定或尺寸条件导致PnP不可用',
    'pose_filtering': '二维已有框，但PnP未输出位姿', 'pose_output': 'PnP已有位姿',
}
TRACKER_LABELS = {
    'no_input': '无PnP输入', 'initializing': '三维初始化',
    'confirming': '三维首次确认中', 'matched': '三维测量匹配',
    'no_same_id': '三维目标编号不匹配', 'position_gate': '三维位置门限拒绝',
    'yaw_gate': '三维角度门限拒绝', 'armor_jump': '换板状态调整',
    'invalid_time': '时间戳异常', 'gap_reset': '长时间间隔重置',
    'tf_error': '坐标转换失败', 'input_filtered': '三维输入类型、高度或数值过滤',
    'timeout': '三维跟踪超时',
}
PAIR_LABELS = {
    'paired_frames': '相同图像时间戳配对帧数',
    '2d_selected_but_pnp_filtered': '二维已输出但PnP拒绝',
    '2d_selected_but_pose_unavailable': '二维已输出但PnP不可用',
    'pnp_output_backend_matched': 'PnP已有位姿且三维匹配成功',
    'pnp_output_backend_initializing_or_confirming': 'PnP已有位姿且三维正在首次确认',
    'pnp_output_backend_armor_jump': 'PnP已有位姿且三维处理换板',
    'pnp_output_but_backend_rejected': 'PnP已有位姿但三维未匹配',
    'backend_prediction_only': '三维仅预测、没有本帧测量更新',
    'backend_resumed': '三维短时丢失后已续接',
}


def parameter_value(value):
    fields = {
        1: 'bool_value', 2: 'integer_value', 3: 'double_value', 4: 'string_value',
        5: 'byte_array_value', 6: 'bool_array_value', 7: 'integer_array_value',
        8: 'double_array_value', 9: 'string_array_value',
    }
    field = fields.get(value.type)
    if field is None:
        return None
    result = getattr(value, field)
    return list(result) if value.type >= 5 else result


def frame_stage(msg):
    """Describe the first empty stage; this is not a ground-truth target label."""
    if msg.foreground_components == 0:
        return 'no_foreground'
    if not msg.data:
        return 'coarse_filters'
    if msg.classified_candidates == 0:
        return 'classification'
    if msg.filtered_candidates == 0:
        return 'candidate_filters'
    if msg.selected_candidates == 0:
        return {
            2: 'temporal_confirmation', 3: 'selection_no_candidates',
            4: 'selection_invalid_candidates', 5: 'association_rejected',
            6: 'association_ambiguous', 7: 'selection_invalid_context',
        }.get(getattr(msg, 'selection_status', None), 'temporal_confirmation_or_association')
    if not msg.pose_available:
        return 'pose_unavailable'
    return 'pose_filtering' if msg.pose_outputs == 0 else 'pose_output'


class TrackingPairs:
    """Pair scalar summaries by image stamp, with bounded out-of-order storage."""

    def __init__(self, capacity=128):
        self.capacity = capacity
        self.detector = OrderedDict()
        self.tracker = OrderedDict()
        self.completed = OrderedDict()
        self.counts = Counter()
        self.backend_rejections = Counter()
        self.evicted = Counter()

    def add(self, source, msg):
        stamp = msg.header.stamp
        key = (stamp.sec, stamp.nanosec)
        if key in self.completed:
            return
        pending = self.detector if source == 'detector' else self.tracker
        if source == 'detector':
            pending[key] = (msg.selected_candidates, msg.pose_outputs, msg.pose_available)
        else:
            pending[key] = (msg.reason, msg.state, msg.measurement_matched,
                            msg.resumed, msg.prediction_only)
        while len(pending) > self.capacity:
            pending.popitem(last=False)
            self.evicted[source] += 1
        if key not in self.detector or key not in self.tracker:
            return
        selected, poses, pose_available = self.detector.pop(key)
        reason, state, matched, resumed, predicted = self.tracker.pop(key)
        self.completed[key] = True
        while len(self.completed) > self.capacity:
            self.completed.popitem(last=False)
        self.counts['paired_frames'] += 1
        if selected and not poses:
            self.counts['2d_selected_but_pnp_filtered' if pose_available else
                        '2d_selected_but_pose_unavailable'] += 1
        if poses:
            if matched:
                self.counts['pnp_output_backend_matched'] += 1
            elif reason in (1, 2, 9, 12) and state in (0, 1):
                self.counts['pnp_output_backend_initializing_or_confirming'] += 1
            elif reason == 7:
                self.counts['pnp_output_backend_armor_jump'] += 1
            else:
                self.counts['pnp_output_but_backend_rejected'] += 1
                self.backend_rejections[TRACKER_REASONS.get(reason, 'unknown')] += 1
        if predicted:
            self.counts['backend_prediction_only'] += 1
        if resumed:
            self.counts['backend_resumed'] += 1

    def report(self):
        return {
            'counts': dict(self.counts),
            'counts_zh': {PAIR_LABELS.get(key, key): value for key, value in self.counts.items()},
            'backend_rejection_reasons': dict(self.backend_rejections),
            'unpaired_buffered': {'detector': len(self.detector), 'tracker': len(self.tracker)},
            'unpaired_evicted': dict(self.evicted),
            'buffer_capacity_per_source': self.capacity,
            'note': '仅相同图像时间戳配对；三维已转换为odom，frame_id可与相机不同。'
                    '未配对或未收到后端消息不代表后端成功。',
        }


class FailureSamples:
    """Bounded raw/debug matching; pixels are decoded only for selected failures."""

    def __init__(self, limit, bridge):
        self.limit = limit
        self.bridge = bridge
        self.raw = OrderedDict()
        self.debug = OrderedDict()
        self.images = {}
        self.records = []
        self.errors = []
        self.stage_counts = Counter()
        self.last_sample = float('-inf')
        self.reference = None

    def add(self, topic, msg):
        if not self.limit or len(self.records) >= self.limit:
            return
        key = (msg.header.stamp.sec, msg.header.stamp.nanosec)
        pending = self.raw if topic == '/image_raw' else self.debug
        pending[key] = msg
        while len(pending) > 12:
            pending.popitem(last=False)
        if key not in self.raw or key not in self.debug:
            return
        raw, debug = self.raw.pop(key), self.debug.pop(key)
        if raw.header.frame_id != debug.header.frame_id:
            return
        stamp = key[0] + key[1] * 1e-9
        accepted = [item for item in debug.data if item.accepted]
        if accepted:
            target = max(accepted, key=lambda item: item.confidence)
            self.reference = (stamp, target.center_x, target.area)
        if self.reference is None:
            return
        last_stamp, last_x, last_area = self.reference
        # Require a recently observed target near this candidate. A background
        # seen before the digit enters, or long after it leaves, is not useful.
        if not 0 <= stamp - last_stamp <= 1.0:
            return
        nearby = [item for item in debug.data
                  if item.area >= max(200, last_area * 0.10) and
                  abs(item.center_x - last_x) <= max(48, math.sqrt(last_area) * 1.5)]
        stage = frame_stage(debug)
        now = time.monotonic()
        # Empty/dark scenes and tiny isolated noise cannot establish a target
        # failure. Keep these in counters, not the limited image sample budget.
        if (stage in ('no_foreground', 'pose_output') or
                not nearby or
                self.stage_counts[stage] >= 2 or now - self.last_sample < 0.25):
            return
        try:
            frame = self.bridge.imgmsg_to_cv2(raw, desired_encoding='bgr8')
        except Exception as error:
            self.errors.append(str(error))
            return
        name = f'failure_{len(self.records):02d}_{stage}.png'
        self.images[name] = frame.copy()
        self.records.append({'image': name, 'stage': stage,
                             'stamp': message_to_ordereddict(raw.header.stamp),
                             'debug': message_to_ordereddict(debug)})
        self.stage_counts[stage] += 1
        self.last_sample = now
        if len(self.records) >= self.limit:
            self.raw.clear()
            self.debug.clear()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--seconds', type=float, default=12.0)
    parser.add_argument('--output', type=Path)
    parser.add_argument('--counters-only', action='store_true',
                        help='只收集检测阶段和拒绝原因；不订阅、解码或保存图像，不监听TF')
    parser.add_argument('--failure-samples', type=int, default=0, metavar='N',
                        help='最多保存N张原图与同时间戳的失败阶段统计（0～12，每阶段最多2张）')
    args = parser.parse_args()
    if not 2 <= args.seconds <= 60:
        parser.error('--seconds must be between 2 and 60')
    if not 0 <= args.failure_samples <= 12:
        parser.error('--failure-samples must be between 0 and 12')
    if args.counters_only and args.failure_samples:
        parser.error('--failure-samples requires image capture; omit --counters-only')
    root = Path(__file__).resolve().parents[1]
    output = args.output or root / 'log' / ('detection_' + datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
    output.mkdir(parents=True, exist_ok=True)

    rclpy.init()
    node = rclpy.create_node('detection_readonly_diagnosis')
    buffer = listener = bridge = None
    if not args.counters_only:
        import cv2
        from cv_bridge import CvBridge
        from rclpy.time import Time
        from roborts_msgs.msg import Rpy
        from sensor_msgs.msg import Image
        from tf2_ros import Buffer, TransformListener

        buffer = Buffer()
        listener = TransformListener(buffer, node)
        bridge = CvBridge()
    failure_samples = FailureSamples(args.failure_samples, bridge)
    counts, candidates, classified, accepted, detected = [Counter() for _ in range(5)]
    stage_totals, rejection_reasons, pose_status, stage_drop_frames = [Counter() for _ in range(4)]
    selection_reasons, selection_totals = Counter(), Counter()
    tracker_reasons, tracker_states, tracker_totals = Counter(), Counter(), Counter()
    tracker_ranges = {}
    tracking_pairs = TrackingPairs()
    pipeline_timings = {}
    timing_received_at = {}
    structured_frames = 0
    metric_ranges = {}
    numbers = Counter()
    latest = {}
    images = {}
    best_score = (-1, -1.0)
    last_image_sample = 0.0
    image_errors = []
    clients, futures = {}, {}
    parameter_names = {
        '/armor_detector': [
            'debug', 'detect_color', 'classifier_threshold', 'classifier_deskew', 'target_frame',
            'classifier_model', 'classifier_labels',
            'digit.color_seed_ratio', 'digit.color_close_kernel',
            'digit.foreground_mode', 'digit.value_min', 'digit.saturation_max',
            'digit.allowed_numbers', 'digit.min_number_aspect_ratio',
            'digit.max_number_aspect_ratio', 'digit.min_fill_ratio', 'digit.max_fill_ratio',
            'digit.min_area', 'digit.min_side',
            'selection.enabled', 'selection.max_targets', 'selection.motion_enabled',
            'selection.prediction_horizon',
            'selection.recovery_timeout', 'selection.lost_timeout',
            'selection.max_prediction_scale', 'selection.measurement_noise_px',
            'selection.acceleration_noise', 'selection.min_observations',
            'selection.confirm_time', 'selection.center_gate_px', 'selection.center_gate_scale',
        ],
        '/armor_solver': [
            'tracker.lost_time_thres', 'tracker.tracking_thres',
            'tracker.max_match_distance', 'tracker.max_match_yaw_diff',
            'tracker.max_prediction_gap',
        ],
    }
    if not args.counters_only:
        parameter_names['/camera_driver'] = ['exposure_time', 'gain']
    for name in parameter_names:
        clients[name] = node.create_client(GetParameters, name + '/get_parameters')

    def on_message(topic, msg):
        nonlocal best_score, last_image_sample, structured_frames
        counts[topic] += 1
        latest[topic] = msg
        if topic in TIMING_TOPICS:
            pipeline_timings[topic] = timing_snapshot(msg)
            timing_received_at[topic] = time.monotonic()
            return
        if topic in ('/image_raw', '/armor_detector/debug_armors') and hasattr(msg, 'header'):
            failure_samples.add(topic, msg)
        if topic == '/armor_detector/debug_armors':
            candidates[len(msg.data)] += 1
            filtered_count = sum(item.accepted for item in msg.data)
            accepted[filtered_count] += 1
            classified[getattr(msg, 'classified_candidates', filtered_count)] += 1
            stage_totals['frames'] += 1
            stage_totals['candidate_records'] += len(msg.data)
            if hasattr(msg, 'foreground_components'):
                structured_frames += 1
                for field in STAGE_FIELDS:
                    stage_totals[field] += getattr(msg, field, 0)
                for reason in COARSE_REJECTIONS:
                    rejection_reasons['coarse_' + reason] += getattr(msg, 'rejected_' + reason, 0)
                pose_status['available_frames' if msg.pose_available else 'unavailable_frames'] += 1
                stage_drop_frames[frame_stage(msg)] += 1
                tracking_pairs.add('detector', msg)
                if hasattr(msg, 'selection_status'):
                    selection_reasons[SELECTION_REASONS.get(msg.selection_status, 'unknown')] += 1
                    selection_totals['diagnostic_frames'] += 1
                    for field in ('prediction_used', 'resumed', 'lock_retained'):
                        selection_totals[field + '_frames'] += bool(
                            getattr(msg, 'selection_' + field, False))
                    for field in ('valid_candidates', 'association_rejections'):
                        selection_totals[field] += getattr(msg, 'selection_' + field, 0)
            else:
                stage_totals['filtered_candidates'] += filtered_count
            for item in msg.data:
                reason = getattr(item, 'rejection_reason', 0)
                if not item.accepted:
                    rejection_reasons[REJECTION_REASONS.get(reason, 'unspecified_rejection')] += 1
                # Record geometry only after classification passes, so low-score
                # background candidates cannot dominate these ranges.
                if item.accepted or reason in (5, 6, 7, 8, 9, 10):
                    for field in ('aspect_ratio', 'fill_ratio'):
                        value = getattr(item, field, 0.0)
                        if math.isfinite(value) and value > 0:
                            bounds = metric_ranges.setdefault(
                                field, {'min': value, 'max': value, 'samples': 0})
                            bounds['min'] = min(bounds['min'], value)
                            bounds['max'] = max(bounds['max'], value)
                            bounds['samples'] += 1
        elif topic == '/armor_detector/armors':
            detected[len(msg.armors)] += 1
            numbers.update(item.number for item in msg.armors)
        elif topic == '/armor_solver/debug_tracking':
            tracker_reasons[TRACKER_REASONS.get(msg.reason, 'unknown')] += 1
            tracker_states[TRACKER_STATES.get(msg.state, 'unknown')] += 1
            tracker_totals['frames'] += 1
            for field in ('input_armors', 'valid_armors', 'rejected_type',
                          'rejected_height', 'rejected_invalid'):
                tracker_totals[field] += getattr(msg, field)
            for field in ('measurement_matched', 'resumed', 'prediction_only'):
                tracker_totals[field + '_frames'] += bool(getattr(msg, field))
            for field in ('dt', 'since_last_match', 'position_residual', 'yaw_residual'):
                value = getattr(msg, field)
                if math.isfinite(value) and value >= 0:
                    bounds = tracker_ranges.setdefault(field, {'min': value, 'max': value})
                    bounds['min'] = min(bounds['min'], value)
                    bounds['max'] = max(bounds['max'], value)
            tracking_pairs.add('tracker', msg)
        elif topic == '/image_raw' and time.monotonic() - last_image_sample >= 0.15:
            last_image_sample = time.monotonic()
            try:
                bgr = bridge.imgmsg_to_cv2(msg, desired_encoding='bgr8')
                gray = cv2.cvtColor(bgr, cv2.COLOR_BGR2GRAY)
                # Retain a frame containing bright features even if the target moves away later.
                score = (int(cv2.countNonZero(cv2.threshold(gray, 90, 255, cv2.THRESH_BINARY)[1])),
                         float(gray.mean()))
                images.setdefault('raw_first.png', bgr.copy())
                if score > best_score:
                    best_score = score
                    images['raw_brightest.png'] = bgr.copy()
            except Exception as error:
                image_errors.append(str(error))

    subscriptions = []
    topics = {
        '/armor_detector/armors': Armors,
        '/armor_detector/debug_armors': DebugArmors,
    }
    if TrackerDiagnostics is not None:
        topics['/armor_solver/debug_tracking'] = TrackerDiagnostics
    if PipelineTiming is not None:
        topics.update({topic: PipelineTiming for topic in TIMING_TOPICS})
    if not args.counters_only:
        topics.update({
            '/image_raw': Image,
            '/armor_detector/result_img': Image,
            '/armor_detector/binary_img': Image,
            '/recive_angle_': Rpy,
        })
    for topic, msg_type in topics.items():
        subscriptions.append(node.create_subscription(
            msg_type, topic, lambda msg, topic=topic: on_message(topic, msg), qos_profile_sensor_data))
    mode = '仅统计，不采集图像或TF' if args.counters_only else '图像、TF和检测统计'
    print(f'采集 {args.seconds:g} 秒（{mode}）。请让数字清晰保持在相机视野内。', flush=True)
    start = time.monotonic()
    while rclpy.ok() and time.monotonic() - start < args.seconds:
        for name, client in clients.items():
            if name not in futures and client.service_is_ready():
                request = GetParameters.Request()
                request.names = parameter_names[name]
                futures[name] = client.call_async(request)
        rclpy.spin_once(node, timeout_sec=0.02)

    report = {
        'duration_seconds': time.monotonic() - start,
        'counters_only': args.counters_only,
        'message_counts': dict(counts),
        'digit_candidates_per_frame': dict(candidates),
        'classified_digits_per_frame': dict(classified),
        'filtered_digits_per_frame': dict(accepted),
        'stage_totals': dict(stage_totals),
        'rejection_reasons': {name: count for name, count in rejection_reasons.items() if count},
        'pose_status': dict(pose_status),
        'stage_drop_frames': dict(stage_drop_frames),
        'stage_drop_frames_zh': {STAGE_LABELS.get(key, key): value
                                 for key, value in stage_drop_frames.items()},
        'selection_reasons': dict(selection_reasons),
        'selection_reasons_zh': {SELECTION_LABELS.get(key, key): value
                                  for key, value in selection_reasons.items()},
        'selection_totals': dict(selection_totals),
        'tracker_reasons': dict(tracker_reasons),
        'tracker_reasons_zh': {TRACKER_LABELS.get(key, key): value
                              for key, value in tracker_reasons.items()},
        'tracker_states': dict(tracker_states),
        'tracker_totals': dict(tracker_totals),
        'tracker_metric_ranges': tracker_ranges,
        'same_stamp_pipeline': tracking_pairs.report(),
        'pipeline_timings': {
            topic: dict(window, source_zh=TIMING_TOPICS[topic],
                        received_age_seconds=time.monotonic() - timing_received_at[topic])
            for topic, window in pipeline_timings.items()
        },
        'timing_missing_topics': [topic for topic in TIMING_TOPICS if topic not in pipeline_timings],
        'timing_note': (
            '每个主题只保存最近一个低频汇总窗口；mean/max统计该窗口，P95使用最近最多256个样本。'
            'detect_ms包含预处理、数字分类和二维关联，不是单独LeNet耗时。'
            'SDK等待含等待下一帧，不等于曝光或传感器传输延迟。'
            '当前图像header在像素转换后赋值，result/preview帧龄不含取帧等待、转换和曝光。'
            '图像publish耗时包含该发布调用中的编码/传输开销，不含查看器解码和GUI；'
            '这些指标不能当作曝光到屏幕的端到端延迟。'),
        'classified_candidate_metric_ranges': metric_ranges,
        'structured_diagnostic_frames': structured_frames,
        'failure_samples': failure_samples.records,
        'failure_sample_errors': failure_samples.errors,
        'failure_sampling_target_seen': failure_samples.reference is not None,
        'diagnostic_note': (
            '阶段计数来自同帧DebugArmors；拒绝数统计候选，不能直接当作目标漏检率。'
            if structured_frames else
            '未收到新格式阶段统计；请确认debug已开启并重启已编译的检测器。'
            '旧格式的classified_digits_per_frame仅能回退为过滤通过数，拒绝原因不可用。'),
        'final_armors_per_frame': dict(detected),
        'detected_numbers': dict(numbers),
        'parameters': {}, 'images': {}, 'tf': {}, 'publishers': {},
        'image_errors': image_errors,
    }
    for name, future in futures.items():
        if future.done() and future.exception() is None:
            values = future.result().values
            report['parameters'][name] = {
                key: parameter_value(value)
                for key, value in zip(parameter_names[name], values)
            }
    threshold = report['parameters'].get('/armor_detector', {}).get('digit.value_min', 75)
    if not isinstance(threshold, (int, float)):
        threshold = 75
    for topic, filename in [('/image_raw', 'raw_latest.png'),
                            ('/armor_detector/result_img', 'result_latest.png'),
                            ('/armor_detector/binary_img', 'binary_latest.png')]:
        if topic in latest:
            try:
                msg = latest[topic]
                images[filename] = bridge.imgmsg_to_cv2(
                    msg, desired_encoding='mono8' if msg.encoding == 'mono8' else 'bgr8')
                report['images'][topic] = {
                    'frame_id': msg.header.frame_id,
                    'stamp': message_to_ordereddict(msg.header.stamp),
                    'encoding': msg.encoding, 'width': msg.width, 'height': msg.height,
                    'file': filename,
                }
            except Exception as error:
                image_errors.append(str(error))
    images.update(failure_samples.images)
    for filename, frame in images.items():
        cv2.imwrite(str(output / filename), frame)
        if filename.startswith('raw_'):
            gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
            report[filename] = {
                'gray_max': int(gray.max()), 'gray_mean': float(gray.mean()),
                'pixels_above_binary_threshold': int(cv2.countNonZero(
                    cv2.threshold(gray, threshold, 255, cv2.THRESH_BINARY)[1])),
            }
    raw = latest.get('/image_raw')
    if raw is not None and buffer is not None:
        for label, stamp in [('latest', Time()), ('image_stamp', Time.from_msg(raw.header.stamp))]:
            try:
                report['tf'][label] = message_to_ordereddict(buffer.lookup_transform(
                    'odom', raw.header.frame_id, stamp))
            except Exception as error:
                report['tf'][label] = {'error': str(error)}
    publisher_topics = list(topics)
    # Query the graph even if the local environment lacks the new message type.
    if '/armor_solver/debug_tracking' not in publisher_topics:
        publisher_topics.append('/armor_solver/debug_tracking')
    for topic in TIMING_TOPICS:
        if topic not in publisher_topics:
            publisher_topics.append(topic)
    for topic in publisher_topics:
        report['publishers'][topic] = [
            {'node': endpoint.node_name, 'namespace': endpoint.node_namespace,
             'type': endpoint.topic_type}
            for endpoint in node.get_publishers_info_by_topic(topic)
        ]
    for topic in ['/recive_angle_', '/armor_detector/debug_armors', '/armor_detector/armors',
                  '/armor_solver/debug_tracking']:
        if topic in latest:
            report[topic] = message_to_ordereddict(latest[topic])
    warnings = []
    if not selection_totals['diagnostic_frames']:
        warnings.append('未收到新版二维关联原因字段；可能是旧节点尚未重启、debug关闭或无数据。')
    if TrackerDiagnostics is None:
        warnings.append('当前环境未安装TrackerDiagnostics；请编译rm_interfaces并重新加载环境。')
    elif not tracker_totals['frames']:
        warnings.append('未收到三维跟踪诊断；请检查后端节点、debug_tracking发布者及是否已重启新版。'
                        '不能据此判断三维全部通过。')
    if not tracking_pairs.counts['paired_frames']:
        warnings.append('没有相同时间戳的前后端诊断配对，暂不能判定PnP之后的具体丢失原因。')
    if PipelineTiming is None:
        warnings.append('当前环境未安装PipelineTiming；请编译rm_interfaces并重新加载环境。')
    elif report['timing_missing_topics']:
        warnings.append('未采集到部分阶段计时：' + '、'.join(
            TIMING_TOPICS[topic] for topic in report['timing_missing_topics']) +
            '；请运行超过2秒并确认新版节点已启动。预览计时需要打开预览订阅者，'
            '关闭相机时没有真实相机计时；缺数据不代表耗时为0。')
    report['diagnostic_warnings'] = warnings
    (output / 'summary.json').write_text(json.dumps(report, indent=2, ensure_ascii=False))
    print('收到消息：', dict(counts))
    print('每帧通过分类的数字：', dict(classified))
    print('每帧通过轮廓过滤的数字：', dict(accepted))
    print('各阶段总数：', dict(stage_totals))
    print('拒绝原因（候选计数）：', report['rejection_reasons'])
    print('各帧停止阶段：', report['stage_drop_frames_zh'])
    print('二维确认/关联原因（帧）：', report['selection_reasons_zh'])
    print('二维预测参与/短时续接（帧）：', report['selection_totals'])
    print('三维跟踪原因（帧）：', report['tracker_reasons_zh'])
    print('三维测量匹配/纯预测/续接（帧）：', report['tracker_totals'])
    print('同时间戳前后端配对：', report['same_stamp_pipeline']['counts_zh'])
    for topic, window in report['pipeline_timings'].items():
        print(f"分段计时：{window['source_zh']}，窗口{window['window_seconds']}秒，"
              f"{window['sample_count']}样本，累计替换{window['replaced_frames']}帧")
        for row in window['metrics']:
            print(f"  {row['label_zh']}：均值{row['mean_ms']} / P95 {row['p95_ms']} / "
                  f"最大{row['max_ms']} ms")
        for error in window['errors']:
            print('计时数据提示：', error)
    if report['pipeline_timings']:
        print(report['timing_note'])
    for warning in warnings:
        print('诊断提示：', warning)
    if args.failure_samples:
        print('已保存同帧失败图：', [item['image'] for item in failure_samples.records])
        if failure_samples.reference is None:
            print('采样期间尚未观察到有效数字：请先正对相机识别一次，再逐渐倾斜。')
    print(report['diagnostic_note'])
    print('每帧数字候选：', dict(candidates))
    print('每帧最终装甲板数：', dict(detected))
    print('识别数字：', dict(numbers))
    print('结果已保存：', output)
    node.destroy_node()
    rclpy.shutdown()


if __name__ == '__main__':
    main()
