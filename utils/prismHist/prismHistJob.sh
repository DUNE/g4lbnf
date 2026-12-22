#!/bin/bash

##################################################
#
#   Grid job script for prismHist (utils/prismHist):
#   one chunk of dk2nu files -> one raw histogram file per detector.
#
#   All configuration comes in via environment variables, set at
#   submit time by prismHistJobSubmit.sh (jobsub_submit -e).
#   The raw files of all chunks are merged and divided by their POT
#   afterwards by prismHistMerge.sh.
#
#   2026/12/21 Yuri) First release :)!
#
##################################################

set -eu
set -o pipefail

##################################################
#   Configuration
##################################################
DETECTORS="${DETECTORS:-ND,FD}"         # ND | FD | ND,FD (both in this job, from the same staged files)
CURRENT="${CURRENT:-neutrino}"          # neutrino | antineutrino
MACRO="${MACRO:-OfficialEngDesignSept2021}"
VERSION="${VERSION:?VERSION is not set (the version directory of the dk2nu files)}"
PHYSICS_LIST="${PHYSICS_LIST:-QGSP_BERT}"
DISK="${DISK:-scratch}"                 # input disk:  scratch | persistent
OUT_DISK="${OUT_DISK:-scratch}"         # output disk: scratch | persistent
PRISM_USER="${PRISM_USER:?PRISM_USER is not set}"   # /pnfs user of the output
INPUT_USER="${INPUT_USER:-$PRISM_USER}"  # /pnfs user of the dk2nu files
CHUNK_SIZE="${CHUNK_SIZE:-25}"          # input files per job
TOTAL_FILES="${TOTAL_FILES:-5000}"
OUT_SUBDIR="${OUT_SUBDIR:-prismHist}"   # last directory of the output path
ND_ARGS="${ND_ARGS:-}"                  # extra prismHist options for --detector ND, "__" for each space
FD_ARGS="${FD_ARGS:-}"                  # the same for --detector FD
EXE_NAME="${EXE_NAME:-prismHist}"
INDEX_LIST="${INDEX_LIST:-}"            # optional comma-separated chunk indices to (re)run
ALLOW_MISSING="${ALLOW_MISSING:-no}"    # yes: leave out an input file that cannot be copied
# software environment of the job: the one the executable was built in
G4LBNF_SPACK_SETUP="${G4LBNF_SPACK_SETUP:-/cvmfs/dune.opensciencegrid.org/dune-spack/spack-v0.23.0-fermi/BIWG/setup-env.sh}"
G4LBNF_SPACK_ENV="${G4LBNF_SPACK_ENV:-g4lbnf-geant4-10-4-3-gcc-12-2-0-cxx17-prof-almalinux9-x86_64_v2}"

IFS=',' read -r -a DETECTOR_LIST <<< "${DETECTORS// /}"
for DET in "${DETECTOR_LIST[@]}"; do
  case "$DET" in
    ND|FD) ;;
    *) echo "========== [ERROR] DETECTORS must be ND, FD or ND,FD (got: $DETECTORS). ==========" >&2; exit 1 ;;
  esac
done

case "$CURRENT" in
  neutrino|antineutrino) ;;
  *) echo "========== [ERROR] CURRENT must be neutrino or antineutrino (got: $CURRENT). ==========" >&2; exit 1 ;;
esac

