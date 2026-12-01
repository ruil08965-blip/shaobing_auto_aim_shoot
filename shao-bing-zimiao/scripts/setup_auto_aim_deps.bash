#!/usr/bin/env bash
# Build the fixed upstream g2o/Sophus versions without sudo or system installs.
# Usage: AUTO_AIM_DEPS_JOBS=2 bash scripts/setup_auto_aim_deps.bash
set -euo pipefail
export PATH="/usr/bin:/bin:$PATH"

autoaim_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
autoaim_deps="$autoaim_root/.local-deps"
autoaim_prefix="$autoaim_deps/install"
autoaim_jobs="${AUTO_AIM_DEPS_JOBS:-2}"
[[ "$autoaim_jobs" =~ ^[1-9][0-9]*$ ]] || {
  echo "AUTO_AIM_DEPS_JOBS must be a positive integer." >&2
  exit 2
}

for autoaim_command in git cmake c++; do
  command -v "$autoaim_command" >/dev/null || {
    echo "Required command missing: $autoaim_command" >&2
    exit 1
  }
done
mkdir -p "$autoaim_deps/src" "$autoaim_deps/build" "$autoaim_deps/logs"

# Verify immutable commit IDs as well as tags. Existing source changes are never
# reset or overwritten; an already verified checkout can be reused offline.
checkout_dependency() {
  local name="$1" url="$2" tag="$3" commit="$4"
  local source="$autoaim_deps/src/$name"
  if [[ ! -e "$source" ]]; then
    git -c advice.detachedHead=false clone --depth 1 --branch "$tag" "$url" "$source"
  fi
  if [[ ! -d "$source/.git" ]] ||
     [[ "$(git -C "$source" remote get-url origin)" != "$url" ]] ||
     [[ "$(git -C "$source" rev-parse HEAD)" != "$commit" ]]; then
    echo "Expected $name $tag ($commit) from $url in $source." >&2
    echo "Move that directory aside before retrying; it has been left untouched." >&2
    exit 1
  fi
  if [[ -n "$(git -C "$source" status --porcelain --untracked-files=normal)" ]]; then
    echo "Dependency source has local changes: $source; left untouched." >&2
    exit 1
  fi
}

checkout_dependency g2o https://github.com/RainerKuemmerle/g2o.git \
  20230806_git 0fa14869c77d8f5a2c4695d17bcf05273f85dce3
checkout_dependency Sophus https://github.com/strasdat/Sophus.git \
  1.22.10 de0f8d3d92bf776271e16de56d1803940ebccab9

# Required Ubuntu development packages: build-essential cmake git libeigen3-dev
# libfmt-dev libsuitesparse-dev libgl-dev libglu1-mesa-dev. No apt/sudo is run.
# Keep the libraries needed by armor_detector; omit the GUI, demos and extra types.
cmake -S "$autoaim_deps/src/g2o" -B "$autoaim_deps/build/g2o" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$autoaim_prefix" \
  -DCMAKE_INSTALL_LIBDIR=lib \
  -DCMAKE_EXPORT_PACKAGE_REGISTRY=OFF \
  -DCMAKE_EXPORT_NO_PACKAGE_REGISTRY=ON \
  -DBUILD_SHARED_LIBS=ON -DBUILD_UNITTESTS=OFF \
  -DG2O_BUILD_APPS=OFF -DG2O_BUILD_EXAMPLES=OFF \
  -DG2O_BUILD_SLAM2D_TYPES=OFF \
  -DG2O_BUILD_SLAM3D_TYPES=ON -DG2O_BUILD_SBA_TYPES=ON \
  -DG2O_BUILD_SLAM3D_ADDON_TYPES=OFF \
  -DG2O_BUILD_ICP_TYPES=OFF -DG2O_BUILD_SIM3_TYPES=OFF \
  -DG2O_USE_CSPARSE=ON -DG2O_USE_CHOLMOD=OFF \
  -DG2O_USE_OPENGL=OFF -DG2O_USE_LOGGING=OFF \
  2>&1 | tee "$autoaim_deps/logs/g2o-configure.log"
