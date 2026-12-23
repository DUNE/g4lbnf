#!/usr/bin/env bash
# Draws the target and the horns for the documentation. For each of them writes
# a 3D model (<name>.wrl) and a picture (<name>.png) to OUT_DIR.
# Needs g4lbnf to be built with Geant4 11.2 or newer (older versions cannot make
# the pictures).
#   G4LBNF    default: bin/g4lbnf
#   OUT_DIR   default: docs/images/geometry
set -euo pipefail

cd "$(dirname "$0")/.."

G4LBNF=$(realpath "${G4LBNF:-bin/g4lbnf}")
OUT_DIR=${OUT_DIR:-docs/images/geometry}
MACRO=$PWD/macros/vis/component_model.mac

# <name of the files>:<component instances drawn together>
MODELS=(
  "Baffle:Baffle"
  "Target:Target"
  "HornA:HornA"
  "HornB:HornB HornBStripline"
  "HornC:HornC HornCStripline"
  "TargetHall:TargetHall"
)

mkdir -p "$OUT_DIR"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
# The absorber is read from gdml/ in the working directory.
ln -s "$PWD/gdml" "$work/gdml"

for model in "${MODELS[@]}"; do
  name=${model%%:*}
  components=${model#*:}
  log=$work/$name.log

  echo "::group::$name ($components)"
  mkdir "$work/$name"
  if ! (cd "$work" && VIS_NAME="$name" VIS_COMPONENTS="$components" \
        G4VRMLFILE_DEST_DIR="$name/" G4VRML_TRANSPARENCY=0 \
        "$G4LBNF" "$MACRO" > "$log" 2>&1); then
    cat "$log"
    echo "g4lbnf failed for $name" >&2
    exit 1
  fi
  # g4_00.wrl is the full drawing, g4_01.wrl the cutaway one (see the macro).
  for file in "$name/g4_00.wrl" "$name/g4_01.wrl" "$name.png"; do
    if [ ! -s "$work/$file" ]; then
      cat "$log"
      echo "g4lbnf did not write $file (is Geant4 older than 11.2?)" >&2
      exit 1
    fi
  done
  python3 utils/VisualizeGeom/vrml_model.py \
    "$work/$name/g4_00.wrl" "$work/$name/g4_01.wrl" -o "$OUT_DIR/$name.wrl"
  cp "$work/$name.png" "$OUT_DIR/$name.png"
  echo "::endgroup::"
done

ls -l "$OUT_DIR"
