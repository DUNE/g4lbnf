#!/usr/bin/env bash
# Gets the pictures and 3D models of geometry components (made by
# ci/geometry-vis.sh in the CI workflow) into docs/images/geometry.
# Uses the newest "geometry-vis" artifact made on the main branch, and if there
# is none the files of the published documentation. Without either the
# documentation is built without them, so this script does not fail.
# Needs gh (with GH_TOKEN), curl and unzip.
#   GITHUB_REPOSITORY   default: DUNE/g4lbnf
#   OUT_DIR             default: docs/images/geometry
#   SITE_URL            default: https://dune.github.io/g4lbnf
set -uo pipefail

cd "$(dirname "$0")/../.."

REPO=${GITHUB_REPOSITORY:-DUNE/g4lbnf}
OUT_DIR=${OUT_DIR:-docs/images/geometry}
SITE_URL=${SITE_URL:-https://dune.github.io/g4lbnf}
NAMES=(Baffle Target HornA HornB HornC TargetHall)

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

complete() {
  local name
  for name in "${NAMES[@]}"; do
    [ -s "$1/$name.png" ] && [ -s "$1/$name.wrl" ] || return 1
  done
}

from_artifact() {
  local id
  # Artifacts are listed newest first. Runs of pull requests from forks are left out.
  id=$(gh api "repos/$REPO/actions/artifacts?name=geometry-vis&per_page=100" --jq '
    [.artifacts[] | select(.expired | not)
      | select(.workflow_run.head_branch == "main")
      | select(.workflow_run.head_repository_id == .workflow_run.repository_id)]
    | first | .id // empty') || return 1
  [ -n "$id" ] || return 1
  echo "Using geometry-vis artifact $id"
  gh api "repos/$REPO/actions/artifacts/$id/zip" > "$tmp/artifact.zip" || return 1
  mkdir -p "$tmp/artifact"
  unzip -q -o "$tmp/artifact.zip" -d "$tmp/artifact" || return 1
  complete "$tmp/artifact" || return 1
  install_from "$tmp/artifact"
}

from_site() {
  local name ext
  mkdir -p "$tmp/site"
  for name in "${NAMES[@]}"; do
    for ext in png wrl; do
      curl --fail --silent --show-error --location \
        "$SITE_URL/images/geometry/$name.$ext" --output "$tmp/site/$name.$ext" || return 1
    done
  done
  complete "$tmp/site" || return 1
  echo "Using the files of $SITE_URL"
  install_from "$tmp/site"
}

install_from() {
  local name
  mkdir -p "$OUT_DIR"
  for name in "${NAMES[@]}"; do
    cp "$1/$name.png" "$1/$name.wrl" "$OUT_DIR/"
  done
}

if from_artifact || from_site; then
  ls -l "$OUT_DIR"
else
  echo "::warning::No geometry drawings found, the documentation is built without them"
fi
