#!/usr/bin/env bash
# Configure, build (Unix Makefiles) and smoke-test the project.
# Runs inside the -ci env container.
#   BUILD_DIR   default: build
#   USER        default: dev  (submit_flux.py needs user env var defined to pass the test)
set -euo pipefail

cd "$(dirname "$0")/.."

export BUILD_DIR=${BUILD_DIR:-build}
export USER=${USER:-dev}

git config --global --add safe.directory "$PWD" 2>/dev/null || true

echo "::group::Toolchain"
cmake --version
c++ --version | sed -n '1p'
make --version | sed -n '1p'
echo "::endgroup::"

echo "::group::Configure"
cmake -S . -B "$BUILD_DIR" -G "Unix Makefiles" 
echo "::endgroup::"

echo "::group::Build"
cmake --build "$BUILD_DIR" --parallel "$(nproc)"
echo "::endgroup::"

# Run ctest only if the project defines tests.
if [ -n "$(cd "$BUILD_DIR" && ctest -N 2>/dev/null | grep -E '^Total Tests: [1-9]')" ]; then
  echo "::group::ctest"
  (cd "$BUILD_DIR" && ctest --output-on-failure --parallel "$(nproc)")
  echo "::endgroup::"
fi

bash ci/smoke-tests.sh
