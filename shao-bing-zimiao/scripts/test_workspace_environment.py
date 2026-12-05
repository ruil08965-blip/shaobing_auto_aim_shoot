#!/usr/bin/env python3
"""Regression checks for workspace relocation and environment loading."""

import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

from workspace_paths import prepare_build_paths, merge_commands, stale_build


SCRIPTS = Path(__file__).resolve().parent


class EnvironmentTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='auto aim 环境 ')
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        (self.root / 'scripts').mkdir()
        shutil.copy2(SCRIPTS / 'env_auto_aim.bash', self.root / 'scripts')

    def source(self, command, **variables):
        env = {k: v for k, v in os.environ.items() if k not in (
            'AMENT_PREFIX_PATH', 'CMAKE_PREFIX_PATH', 'LD_LIBRARY_PATH',
            'PYTHONPATH', 'ROS_LOG_DIR', 'FYT_LOG_DIR', 'AUTO_AIM_ROS_SETUP')}
        env.update(variables)
        return subprocess.run(
            ['bash', '--noprofile', '--norc', '-c',
             'source "$1/scripts/env_auto_aim.bash" || exit $?; ' + command,
             'bash', str(self.root)], cwd='/tmp', env=env,
            text=True, capture_output=True)

    def overlay(self):
        install = self.root / 'install'
        install.mkdir()
        (install / 'local_setup.bash').write_text('export AUTOAIM_TEST_OVERLAY=loaded\n')

    def test_missing_ros_setup_fails_instead_of_reporting_success(self):
        result = self.source('true', AUTO_AIM_ROS_SETUP=str(self.root / 'missing.bash'))
        self.assertNotEqual(result.returncode, 0, result.stderr)

    def test_missing_overlay_fails_with_rebuild_instruction(self):
        result = self.source('true')
        self.assertNotEqual(result.returncode, 0, result.stderr)
        self.assertIn('build_auto_aim.bash', result.stderr)

    def test_broken_overlay_inside_linked_install_fails(self):
        self.overlay()
        target = self.root / 'cached install'
        (self.root / 'install').rename(target)
        (self.root / 'install').symlink_to(target, target_is_directory=True)
        (target / 'broken_hook.bash').symlink_to(self.root / 'old machine/hook.bash')
        result = self.source('true')
        self.assertNotEqual(result.returncode, 0, result.stderr)
        self.assertIn('build_auto_aim.bash', result.stderr)

    def test_relocated_overlay_with_spaces_loads_without_changing_cwd(self):
        self.overlay()
        (self.root / '.local-deps/install/lib').mkdir(parents=True)
        result = self.source(
            'python3 -c \'import os,json; print(json.dumps({k:os.environ.get(k) '
            'for k in ["AUTOAIM_TEST_OVERLAY","CMAKE_PREFIX_PATH","LD_LIBRARY_PATH",'
            '"FYT_LOG_DIR","ROS_LOG_DIR"]})); print(os.getcwd())\'')
        self.assertEqual(result.returncode, 0, result.stderr)
        lines = result.stdout.splitlines()
        data = json.loads(lines[0])
        self.assertEqual(data['AUTOAIM_TEST_OVERLAY'], 'loaded')
        prefix = str(self.root / '.local-deps/install')
        self.assertIn(prefix, data['CMAKE_PREFIX_PATH'].split(':'))
        self.assertIn(prefix + '/lib', data['LD_LIBRARY_PATH'].split(':'))
        self.assertEqual(data['FYT_LOG_DIR'], str(self.root / 'log/fyt'))
        self.assertEqual(data['ROS_LOG_DIR'], str(self.root / 'log/ros'))
        self.assertEqual(lines[1], '/tmp')

    def test_user_log_overrides_are_preserved(self):
        self.overlay()
        result = self.source('printf "%s\\n%s\\n" "$ROS_LOG_DIR" "$FYT_LOG_DIR"',
                             ROS_LOG_DIR='/tmp/custom ros', FYT_LOG_DIR='/tmp/custom fyt')
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.splitlines(), ['/tmp/custom ros', '/tmp/custom fyt'])

    def test_python_opencv_uses_the_ubuntu_package_with_ros_cv_bridge(self):
        self.overlay()
        result = self.source('python3 -c \'import cv2; print(cv2.__file__)\'')
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertTrue(Path(result.stdout.strip()).is_relative_to('/usr/lib/python3/dist-packages'),
                        result.stdout)


