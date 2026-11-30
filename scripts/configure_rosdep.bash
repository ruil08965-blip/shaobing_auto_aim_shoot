#!/usr/bin/env bash
set -e
workspace_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
workspace_sources="$workspace_root/.local-deps/rosdep/sources.list.d"
mkdir -p "$workspace_sources"
/usr/bin/python3 - "$workspace_root" "$workspace_sources" <<'PY'
from pathlib import Path
import sys
root, sources = map(Path, sys.argv[1:])
(sources / '00-shaobing.list').write_text('yaml ' + (root / 'scripts/rosdep-local.yaml').as_uri() + '\n')
PY
export ROSDEP_SOURCE_PATH="$workspace_sources:/etc/ros/rosdep/sources.list.d"
rosdep update --rosdistro humble