cmake --build "$autoaim_deps/build/g2o" --parallel "$autoaim_jobs" \
  2>&1 | tee "$autoaim_deps/logs/g2o-build.log"
cmake --install "$autoaim_deps/build/g2o" \
  2>&1 | tee "$autoaim_deps/logs/g2o-install.log"

cmake -S "$autoaim_deps/src/Sophus" -B "$autoaim_deps/build/Sophus" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$autoaim_prefix" \
  -DCMAKE_EXPORT_PACKAGE_REGISTRY=OFF \
  -DCMAKE_EXPORT_NO_PACKAGE_REGISTRY=ON \
  -DBUILD_SOPHUS_TESTS=OFF -DBUILD_SOPHUS_EXAMPLES=OFF -DSOPHUS_INSTALL=ON \
  2>&1 | tee "$autoaim_deps/logs/Sophus-configure.log"
cmake --build "$autoaim_deps/build/Sophus" --parallel "$autoaim_jobs"
cmake --install "$autoaim_deps/build/Sophus" \
  2>&1 | tee "$autoaim_deps/logs/Sophus-install.log"

# An independent consumer checks installed CMake exports, the modern autodiff
# header, all armor_detector link targets, Sophus operations and lm_dense loading.
mkdir -p "$autoaim_deps/smoke"
cat > "$autoaim_deps/smoke/CMakeLists.txt" <<'CMAKE'
cmake_minimum_required(VERSION 3.22)
project(auto_aim_deps_smoke LANGUAGES CXX)
find_package(g2o CONFIG REQUIRED)
find_package(Sophus CONFIG REQUIRED)
add_executable(auto_aim_deps_smoke main.cpp)
target_compile_features(auto_aim_deps_smoke PRIVATE cxx_std_17)
target_compile_options(auto_aim_deps_smoke PRIVATE -Wall -Wextra -Werror)
target_link_libraries(auto_aim_deps_smoke PRIVATE
  g2o::core g2o::stuff g2o::solver_csparse g2o::types_sba
  g2o::types_slam3d g2o::solver_dense Sophus::Sophus)
CMAKE
cat > "$autoaim_deps/smoke/main.cpp" <<'CPP'
#include <g2o/core/auto_differentiation.h>
#include <g2o/core/optimization_algorithm_factory.h>
#include <g2o/core/optimization_algorithm_levenberg.h>
#include <g2o/core/sparse_optimizer.h>
#include <g2o/solvers/csparse/linear_solver_csparse.h>
#include <sophus/so3.hpp>
#include <iostream>

G2O_USE_OPTIMIZATION_LIBRARY(dense)

int main() {
  const Eigen::Vector3d tangent(0.1, 0.2, 0.3);
  if ((Sophus::SO3d::exp(tangent).log() - tangent).norm() > 1e-12) return 1;
  g2o::OptimizationAlgorithmProperty property;
  auto *algorithm =
    g2o::OptimizationAlgorithmFactory::instance()->construct("lm_dense", property);
  if (algorithm == nullptr) return 2;
  g2o::SparseOptimizer optimizer;
  optimizer.setAlgorithm(algorithm);
  std::cout << "Installed g2o/Sophus smoke check passed (including lm_dense).\n";
}
CPP
cmake -S "$autoaim_deps/smoke" -B "$autoaim_deps/build/smoke" \
  -DCMAKE_PREFIX_PATH="$autoaim_prefix" \
  -Dg2o_DIR="$autoaim_prefix/lib/cmake/g2o" \
  -DSophus_DIR="$autoaim_prefix/share/sophus/cmake" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build "$autoaim_deps/build/smoke" --parallel "$autoaim_jobs"
LD_LIBRARY_PATH="$autoaim_prefix/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
  "$autoaim_deps/build/smoke/auto_aim_deps_smoke" \
  2>&1 | tee "$autoaim_deps/logs/smoke.log"

printf '\nDependencies installed and checked: %s\n' "$autoaim_prefix"
printf 'CMAKE_PREFIX_PATH: %s\nLD_LIBRARY_PATH: %s/lib\n' "$autoaim_prefix" "$autoaim_prefix"
