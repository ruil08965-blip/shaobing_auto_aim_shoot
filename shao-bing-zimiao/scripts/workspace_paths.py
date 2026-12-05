#!/usr/bin/env python3
"""Detect copied build trees and merge per-package compilation databases."""

import argparse
from datetime import datetime
import hashlib
import json
import os
from pathlib import Path
import shutil


def stale_build(root, source_root=None):
    """True means generated output belongs to another source/build location."""
    source_root = (source_root or root).resolve()
    for name in ('build', 'install'):
        path = root / name
        if path.is_symlink() and not path.exists():
            return True
    for cache in (root / 'build').glob('*/CMakeCache.txt'):
        for line in cache.read_text(errors='replace').splitlines():
            if line.startswith('CMAKE_CACHEFILE_DIR:INTERNAL='):
                if Path(line.partition('=')[2]).resolve() != cache.parent.resolve():
                    return True
            if line.startswith('CMAKE_HOME_DIRECTORY:INTERNAL='):
                if not Path(line.partition('=')[2]).resolve().is_relative_to(source_root):
                    return True
    install = root / 'install'
    if install.exists():
        return any(path.is_symlink() and not path.exists() for path in install.rglob('*'))
    return False


def prepare_build_paths(root, cache_root=None):
    """Keep sources in place; rosidl/CMake 3.22 needs ASCII output paths."""
    root = root.resolve()
    needs_ascii = not str(root).isascii()
    if needs_ascii:
        cache = Path(cache_root or os.environ.get('AUTO_AIM_BUILD_ROOT') or
                     Path(os.environ.get('XDG_CACHE_HOME', str(Path.home() / '.cache'))) / 'shaobing')
        if not cache.is_absolute():
            raise ValueError('AUTO_AIM_BUILD_ROOT 必须是英文绝对路径')
        cache = cache.resolve()
        key = hashlib.sha256(str(root).encode()).hexdigest()[:16]
        storage = cache / key
        if not str(storage).isascii():
            raise RuntimeError('构建缓存路径必须为英文，请设置 AUTO_AIM_BUILD_ROOT 为英文绝对路径')
        storage = storage.absolute()
        redirect = any(not (root / name).is_symlink() or
                       (root / name).resolve() != storage / name
                       for name in ('build', 'install'))
    else:
        storage, redirect = root, False
    # With symlinked outputs, preserve the actual stale cache, not just links
    # which would keep pointing at the same invalid CMake files after a rebuild.
    backup = None
    if needs_ascii and stale_build(storage, source_root=root):
        backup = root / '.local-deps/migration-backups' / datetime.now().strftime('%Y%m%d_%H%M%S_%f')
        backup.mkdir(parents=True)
        for name in ('build', 'install'):
            path = storage / name
            if path.exists() or path.is_symlink():
                shutil.move(str(path), str(backup / ('cached-' + name)))
        print(f'旧缓存已保留到：{backup}')
    if stale_build(root) or redirect:
        existing = [root / name for name in ('build', 'install')
                    if (root / name).exists() or (root / name).is_symlink()]
        if existing:
            if backup is None:
                backup = root / '.local-deps/migration-backups' / datetime.now().strftime('%Y%m%d_%H%M%S_%f')
                backup.mkdir(parents=True)
            for path in existing:
                path.rename(backup / path.name)
            print(f'旧构建产物已保留到：{backup}')
    for name in ('build', 'install'):
        target = storage / name
        target.mkdir(parents=True, exist_ok=True)
        if needs_ascii and not (root / name).is_symlink():
            (root / name).symlink_to(target, target_is_directory=True)
    return storage / 'build', storage / 'install'


def merge_commands(root):
    entries = []
    seen = set()
    for database in sorted((root / 'build').glob('*/compile_commands.json')):
        for original in json.loads(database.read_text()):
            entry = dict(original)
            directory = Path(entry['directory'])
            if not directory.is_absolute():
                directory = database.parent / directory
            source = Path(entry['file'])
            if not source.is_absolute():
                source = directory / source
            if not directory.is_dir() or not source.is_file():
                continue
            entry['directory'] = str(directory.resolve())
            entry['file'] = str(source.resolve())
            key = (entry['file'], entry.get('command'), tuple(entry.get('arguments', [])))
            if key not in seen:
                seen.add(key)
                entries.append(entry)
    if not entries:
        raise RuntimeError('没有有效编译数据库，请先运行 scripts/build_auto_aim.bash')
    output = root / 'build' / 'compile_commands.json'
    temporary = output.with_suffix('.json.tmp')
    temporary.write_text(json.dumps(entries, ensure_ascii=False, indent=2) + '\n')
    temporary.replace(output)
    return output, len(entries)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['stale', 'prepare', 'merge'])
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    if args.action == 'stale':
        return 0 if stale_build(root) else 1
    if args.action == 'prepare':
        build, install = prepare_build_paths(root)
        print(f'构建目录：{build}\n安装目录：{install}')
        return 0
    output, count = merge_commands(root)
    print(f'编译数据库已更新：{output}（{count} 条）')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
