#!/bin/bash

##################################################
#
#   Unified grid job script for ./makeFluxHistogramsPrismL
#   at DUNE ND (PRISM) or FD.
#
#   All configuration comes in via environment variables, set at
#   submit time by PrismFluxProductionJobSubmit.sh (jobsub_submit -e).
#
#   2025/07/16 Yuri Bae) First release (separate ND/FD scripts).
#   2026/07/22 Yuri Bae) Unified ND+FD script
#
##################################################

set -eu
set -o pipefail

##################################################
#   Configuration
##################################################
LOCATION="${LOCATION:-DUNEND}"          # DUNEND | DUNEFD
CURRENT="${CURRENT:-neutrino}"          # neutrino | antineutrino
MACRO="${MACRO:-OfficialEngDesignSept2021}"
VERSION="${VERSION:?VERSION is not set (the version directory of the dk2nu files)}"
PHYSICS_LIST="${PHYSICS_LIST:-QGSP_BERT}"
DISK="${DISK:-scratch}"                 # input disk:  scratch | persistent
OUT_DISK="${OUT_DISK:-scratch}"         # output disk: scratch | persistent
PRISM_USER="${PRISM_USER:?PRISM_USER is not set}"   # /pnfs user of input and output
CHUNK_SIZE="${CHUNK_SIZE:-10}"          # input files per job
TOTAL_FILES="${TOTAL_FILES:-5000}"
POT_PER_FILE="${POT_PER_FILE:-500000}"
EXE_NAME="${EXE_NAME:-makeFluxHistogramsPrismL}"
INDEX_LIST="${INDEX_LIST:-}"            # optional comma-separated chunk indices to (re)run

# Tolerate a nonzero executable exit and still stage outputs?
TOLERATE_EXEC_FAIL="${TOLERATE_EXEC_FAIL:-auto}"

# DUNEPRISM option: LAr | GAr | MPD | SAND | ALL | none
# Default when unset: LAr at the ND, none at the FD.
if [[ "${DUNEPRISM_OPT-__unset__}" == "__unset__" ]]; then
  if [[ "$LOCATION" == DUNEND* ]]; then
    DUNEPRISM_OPT="LAr"
  else
    DUNEPRISM_OPT="none"
  fi
fi
if [[ "$DUNEPRISM_OPT" == "none" || "$DUNEPRISM_OPT" == "None" || "$DUNEPRISM_OPT" == "NONE" ]]; then
  DUNEPRISM_OPT=""
fi

case "$LOCATION" in
  DUNEND*|DUNEFD*) ;;
  *) echo "========== [ERROR] LOCATION must start with DUNEND or DUNEFD (got: $LOCATION). ==========" >&2; exit 1 ;;
esac

case "$CURRENT" in
  neutrino|antineutrino) ;;
  *) echo "========== [ERROR] CURRENT must be neutrino or antineutrino (got: $CURRENT). ==========" >&2; exit 1 ;;
esac

# --DUNEPRISM at the FD makes the executable overwrite the FD position with
# ND geometry (makeFluxHistogramsPrismL.cc:187ff) — silently wrong output.
if [[ "$LOCATION" == DUNEFD* && -n "$DUNEPRISM_OPT" ]]; then
  echo "========== [ERROR] DUNEPRISM_OPT='$DUNEPRISM_OPT' is invalid at the FD (would place FD at ND hall z). ==========" >&2
  exit 1
fi

if [[ "$TOLERATE_EXEC_FAIL" == "auto" ]]; then
  if [[ "$LOCATION" == DUNEFD* ]]; then
    TOLERATE_EXEC_FAIL="yes"
  else
    TOLERATE_EXEC_FAIL="no"
  fi
fi

echo "========== [CONFIG] LOCATION=$LOCATION  CURRENT=$CURRENT =========="
echo "========== [CONFIG] MACRO=$MACRO =========="
echo "========== [CONFIG] VERSION=$VERSION  PHYSICS_LIST=$PHYSICS_LIST =========="
echo "========== [CONFIG] DISK=$DISK  OUT_DISK=$OUT_DISK  PRISM_USER=$PRISM_USER =========="
echo "========== [CONFIG] CHUNK_SIZE=$CHUNK_SIZE  TOTAL_FILES=$TOTAL_FILES  POT_PER_FILE=$POT_PER_FILE =========="
echo "========== [CONFIG] DUNEPRISM_OPT='$DUNEPRISM_OPT'  INDEX_LIST='$INDEX_LIST'  TOLERATE_EXEC_FAIL=$TOLERATE_EXEC_FAIL =========="

