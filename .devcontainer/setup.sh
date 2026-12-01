#!/usr/bin/env bash
set -euo pipefail

# postCreateCommand runs from the workspace folder, but be explicit
cd "$(dirname "$0")/.."

# Drop stale cache from a previous container's Spack paths
cmake -E rm -f build/CMakeCache.txt
cmake -E rm -rf build/CMakeFiles

CC_PATH=$(readlink -f "$(command -v gcc)")
CXX_PATH=$(readlink -f "$(command -v g++)")

# Optional: carry over the Spack prefix path if the container defines it
PREFIX_ENTRY=""
if [ -n "${CMAKE_PREFIX_PATH:-}" ]; then
  PREFIX_ENTRY=$(printf ',\n      "CMAKE_PREFIX_PATH": "%s"' "$CMAKE_PREFIX_PATH")
fi

cat > CMakeUserPresets.json <<EOF
{
  "version": 11,
  "configurePresets": [
    {
      "name": "spack",
      "displayName": "Spack GCC",
      "generator": "Unix Makefiles",
      "binaryDir": "\${sourceDir}/build",
      "cacheVariables": {
        "CMAKE_C_COMPILER": "$CC_PATH",
        "CMAKE_CXX_COMPILER": "$CXX_PATH",
        "CMAKE_BUILD_TYPE": "Release"$PREFIX_ENTRY
      }
    }
  ],
  "testPresets": [
    {
      "name": "run-all-tests",
      "displayName": "Run All Tests",
      "configurePreset": "spack",
      "output": { "outputOnFailure": true }
    },
    {
      "name": "run-g4lbnf-tests",
      "displayName": "Run g4lbnf Tests Only",
      "configurePreset": "spack",
      "filter": {
        "include": { "name": "g4lbnf_*" }
      }
    }
  ]
}
EOF

echo "Wrote CMakeUserPresets.json using $CXX_PATH"