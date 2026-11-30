#!/usr/bin/env python3
"""Exercise the auto-aim launch guard without starting any ROS nodes."""

import importlib.util
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile
import time
import unittest
from unittest.mock import patch

from launch import LaunchContext, LaunchDescription, LaunchService
from launch.actions import EmitEvent, OpaqueFunction
from launch.events import Shutdown


LAUNCH_PATH = Path(__file__).resolve().parents[1] / 'JF_vision/rm_bringup/launch/auto_aim.launch.py'
SPEC = importlib.util.spec_from_file_location('auto_aim_launch', LAUNCH_PATH)
AUTO_AIM = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(AUTO_AIM)


class AutoAimInstance(unittest.TestCase):
    def setUp(self):
        self.contexts = []
        # Isolate test locks from any real auto-aim launch owned by this user.
        self.test_uid = os.getuid() + 100000 + os.getpid()
        self.uid_patch = patch.object(AUTO_AIM.os, 'getuid', return_value=self.test_uid)
        self.uid_patch.start()
        self.env_patch = patch.dict(os.environ, {'ROS_DOMAIN_ID': '1'})
        self.env_patch.start()

    def tearDown(self):
        for context in self.contexts:
            guard = context.get_locals_as_dict().get(AUTO_AIM._INSTANCE_LOCK_KEY)
            if guard is not None:
                guard.close()
        self.env_patch.stop()
        self.uid_patch.stop()

    def context(self):
        context = LaunchContext()
        self.contexts.append(context)
        return context

    def test_second_context_rejected_and_release_allows_reacquisition(self):
        first, second = self.context(), self.context()
        actions = AUTO_AIM._acquire_instance(first)
        self.assertEqual(actions, [])
        self.assertFalse(first.locals.auto_aim_instance_socket.get_inheritable())
        with self.assertRaisesRegex(RuntimeError, r'already running.*ROS_DOMAIN_ID=1'):
            AUTO_AIM._acquire_instance(second)
        first.locals.auto_aim_instance_socket.close()
        AUTO_AIM._acquire_instance(second)

    def test_different_domain_can_run_in_parallel(self):
        AUTO_AIM._acquire_instance(self.context())
        os.environ['ROS_DOMAIN_ID'] = '2'
        AUTO_AIM._acquire_instance(self.context())

    def test_leading_zero_domain_is_same_domain(self):
        os.environ['ROS_DOMAIN_ID'] = '01'
        AUTO_AIM._acquire_instance(self.context())
        os.environ['ROS_DOMAIN_ID'] = '1'
        with self.assertRaisesRegex(RuntimeError, 'already running'):
            AUTO_AIM._acquire_instance(self.context())

    def test_default_domain_matches_explicit_zero(self):
        os.environ.pop('ROS_DOMAIN_ID', None)
        AUTO_AIM._acquire_instance(self.context())
        os.environ['ROS_DOMAIN_ID'] = '0'
        with self.assertRaisesRegex(RuntimeError, 'already running'):
            AUTO_AIM._acquire_instance(self.context())

    def test_invalid_domain_fails_clearly(self):
        os.environ['ROS_DOMAIN_ID'] = 'not-a-domain'
        with self.assertRaisesRegex(RuntimeError, 'ROS_DOMAIN_ID must be an integer'):
            AUTO_AIM._acquire_instance(self.context())

    def test_argument_inspection_does_not_acquire_lock(self):
        description = AUTO_AIM.generate_launch_description()
        description.get_launch_arguments()
        guards = [entity for entity in description.entities if isinstance(entity, OpaqueFunction)]
        self.assertEqual(len(guards), 1)
        AUTO_AIM._acquire_instance(self.context())

    def test_shutdown_event_keeps_socket_until_process_cleanup(self):
        service = LaunchService(noninteractive=True)
        service.include_launch_description(LaunchDescription([
            OpaqueFunction(function=AUTO_AIM._acquire_instance),
            EmitEvent(event=Shutdown(reason='instance guard test')),
        ]))
        self.assertEqual(service.run(), 0)
        with self.assertRaisesRegex(RuntimeError, 'already running'):
            AUTO_AIM._acquire_instance(self.context())
        service.context.locals.auto_aim_instance_socket.close()
        AUTO_AIM._acquire_instance(self.context())

    def test_relaunch_rejected_while_launch_children_are_stopping(self):
        # The child takes time to stop after SIGINT. Launch shutdown must keep
        # its guard throughout that interval, then release it on process exit.
        node_code = '''
import pathlib, signal, sys, time
directory = pathlib.Path(sys.argv[1])
def stop(signum, frame):
    (directory / 'stopping').touch()
    time.sleep(0.7)
    sys.exit(0)
signal.signal(signal.SIGINT, stop)
(directory / 'ready').touch()
while True:
    time.sleep(0.05)
'''
        launcher_code = '''
import importlib.util, sys
from launch import LaunchDescription, LaunchService
from launch.actions import ExecuteProcess, OpaqueFunction
spec = importlib.util.spec_from_file_location('auto_aim_child', sys.argv[1])
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
module.os.getuid = lambda: int(sys.argv[2])
service = LaunchService(noninteractive=True)
service.include_launch_description(LaunchDescription([
    OpaqueFunction(function=module._acquire_instance),
    ExecuteProcess(cmd=[sys.executable, '-c', sys.argv[3], sys.argv[4]], output='screen'),
]))
sys.exit(service.run())
'''
        with tempfile.TemporaryDirectory(prefix='auto-aim-instance-test-') as directory:
            with subprocess.Popen(
                [sys.executable, '-c', launcher_code, str(LAUNCH_PATH),
                 str(self.test_uid), node_code, directory],
                stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
            ) as child:
                def wait_for_marker(name):
                    deadline = time.monotonic() + 8
                    while not (Path(directory) / name).exists():
                        if child.poll() is not None or time.monotonic() > deadline:
                            self.fail('Child launch did not reach {}'.format(name))
                        time.sleep(0.01)
                try:
                    wait_for_marker('ready')
                    child.send_signal(signal.SIGINT)
                    wait_for_marker('stopping')
                    self.assertIsNone(child.poll())
                    with self.assertRaisesRegex(RuntimeError, 'already running'):
                        AUTO_AIM._acquire_instance(self.context())
                    _, errors = child.communicate(timeout=10)
                    self.assertEqual(child.returncode, 0, errors)
                finally:
                    if child.poll() is None:
                        child.send_signal(signal.SIGINT)
                        child.communicate(timeout=10)
        AUTO_AIM._acquire_instance(self.context())

    def test_kernel_releases_lock_after_child_exits_without_cleanup(self):
        code = '''
import importlib.util, os, sys
from launch import LaunchContext
spec = importlib.util.spec_from_file_location('auto_aim_child', sys.argv[1])
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
module.os.getuid = lambda: int(sys.argv[2])
context = LaunchContext()
module._acquire_instance(context)
print('acquired', flush=True)
sys.stdin.readline()
os._exit(0)
'''
        with subprocess.Popen(
            [sys.executable, '-c', code, str(LAUNCH_PATH), str(self.test_uid)],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            text=True,
        ) as child:
            try:
                self.assertEqual(child.stdout.readline().strip(), 'acquired')
                with self.assertRaisesRegex(RuntimeError, 'already running'):
                    AUTO_AIM._acquire_instance(self.context())
            finally:
                _, errors = child.communicate('\n', timeout=10)
            self.assertEqual(child.returncode, 0, errors)
        AUTO_AIM._acquire_instance(self.context())


if __name__ == '__main__':
    unittest.main(verbosity=2)