echo "========== [CONFIG] DETECTORS=$DETECTORS  CURRENT=$CURRENT =========="
echo "========== [CONFIG] MACRO=$MACRO =========="
echo "========== [CONFIG] VERSION=$VERSION  PHYSICS_LIST=$PHYSICS_LIST =========="
echo "========== [CONFIG] DISK=$DISK  OUT_DISK=$OUT_DISK  INPUT_USER=$INPUT_USER  PRISM_USER=$PRISM_USER  OUT_SUBDIR=$OUT_SUBDIR =========="
echo "========== [CONFIG] CHUNK_SIZE=$CHUNK_SIZE  TOTAL_FILES=$TOTAL_FILES  INDEX_LIST='$INDEX_LIST'  ALLOW_MISSING=$ALLOW_MISSING =========="
echo "========== [CONFIG] ND_ARGS='$ND_ARGS'  FD_ARGS='$FD_ARGS' =========="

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
  JOB_INDEX=$((10#$JOB_INDEX))
  echo "========== [PROCESSING] Redo mode: raw index $RAW_INDEX -> chunk index $JOB_INDEX =========="
else
  JOB_INDEX="$RAW_INDEX"
fi
echo "========== [PROCESSING] Job process number (JOB_INDEX): $JOB_INDEX =========="

# JOB_INDEX = 0, start_index = 1
# JOB_INDEX = 1, start_index = 26... (for CHUNK_SIZE=25)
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
#   the directory of the executable when run interactively)
##################################################
WORK_DIR=${INPUT_TAR_DIR_LOCAL:-$PWD}
echo "========== [PROCESSING] Work directory listing:"
ls -lh "$WORK_DIR"

EXE_PATH="$WORK_DIR/$EXE_NAME"

if [[ ! -x "$EXE_PATH" ]]; then
  echo "========== [ERROR] Executable $EXE_PATH not found or not executable. ==========" >&2
  exit 2
fi

##################################################
#   Setup AL9 environment
##################################################
echo "========== [PROCESSING] Setting up environment.... =========="
source "$G4LBNF_SPACK_SETUP"
spack env activate "$G4LBNF_SPACK_ENV"

##################################################
#   Stage input dk2nu files from /pnfs/
##################################################
STAGE_DIR="$PWD/no_xfer"
rm -rf "$STAGE_DIR"
mkdir -p "$STAGE_DIR"

# copy_retry <file> <directory>: ifdh cp fails now and then for no lasting reason, so try three times
copy_retry() {
  local attempt
  for attempt in 1 2 3; do
    if ifdh cp -D "$1" "$2/"; then return 0; fi
    echo "========== [WARNING] Copy attempt $attempt failed for $1 =========="
    if [[ "$2" == "$STAGE_DIR" ]]; then rm -f "$STAGE_DIR/$(basename "$1")"; fi   # a partial input copy
    sleep $((30 * attempt))
  done
  return 1
}

INPUT_DIR="/pnfs/dune/${DISK}/users/${INPUT_USER}/fluxfiles/g4lbne/${VERSION}/${PHYSICS_LIST}/${MACRO}/${CURRENT}/flux"
echo "========== [PROCESSING] Input files copied from: $INPUT_DIR =========="

# prismHist counts the POT of the files it reads, so a chunk without one of its files is still
# normalized correctly. That is allowed only on request: the file may be missing just for now.
INPUT_FILES=()
for ((i=0; i<N_FILES; i++)); do
  FILE_NUM=$((START_INDEX + i))
  FILE_NAME_TAG=$(printf "%05d" $FILE_NUM)
  FILE_NAME="g4lbne_${VERSION}_${PHYSICS_LIST}_${MACRO}_${CURRENT}_${FILE_NAME_TAG}.dk2nu.root"

  echo "========== [PROCESSING] Copying input file: ${INPUT_DIR}/${FILE_NAME} =========="
  if copy_retry "${INPUT_DIR}/${FILE_NAME}" "$STAGE_DIR"; then
    INPUT_FILES+=( "$STAGE_DIR/$FILE_NAME" )
  elif [[ "$ALLOW_MISSING" == "yes" ]]; then
    echo "========== [WARNING] Left out: ${INPUT_DIR}/${FILE_NAME} =========="
  else
    echo "========== ERROR copying ${INPUT_DIR}/${FILE_NAME} ==========" >&2
    exit 2
  fi
done
if (( ${#INPUT_FILES[@]} == 0 )); then
  echo "========== [ERROR] None of the $N_FILES input files could be copied. ==========" >&2
  exit 2
fi

echo "========== [PROCESSING] Input copy completed: ${#INPUT_FILES[@]} of $N_FILES files. =========="
ls -lh "$STAGE_DIR"

##################################################
#   Run prismHist for each detector
#   (output tag = first file of the chunk: _00001, _00026, ...)
##################################################
OUTPUT_TAG=$(printf "%05d" $START_INDEX)
OUTPUT_FILES=()

for DET in "${DETECTOR_LIST[@]}"; do
  if [[ "$DET" == "ND" ]]; then EXTRA="$ND_ARGS"; else EXTRA="$FD_ARGS"; fi
  read -r -a EXTRA_ARGS <<< "${EXTRA//__/ }"
  OUTPUT_FILE="$STAGE_DIR/prismHist_g4lbne_${VERSION}_${PHYSICS_LIST}_${MACRO}_${CURRENT}_${DET}_raw_${OUTPUT_TAG}.root"

  echo "========== [PROCESSING] Running ${EXE_PATH} --detector ${DET} ${EXTRA_ARGS[*]-} ... =========="
  # prismHist gives its output its name only when it is complete, and a nonzero exit ends this job
  "$EXE_PATH" --detector "$DET" --raw -i "${INPUT_FILES[@]}" -o "$OUTPUT_FILE" ${EXTRA_ARGS[@]+"${EXTRA_ARGS[@]}"}
  ls -lh "$OUTPUT_FILE"
  OUTPUT_FILES+=( "$OUTPUT_FILE" )
done

##################################################
#   Stage output to /pnfs/
#   Only now that every detector is done: dCache does not overwrite,
#   so a job that is restarted must not find an output of its own.
##################################################
OUTPUT_DIR="/pnfs/dune/${OUT_DISK}/users/${PRISM_USER}/histograms/g4lbne/${VERSION}/${PHYSICS_LIST}/${MACRO}/${CURRENT}/${OUT_SUBDIR}"

if ! ifdh mkdir -p "$OUTPUT_DIR" 2>/dev/null; then
  ifdh mkdir_p "$OUTPUT_DIR" || true
fi

for OUTPUT_FILE in "${OUTPUT_FILES[@]}"; do
  echo "========== [PROCESSING] Copying $OUTPUT_FILE to: $OUTPUT_DIR =========="
  copy_retry "$OUTPUT_FILE" "$OUTPUT_DIR" || { echo "========== ERROR copying $OUTPUT_FILE ==========" >&2; exit 2; }
done

rm -rf "$STAGE_DIR"
echo "========== [DONE] All process completed. =========="
exit 0