class BuildPathTests(unittest.TestCase):
    def test_broken_copied_output_links_are_preserved_and_replaced(self):
        with tempfile.TemporaryDirectory(prefix='autoaim-broken-links-') as directory:
            root = Path(directory) / 'workspace'
            root.mkdir()
            for name in ('build', 'install'):
                (root / name).symlink_to(root / 'old machine' / name, target_is_directory=True)

            self.assertTrue(stale_build(root))
            build, install = prepare_build_paths(root)

            self.assertEqual(build, root / 'build')
            self.assertEqual(install, root / 'install')
            self.assertTrue(build.is_dir())
            self.assertTrue(install.is_dir())
            self.assertFalse(build.is_symlink())
            self.assertFalse(install.is_symlink())
            backups = list((root / '.local-deps/migration-backups').iterdir())
            self.assertEqual(len(backups), 1)
            self.assertTrue((backups[0] / 'build').is_symlink())
            self.assertEqual(
                os.readlink(backups[0] / 'build'),
                str(root / 'old machine' / 'build'))

    def test_copied_ascii_workspace_does_not_reuse_another_sources_cache(self):
        with tempfile.TemporaryDirectory(prefix='autoaim-copy-') as directory:
            base = Path(directory)
            original = base / 'original'
            copied = base / 'copied'
            package = original / 'build/package'
            package.mkdir(parents=True)
            (original / 'install').mkdir()
            (package / 'CMakeCache.txt').write_text(
                f'CMAKE_CACHEFILE_DIR:INTERNAL={package}\n'
                f'CMAKE_HOME_DIRECTORY:INTERNAL={original}/source\n')
            copied.mkdir()
            for name in ('build', 'install'):
                (copied / name).symlink_to(original / name, target_is_directory=True)
            self.assertTrue(stale_build(copied))
            build, install = prepare_build_paths(copied)
            self.assertFalse(build.is_symlink())
            self.assertFalse(install.is_symlink())
            self.assertFalse((build / 'package/CMakeCache.txt').exists())
            self.assertTrue((package / 'CMakeCache.txt').exists())

    def test_relative_cache_root_is_rejected(self):
        with tempfile.TemporaryDirectory(prefix='autoaim-relative-') as directory:
            root = Path(directory) / '中文'
            root.mkdir()
            with self.assertRaises(ValueError):
                prepare_build_paths(root, Path('relative-cache'))

    def test_stale_cache_behind_output_links_is_actually_replaced(self):
        with tempfile.TemporaryDirectory(prefix='autoaim-stale-') as directory:
            base = Path(directory)
            root = base / '中文工作区'
            root.mkdir()
            build, _ = prepare_build_paths(root, base / 'cache')
            package = build / 'old_package'
            package.mkdir()
            (package / 'CMakeCache.txt').write_text('CMAKE_CACHEFILE_DIR:INTERNAL=/old/machine/build\n')
            self.assertTrue(stale_build(root))
            prepare_build_paths(root, base / 'cache')
            self.assertFalse(stale_build(root))
            self.assertFalse((package / 'CMakeCache.txt').exists())
            backups = list((root / '.local-deps/migration-backups').glob('*/cached-build/old_package/CMakeCache.txt'))
            self.assertEqual(len(backups), 1)

    def test_unicode_source_uses_ascii_outputs_and_preserves_old_files(self):
        with tempfile.TemporaryDirectory(prefix='autoaim-paths-') as directory:
            base = Path(directory)
            root = base / '中文工作区'
            (root / 'build/old_package').mkdir(parents=True)
            (root / 'build/old_package/important.log').write_text('keep me')
            (root / 'install').mkdir()
            build, install = prepare_build_paths(root, base / 'cache')
            self.assertTrue(str(build).isascii())
            self.assertTrue(str(install).isascii())
            self.assertEqual((root / 'build').resolve(), build)
            backups = list((root / '.local-deps/migration-backups').glob('*/build/old_package/important.log'))
            self.assertEqual(len(backups), 1)
            self.assertEqual(backups[0].read_text(), 'keep me')
            self.assertEqual(prepare_build_paths(root, base / 'cache'), (build, install))

    def test_compile_database_skips_stale_entries_and_normalizes_paths(self):
        with tempfile.TemporaryDirectory(prefix='autoaim-db-') as directory:
            root = Path(directory)
            package = root / 'build/package'
            package.mkdir(parents=True)
            (package / 'main.cpp').write_text('int main() {}')
            valid = {'directory': str(package), 'file': 'main.cpp', 'command': 'c++ -c main.cpp'}
            stale = {'directory': '/old/machine/build', 'file': 'gone.cpp', 'command': 'c++ -c gone.cpp'}
            (package / 'compile_commands.json').write_text(json.dumps([valid, valid, stale]))
            output, count = merge_commands(root)
            self.assertEqual(count, 1)
            result = json.loads(output.read_text())
            self.assertEqual(result[0]['file'], str(package / 'main.cpp'))
            self.assertEqual(result[0]['command'], 'c++ -c main.cpp')


if __name__ == '__main__':
    unittest.main()