##################################################
#   Job index
#   Priority: $1 > $PROCESS > $CONDOR_PROCID > 0
#   When INDEX_LIST is set, the raw index picks
#   the chunk index out of that list instead.
##################################################
RAW_INDEX="${1:-${PROCESS:-${CONDOR_PROCID:-0}}}"
if ! [[ "$RAW_INDEX" =~ ^[0-9]+$ ]]; then
  echo "========== [ERROR] Raw job index \"$RAW_INDEX\" is not an integer. ==========" >&2
  exit 1
fi
RAW_INDEX=$((10#$RAW_INDEX))   # force base-10 (leading zeros would parse as octal)

if [[ -n "$INDEX_LIST" ]]; then
  IFS=',' read -r -a REDO_INDICES <<< "${INDEX_LIST// /}"
  if (( RAW_INDEX >= ${#REDO_INDICES[@]} )); then
    echo "========== [ERROR] Raw index $RAW_INDEX beyond INDEX_LIST size ${#REDO_INDICES[@]}. Exiting 0. =========="
    exit 0
  fi
  JOB_INDEX="${REDO_INDICES[$RAW_INDEX]}"
  if ! [[ "$JOB_INDEX" =~ ^[0-9]+$ ]]; then
    echo "========== [ERROR] INDEX_LIST entry \"$JOB_INDEX\" is not an integer. ==========" >&2
    exit 1
  fi
  JOB_INDEX=$((10#$JOB_INDEX))   # force base-10 (leading zeros would parse as octal)
  echo "========== [PROCESSING] Redo mode: raw index $RAW_INDEX -> chunk index $JOB_INDEX =========="
else
  JOB_INDEX="$RAW_INDEX"
fi
echo "========== [PROCESSING] Job process number (JOB_INDEX): $JOB_INDEX =========="

# JOB_INDEX = 0, start_index = 1
# JOB_INDEX = 1, start_index = 11... (for CHUNK_SIZE=10)
START_INDEX=$((JOB_INDEX * CHUNK_SIZE + 1))

N_FILES=$CHUNK_SIZE
last_index=$(( START_INDEX + CHUNK_SIZE - 1 ))
if (( last_index > TOTAL_FILES )); then
  N_FILES=$(( TOTAL_FILES - START_INDEX + 1 ))
  if (( N_FILES <= 0 )); then
    echo "========== [ERROR] Nothing to do for JOB_INDEX=$JOB_INDEX (START_INDEX>$TOTAL_FILES). Exiting 0. =========="
    exit 0
  fi
fi

echo "========== [PROCESSING] Calculated START_INDEX: $START_INDEX, with N_files: $N_FILES (of TOTAL_FILES=$TOTAL_FILES)... =========="

##################################################
#   Local work directory (unpacked tarball on grid,
#   /exp/dune/app/.../g4lbne when run interactively)
##################################################
WORK_DIR=${INPUT_TAR_DIR_LOCAL:-$PWD}
echo "========== [PROCESSING] Work directory listing:"
ls -lh "$WORK_DIR"

EXE_PATH="$WORK_DIR/ProductionScripts/$EXE_NAME"

if [[ ! -x "$EXE_PATH" ]]; then
  echo "========== [ERROR] Executable $EXE_PATH not found or not executable. ==========" >&2
  exit 2
fi

##################################################
#   Setup AL9 environment
##################################################
echo "========== [PROCESSING] Setting up environment.... =========="
source /cvmfs/dune.opensciencegrid.org/dune-spack/spack-v0.23.0-fermi/BIWG/setup-env.sh
spack env activate g4lbnf-geant4-10-4-3-gcc-12-2-0-cxx17-prof-almalinux9-x86_64_v2
export G4LBNEWORKDIR=${WORK_DIR}

##################################################
#   Stage input dk2nu files from /pnfs/
##################################################
STAGE_DIR="$PWD/no_xfer"
rm -rf "$STAGE_DIR"
mkdir -p "$STAGE_DIR"

export _CONDOR_SCRATCH_DIR="${_CONDOR_SCRATCH_DIR:-$STAGE_DIR}"

INPUT_DIR="/pnfs/dune/${DISK}/users/${PRISM_USER}/fluxfiles/g4lbne/${VERSION}/${PHYSICS_LIST}/${MACRO}/${CURRENT}/flux"
echo "========== [PROCESSING] Input files copied from: $INPUT_DIR =========="

for ((i=0; i<N_FILES; i++)); do
  FILE_NUM=$((START_INDEX + i))
  FILE_NAME_TAG=$(printf "%05d" $FILE_NUM)
  SOURCE_FILE="${INPUT_DIR}/g4lbne_${VERSION}_${PHYSICS_LIST}_${MACRO}_${CURRENT}_${FILE_NAME_TAG}.dk2nu.root"

  echo "========== [PROCESSING] Copying input file: $SOURCE_FILE =========="
  ifdh cp -D "$SOURCE_FILE" "$STAGE_DIR/" || { echo "========== ERROR copying $SOURCE_FILE ==========" >&2; exit 2; }
done

echo "========== [PROCESSING] Input copy completed. =========="
ls -lh "$STAGE_DIR"

##################################################
#   Run executable
##################################################
echo "========== [PROCESSING] Running the executable ${EXE_PATH}... =========="

DPFLAG=()
if [[ -n "${DUNEPRISM_OPT}" ]]; then
  if [[ "${DUNEPRISM_OPT}" == "ALL" || "${DUNEPRISM_OPT}" == "all" ]]; then
    DPFLAG=(--DUNEPRISM)
  else
    DPFLAG=(--DUNEPRISM="${DUNEPRISM_OPT}")
  fi
fi

EXEC_RC=0
"$EXE_PATH" \
    --user=${PRISM_USER} \
    --version=${VERSION} \
    --macro=${MACRO} \
    --current=${CURRENT} \
    --location=${LOCATION} \
    --disk=${DISK} \
    --physics_list=${PHYSICS_LIST} \
    --n_files=${N_FILES} \
    --start_index=${START_INDEX} \
    --pot_per_file=${POT_PER_FILE} \
    --dk2nu=true \
    --on_grid=true \
    ${DPFLAG[@]+"${DPFLAG[@]}"} || EXEC_RC=$?

if (( EXEC_RC != 0 )); then
  if [[ "$TOLERATE_EXEC_FAIL" == "yes" ]]; then
    echo "========== [WARNING] Executable returned exit code ${EXEC_RC} =========="
    echo "========== [WARNING] Outputs may still be intact (ROOT teardown abort); verifying below. =========="
  else
    echo "========== [ERROR] Executable returned exit code ${EXEC_RC}; not staging outputs. ==========" >&2
    exit "$EXEC_RC"
  fi
else
  echo "========== [PROCESSING] Executable finished cleanly. =========="
fi

##################################################
#   Rename output files
#   _00001 to _10000.root
##################################################
OUT_SRC_DIR="$STAGE_DIR"
echo "========== [PROCESSING] Listing output src directory $OUT_SRC_DIR =========="
ls -lh "$OUT_SRC_DIR" || echo "========== [ERROR] No outputs found... =========="

OUTPUT_TAG=$(printf "%05d" $START_INDEX)
shopt -s nullglob
for f in "$OUT_SRC_DIR"/histos_g4lbne_*; do
  ext="${f##*.}"
  base="${f%.*}"
  new_name="${base}_${OUTPUT_TAG}.${ext}"
  echo "========== [PROCESSING] Renaming output file: $f -> $new_name =========="
  mv "$f" "$new_name"
done

RE_OUTPUT_FILES=( "$OUT_SRC_DIR"/histos_g4lbne_*_"${OUTPUT_TAG}".* )
shopt -u nullglob

if (( ${#RE_OUTPUT_FILES[@]} == 0 )); then
  echo "========== [ERROR] No output files matched tag ${OUTPUT_TAG} in $OUT_SRC_DIR =========="
  exit 2
fi

##################################################
#   Stage output to /pnfs/
##################################################
OUTPUT_DIR="/pnfs/dune/${OUT_DISK}/users/${PRISM_USER}/histograms/g4lbne/${VERSION}/${PHYSICS_LIST}/${MACRO}/${CURRENT}/flux"

if ! ifdh mkdir -p "$OUTPUT_DIR" 2>/dev/null; then
  ifdh mkdir_p "$OUTPUT_DIR" || true
fi

echo "========== [PROCESSING] Copying renamed output files to: $OUTPUT_DIR =========="
ifdh cp -D "${RE_OUTPUT_FILES[@]}" "$OUTPUT_DIR/"

echo "========== [DONE] All process completed. =========="
exit 0