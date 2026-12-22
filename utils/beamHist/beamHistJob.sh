#!/bin/bash
# Grid job: one chunk of dk2nu files through beamHist, once for each point. Configured through the environment by
# beamHistJobSubmit.sh. Output: beamHist_g4lbne_<...>_<mode>_<point>_<first file>.root, 0.1 GeV bins up to 120 GeV.

set -euo pipefail
CURRENT="${CURRENT:?}"; MACRO="${MACRO:?}"; VERSION="${VERSION:?}"; PRISM_USER="${PRISM_USER:?}"
POINTS="${POINTS:?}"                    # name:x:y:z,name:x:y:z,... (cm)
PHYSICS_LIST="${PHYSICS_LIST:-QGSP_BERT}"
DISK="${DISK:-scratch}"; OUT_DISK="${OUT_DISK:-scratch}"   # scratch | persistent
INPUT_USER="${INPUT_USER:-$PRISM_USER}"   # /pnfs user of the dk2nu files
CHUNK_SIZE="${CHUNK_SIZE:-25}"; TOTAL_FILES="${TOTAL_FILES:-5000}"
OUT_SUBDIR="${OUT_SUBDIR:-beamHist}"
BEAMHIST_ARGS="${BEAMHIST_ARGS:-}"      # extra beamHist options, "__" for each space
INDEX_LIST="${INDEX_LIST:-}"            # chunk indices to redo
# software environment of the job: the one the executable was built in
G4LBNF_SPACK_SETUP="${G4LBNF_SPACK_SETUP:-/cvmfs/dune.opensciencegrid.org/dune-spack/spack-v0.23.0-fermi/BIWG/setup-env.sh}"
G4LBNF_SPACK_ENV="${G4LBNF_SPACK_ENV:-g4lbnf-geant4-10-4-3-gcc-12-2-0-cxx17-prof-almalinux9-x86_64_v2}"

INDEX=$(( 10#${PROCESS:-0} ))
if [[ -n "$INDEX_LIST" ]]; then
  IFS=',' read -r -a REDO <<< "$INDEX_LIST"
  if (( INDEX >= ${#REDO[@]} )); then exit 0; fi
  INDEX=$(( 10#${REDO[$INDEX]} ))
fi
FIRST=$(( INDEX * CHUNK_SIZE + 1 ))
LAST=$(( FIRST + CHUNK_SIZE - 1 )); if (( LAST > TOTAL_FILES )); then LAST=$TOTAL_FILES; fi
if (( FIRST > LAST )); then exit 0; fi
echo "========== chunk $INDEX: files $FIRST to $LAST, $MACRO / $CURRENT, points $POINTS =========="

EXE="${INPUT_TAR_DIR_LOCAL:-$PWD}/beamHist"
[[ -x "$EXE" ]] || { echo "========== [ERROR] $EXE not found ==========" >&2; exit 2; }
source "$G4LBNF_SPACK_SETUP"
spack env activate "$G4LBNF_SPACK_ENV"

# ifdh cp fails now and then for no lasting reason: three attempts
copy_retry() {
  local attempt
  for attempt in 1 2 3; do
    if ifdh cp -D "$1" "$2/"; then return 0; fi
    echo "========== [WARNING] Copy attempt $attempt failed for $1 =========="
    sleep $((30 * attempt))
  done
  return 1
}

NAME="g4lbne_${VERSION}_${PHYSICS_LIST}_${MACRO}_${CURRENT}"
INPUT_DIR="/pnfs/dune/${DISK}/users/${INPUT_USER}/fluxfiles/g4lbne/${VERSION}/${PHYSICS_LIST}/${MACRO}/${CURRENT}/flux"
OUTPUT_DIR="/pnfs/dune/${OUT_DISK}/users/${PRISM_USER}/histograms/g4lbne/${VERSION}/${PHYSICS_LIST}/${MACRO}/${CURRENT}/${OUT_SUBDIR}"
STAGE_DIR="$PWD/no_xfer"
rm -rf "$STAGE_DIR" && mkdir -p "$STAGE_DIR/out"
for (( i = FIRST; i <= LAST; i++ )); do
  f="${INPUT_DIR}/${NAME}_$(printf '%05d' "$i").dk2nu.root"
  rm -f "$STAGE_DIR/$(basename "$f")"
  copy_retry "$f" "$STAGE_DIR" || { echo "========== ERROR copying $f ==========" >&2; exit 2; }
done

read -r -a EXTRA <<< "${BEAMHIST_ARGS//__/ }"
TAG=$(printf '%05d' "$FIRST")
IFS=',' read -r -a POINT_LIST <<< "$POINTS"
for p in "${POINT_LIST[@]}"; do
  IFS=':' read -r point x y z <<< "$p"
  echo "========== beamHist at $point ($x, $y, $z) cm =========="
  "$EXE" -i "$STAGE_DIR/${NAME}_*.dk2nu.root" -n 1200 -e 120 --detector-position="$x $y $z" \
    -o "$STAGE_DIR/out/beamHist_${NAME}_${point}_${TAG}.root" ${EXTRA[@]+"${EXTRA[@]}"} > "beamHist_$point.log" 2>&1 ||
    { tail -5 "beamHist_$point.log"; echo "========== [ERROR] beamHist failed at $point ==========" >&2; exit 3; }
  # beamHist reads what it finds: all files of the chunk must have been found
  grep -q "^Found $(( LAST - FIRST + 1 )) files" "beamHist_$point.log" ||
    { echo "========== [ERROR] beamHist did not find all files at $point ==========" >&2; exit 3; }
  grep "Total POT" "beamHist_$point.log"
done

# only now that every point is done: dCache does not overwrite
if ! ifdh mkdir -p "$OUTPUT_DIR" 2>/dev/null; then ifdh mkdir_p "$OUTPUT_DIR" || true; fi
for f in "$STAGE_DIR"/out/*.root; do
  copy_retry "$f" "$OUTPUT_DIR" || { echo "========== ERROR copying $f ==========" >&2; exit 2; }
done
rm -rf "$STAGE_DIR"
echo "========== [DONE] =========="
