#!/usr/bin/env bash
# Usage: source /path/to/repository/scripts/env_auto_aim.bash
if [[ "${BASH_SOURCE[0]}" == "$0" ]]; then
  printf '请使用 source scripts/env_auto_aim.bash 加载当前终端环境。\n' >&2
  exit 1
fi

_autoaim_load_environment() {
  local root ros_setup prefix xacro_prefix broken_link overlay
  root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)" || return 1
  ros_setup="${AUTO_AIM_ROS_SETUP:-/opt/ros/humble/setup.bash}"
  if [[ ! -f "$ros_setup" ]]; then
    printf 'ROS 2 Humble 环境不存在：%s\n' "$ros_setup" >&2
    return 1
  fi
  source "$ros_setup" || return 1
  if [[ "${ROS_DISTRO:-}" != humble ]]; then
    printf '当前项目需要 ROS 2 Humble，检测到：%s\n' "${ROS_DISTRO:-未设置}" >&2
    return 1
  fi
  # cv_bridge uses Ubuntu's OpenCV 4.5. Prefer its Python binding too, rather
  # than the unrelated OpenCV 4.10 installed under /usr/local on this machine.
  case ":${PYTHONPATH:-}:" in
    *:/usr/lib/python3/dist-packages:*) ;;
    *) export PYTHONPATH="/usr/lib/python3/dist-packages${PYTHONPATH:+:$PYTHONPATH}" ;;
  esac

  prefix="$root/.local-deps/install"
  if [[ -d "$root/.local-deps/rosdep/sources.list.d" ]]; then
    export ROSDEP_SOURCE_PATH="$root/.local-deps/rosdep/sources.list.d:/etc/ros/rosdep/sources.list.d"
  fi
  if [[ -d "$root/.local-deps/python" ]]; then
    case ":${PYTHONPATH:-}:" in
      *":$root/.local-deps/python:"*) ;;
      *) export PYTHONPATH="$root/.local-deps/python${PYTHONPATH:+:$PYTHONPATH}" ;;
    esac
    case ":$PATH:" in
      *":$root/.local-deps/python/bin:"*) ;;
      *) export PATH="$root/.local-deps/python/bin:$PATH" ;;
    esac
  fi
  if [[ -d "$prefix" ]]; then
    case ":${CMAKE_PREFIX_PATH:-}:" in
      *":$prefix:"*) ;; *) export CMAKE_PREFIX_PATH="$prefix${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}" ;;
    esac
    case ":${LD_LIBRARY_PATH:-}:" in
      *":$prefix/lib:"*) ;; *) export LD_LIBRARY_PATH="$prefix/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" ;;
    esac
  fi

  # Prefer the installed xacro. The extracted package is only a fallback.
  if ! command -v xacro >/dev/null 2>&1; then
    xacro_prefix="$root/.local-deps/xacro/opt/ros/humble"
    if [[ -x "$xacro_prefix/bin/xacro" ]]; then
      export PATH="$xacro_prefix/bin:$PATH"
      export PYTHONPATH="$xacro_prefix/local/lib/python3.10/dist-packages${PYTHONPATH:+:$PYTHONPATH}"
      export AMENT_PREFIX_PATH="$xacro_prefix${AMENT_PREFIX_PATH:+:$AMENT_PREFIX_PATH}"
    fi
  fi

  if [[ ! -f "$root/install/local_setup.bash" ]]; then
    printf '工作区尚未构建，请运行：bash "%s/scripts/build_auto_aim.bash"\n' "$root" >&2
    return 1
  fi
  broken_link="$(find "$root/install/" -xtype l -print -quit)"
  if [[ -n "$broken_link" ]]; then
    printf '检测到迁移后失效的安装链接：%s\n请重新运行：bash "%s/scripts/build_auto_aim.bash"\n' "$broken_link" "$root" >&2
    return 1
  fi
  # ROS and dependency prefixes are loaded above; do not inherit copied chains.
  # Gazebo's XML conversion can corrupt non-ASCII package paths. Source the
  # physical ASCII install prefix, so package:// and xacro $(find ...) use it.
  overlay="$(realpath -- "$root/install")" || return 1
  source "$overlay/local_setup.bash" || return 1
  export ROS_LOG_DIR="${ROS_LOG_DIR:-$root/log/ros}"
  export FYT_LOG_DIR="${FYT_LOG_DIR:-$root/log/fyt}"
}

if _autoaim_load_environment; then
  unset -f _autoaim_load_environment
else
  unset -f _autoaim_load_environment
  return 1
fi
