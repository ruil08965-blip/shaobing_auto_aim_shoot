#!/usr/bin/env bash
# Project-local, pinned source dependencies for the complete Humble workspace.
set -euo pipefail
export PATH="/usr/bin:/bin:$PATH"
workspace_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
workspace_deps="$workspace_root/.local-deps"
workspace_prefix="$workspace_deps/install"
workspace_jobs="${AUTO_AIM_DEPS_JOBS:-2}"
[[ "$workspace_jobs" =~ ^[1-9][0-9]*$ ]] || exit 2
mkdir -p "$workspace_deps/src" "$workspace_deps/build" "$workspace_deps/logs"

workspace_checkout() {
  local name="$1" url="$2" ref="$3" commit="$4" directory="$workspace_deps/src/$1"
  if [[ ! -e "$directory" ]]; then
    git -c advice.detachedHead=false clone --depth 1 --branch "$ref" "$url" "$directory"
  fi
  if [[ "$(git -C "$directory" remote get-url origin)" != "$url" ]] ||
     [[ "$(git -C "$directory" rev-parse HEAD)" != "$commit" ]]; then
    printf 'Unexpected dependency checkout, left unchanged: %s\n' "$directory" >&2
    exit 1
  fi
  if [[ -n "$(git -C "$directory" status --porcelain --untracked-files=normal)" ]]; then
    local patch="$workspace_root/scripts/patches/$name.patch"
    if [[ ! -f "$patch" ]] || ! git -C "$directory" apply --reverse --check "$patch"; then
      printf 'Dependency has local changes, left unchanged: %s\n' "$directory" >&2
      exit 1
    fi
  fi
  local patch="$workspace_root/scripts/patches/$name.patch"
  if [[ -f "$patch" ]] && git -C "$directory" apply --check "$patch" 2>/dev/null; then
    git -C "$directory" apply "$patch"
  fi
}

workspace_checkout Livox-SDK2 https://github.com/Livox-SDK/Livox-SDK2.git \
  v1.2.5 6a940156dd7151c3ab6a52442d86bc83613bd11b
workspace_checkout rmoss_gz_resources https://github.com/robomaster-oss/rmoss_gz_resources.git \
  humble-20240723 5af64d34ed26d8215cef2c49f6c1c4fe7e05ad8b
workspace_checkout sdformat_tools https://github.com/gezp/sdformat_tools.git \
  galactic 4fee79a6b72d8dd29bd3661ddc0bbc92ee2947cb
workspace_checkout xmacro https://github.com/gezp/xmacro.git \
  v1.2.1 de33d753b91faae2bfd05ce20bdecdc39726678c

bash "$workspace_root/scripts/setup_auto_aim_deps.bash"
cmake -S "$workspace_deps/src/Livox-SDK2" -B "$workspace_deps/build/Livox-SDK2" \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$workspace_prefix"
cmake --build "$workspace_deps/build/Livox-SDK2" --parallel "$workspace_jobs"
cmake --install "$workspace_deps/build/Livox-SDK2"

# Keep Python additions out of /usr/local, the system interpreter and user site.
/usr/bin/python3 -m pip install --no-deps --no-build-isolation --upgrade \
  --target "$workspace_deps/python" "$workspace_deps/src/xmacro" svgwrite==1.4.3
PYTHONPATH="$workspace_deps/python${PYTHONPATH:+:$PYTHONPATH}" \
  /usr/bin/python3 -c 'from xmacro.xmacro4sdf import XMLMacro4sdf; print("xmacro installed")'
bash "$workspace_root/scripts/configure_rosdep.bash"
printf '\nPinned workspace source dependencies are ready.\n'
