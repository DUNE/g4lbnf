#!/bin/bash

##################################################
#
#   prismHistMerge.sh - merge the raw chunk files of prismHistJob.sh
#   into the final histogram file of one detector:
#     1. check that every chunk is there (else print the redo command)
#     2. hadd the chunks
#     3. prismHist --finalize (divide by the POT of all chunks)
#
#   Run it on a gpvm, with the g4lbnf spack environment set up and a
#   token (htgettoken), with the options of the submission.
#
#   Examples:
#     bash bin/prismHistMerge.sh -d BOTH -v v4.0.0 -m OfficialEngDesignSept2021 -c neutrino
#     bash bin/prismHistMerge.sh -d ND -v v4.0.0 -m OfficialEngDesignSept2021 -c neutrino --partial   # merge what is there
#
#   2026/12/21 Yuri) First release :)!
#
##################################################

set -eu
set -o pipefail

LOCAL_USER="${USER:-$(id -un)}"

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
if [[ -z "${APP_DIR:-}" ]]; then
  if [[ "$(basename "$(dirname "$SCRIPT_DIR")")" == "utils" ]]; then
    APP_DIR=$(cd "$SCRIPT_DIR/../.." && pwd)   # <top of g4lbnf>/utils/<this directory>
  else
    APP_DIR=$(cd "$SCRIPT_DIR/.." && pwd)      # <top of g4lbnf>/bin, where the build copies this script
  fi
fi
EXE_PATH=""

DETECTOR=""                 # ND | FD | BOTH (required)
MACRO="OfficialEngDesignSept2021"
CURRENT="neutrino"
VERSION=""                  # as submitted (required)
PHYSICS_LIST="QGSP_BERT"
OUT_DISK="scratch"          # disk the jobs wrote to
PRISM_USER="${LOCAL_USER}"
CHUNK_SIZE=25
TOTAL_FILES=5000
OUT_SUBDIR="prismHist"
MERGE_DIR=""                # default: /exp/dune/data/users/<user>/prismHist/<version>/<physics list>/<macro>/<current>
PARTIAL=false
KEEP_RAW=false
USE_XROOTD=true

usage() {
  cat <<EOF
Usage: $(basename "$0") -d <ND|FD|BOTH> [options]

  -d, --detector <ND|FD|BOTH>   Detector(s) to merge (required)
  -v, --version <tag>           Version, as submitted (required)
  -m, --macro <name>            Macro name                      [default: $MACRO]
  -c, --current <name>          neutrino | antineutrino         [default: $CURRENT]
  -p, --physics-list <name>     Physics list                    [default: $PHYSICS_LIST]
      --out-disk <name>         Disk the jobs wrote to          [default: $OUT_DISK]
      --user <name>             /pnfs user                      [default: $PRISM_USER]
      --subdir <name>           Last directory of the job output [default: $OUT_SUBDIR]
      --chunk <n>               Files per job, as submitted     [default: $CHUNK_SIZE]
      --total-files <n>         Total input files, as submitted [default: $TOTAL_FILES]
      --merge-dir <path>        Where the merged files are written
                                [default: /exp/dune/data/users/$PRISM_USER/prismHist/<version>/<physics list>/<macro>/<current>,
                                 plus /<subdir> if --subdir is not prismHist]
      --app-dir <path>          Top directory of g4lbnf         [default: $APP_DIR]
      --exe <path>              prismHist executable            [default: <app-dir>/bin/prismHist]
      --partial                 Merge the chunks that are there, even if some are missing
      --keep-raw                Keep the merged raw file (the input of --finalize)
      --nfs                     Read the chunks through the /pnfs mount, not through xrootd
  -h, --help                    Show this help
EOF
}

need_value() {
  if [[ -z "${2:-}" ]]; then
    echo "[ERROR] Option $1 requires a value." >&2
    exit 1
  fi
}

while (( $# > 0 )); do
  case "$1" in
    -d|--detector)      need_value "$1" "${2:-}"; DETECTOR="$2"; shift 2 ;;
    -m|--macro)         need_value "$1" "${2:-}"; MACRO="$2"; shift 2 ;;
    -c|--current)       need_value "$1" "${2:-}"; CURRENT="$2"; shift 2 ;;
    -v|--version)       need_value "$1" "${2:-}"; VERSION="$2"; shift 2 ;;
    -p|--physics-list)  need_value "$1" "${2:-}"; PHYSICS_LIST="$2"; shift 2 ;;
    --out-disk)         need_value "$1" "${2:-}"; OUT_DISK="$2"; shift 2 ;;
    --user)             need_value "$1" "${2:-}"; PRISM_USER="$2"; shift 2 ;;
    --subdir)           need_value "$1" "${2:-}"; OUT_SUBDIR="$2"; shift 2 ;;
    --chunk)            need_value "$1" "${2:-}"; CHUNK_SIZE="$2"; shift 2 ;;
    --total-files)      need_value "$1" "${2:-}"; TOTAL_FILES="$2"; shift 2 ;;
    --merge-dir)        need_value "$1" "${2:-}"; MERGE_DIR="$2"; shift 2 ;;
    --app-dir)          need_value "$1" "${2:-}"; APP_DIR="$2"; shift 2 ;;
    --exe)              need_value "$1" "${2:-}"; EXE_PATH="$2"; shift 2 ;;
    --partial)          PARTIAL=true; shift ;;
    --keep-raw)         KEEP_RAW=true; shift ;;
    --nfs)              USE_XROOTD=false; shift ;;
    -h|--help)          usage; exit 0 ;;
    *) echo "[ERROR] Unknown argument: $1" >&2; usage >&2; exit 1 ;;
  esac
done

DETECTOR_UC=$(printf '%s' "$DETECTOR" | tr '[:lower:]' '[:upper:]')
case "$DETECTOR_UC" in
  ND)        DETECTOR_LIST=(ND) ;;
  FD)        DETECTOR_LIST=(FD) ;;
  BOTH|ALL)  DETECTOR_LIST=(ND FD) ;;
  "")        echo "[ERROR] --detector is required (ND, FD, or BOTH)." >&2; usage >&2; exit 1 ;;
  *)         echo "[ERROR] Bad --detector \"$DETECTOR\" (want ND, FD, or BOTH)." >&2; exit 1 ;;
esac

for n in "$CHUNK_SIZE" "$TOTAL_FILES"; do
  if ! [[ "$n" =~ ^[0-9]+$ ]] || (( n < 1 )); then
    echo "[ERROR] --chunk/--total-files must be integers >= 1 (got \"$n\")." >&2; exit 1
  fi
done

if [[ -z "$VERSION" ]]; then
  echo "[ERROR] --version is required (as submitted)." >&2; exit 1
fi

if [[ -z "$EXE_PATH" ]]; then EXE_PATH="$APP_DIR/bin/prismHist"; fi
if [[ ! -x "$EXE_PATH" ]]; then
  echo "[ERROR] Executable not found: $EXE_PATH (build it first, or give --exe)." >&2; exit 1
fi
if ! command -v hadd >/dev/null; then
  echo "[ERROR] hadd not found: set up the g4lbnf spack environment first." >&2; exit 1
fi

IN_DIR="/pnfs/dune/${OUT_DISK}/users/${PRISM_USER}/fluxfiles/g4lbne/${VERSION}/${PHYSICS_LIST}/${MACRO}/${CURRENT}/${OUT_SUBDIR}"
if [[ -z "$MERGE_DIR" ]]; then
  MERGE_DIR="/exp/dune/data/users/${PRISM_USER}/prismHist/${VERSION}/${PHYSICS_LIST}/${MACRO}/${CURRENT}"
  # the merged files are named the same for every --subdir: a test or a second setting gets its own directory
  if [[ "$OUT_SUBDIR" != "prismHist" ]]; then MERGE_DIR="$MERGE_DIR/$OUT_SUBDIR"; fi
fi
NAME="prismHist_g4lbne_${VERSION}_${PHYSICS_LIST}_${MACRO}_${CURRENT}"
NCHUNKS=$(( (TOTAL_FILES + CHUNK_SIZE - 1) / CHUNK_SIZE ))

if [[ ! -d "$IN_DIR" ]]; then
  echo "[ERROR] No such directory: $IN_DIR" >&2; exit 1
fi
mkdir -p "$MERGE_DIR"

# hadd reads /pnfs through xrootd, as prismHist does (unless --nfs)
to_url() {
  if $USE_XROOTD && [[ "$1" == /pnfs/* ]]; then
    echo "root://fndcadoor.fnal.gov:1094/pnfs/fnal.gov/usr${1#/pnfs}"
  else
    echo "$1"
  fi
}

STATUS=0
for DET in "${DETECTOR_LIST[@]}"; do
  echo ""
  echo "[INFO] ---- $DET : $MACRO / $CURRENT, $NCHUNKS chunks of $CHUNK_SIZE files in $IN_DIR ----"

  ##################################################
  #   1. Which chunks are there?
  ##################################################
  CHUNKS=()
  MISSING=()
  for ((k=0; k<NCHUNKS; k++)); do
    f="$IN_DIR/${NAME}_${DET}_raw_$(printf "%05d" $((k * CHUNK_SIZE + 1))).root"
    if [[ -s "$f" ]]; then CHUNKS+=( "$(to_url "$f")" ); else MISSING+=( "$k" ); fi
  done
  echo "[INFO] Found ${#CHUNKS[@]} of $NCHUNKS chunks."

  if (( ${#MISSING[@]} > 0 )); then
    LIST=$(IFS=,; echo "${MISSING[*]}")
    echo "[WARNING] ${#MISSING[@]} chunk(s) missing. To redo them:"
    echo "  $SCRIPT_DIR/prismHistJobSubmit.sh -d $DET -m $MACRO -c $CURRENT -v $VERSION -p $PHYSICS_LIST --user $PRISM_USER --out-disk $OUT_DISK --subdir $OUT_SUBDIR --chunk $CHUNK_SIZE --total-files $TOTAL_FILES --indices $LIST"
    echo "  plus --disk, --input-user, --nd-args, --fd-args and --allow-missing if the submission had them."
    if ! $PARTIAL || (( ${#CHUNKS[@]} == 0 )); then
      echo "[ERROR] $DET not merged (--partial merges the chunks that are there)." >&2
      STATUS=1
      continue
    fi
  fi

  ##################################################
  #   2. hadd   3. --finalize
  ##################################################
  RAW="$MERGE_DIR/${NAME}_${DET}_merged_raw.root"
  FINAL="$MERGE_DIR/${NAME}_${DET}.root"
  if (( ${#MISSING[@]} > 0 )); then FINAL="$MERGE_DIR/${NAME}_${DET}_partial.root"; fi

  echo "[INFO] hadd -> $RAW"
  hadd -f "$RAW" "${CHUNKS[@]}" > "$RAW.hadd.log" 2>&1 || { echo "[ERROR] hadd failed, see $RAW.hadd.log" >&2; exit 1; }
  rm -f "$RAW.hadd.log"

  echo "[INFO] prismHist --finalize -> $FINAL"
  "$EXE_PATH" --finalize "$RAW" -o "$FINAL" | tee "$FINAL.log"
  # "Read N histograms of K chunks, F dk2nu files, POT P"
  NREAD=$(sed -n 's/^Read .* of \([0-9]*\) chunks, \([0-9]*\) dk2nu files.*/\1 \2/p' "$FINAL.log")
  if [[ "${NREAD% *}" != "${#CHUNKS[@]}" ]]; then
    echo "[ERROR] $FINAL does not hold the ${#CHUNKS[@]} chunks that were merged, see the line above." >&2
    STATUS=1
  elif (( ${#MISSING[@]} == 0 )) && [[ "${NREAD#* }" != "$TOTAL_FILES" ]]; then
    # only jobs submitted with --allow-missing can leave files out
    echo "[WARNING] $FINAL holds ${NREAD#* } of $TOTAL_FILES dk2nu files. It is normalized to the POT of those ${NREAD#* }."
  fi
  rm -f "$FINAL.log"
  if ! $KEEP_RAW; then rm -f "$RAW"; fi
  ls -lh "$FINAL"
done

echo ""
if (( STATUS == 0 )); then echo "[DONE] Merge completed."; else echo "[DONE] Merge completed with errors, see above."; fi
exit $STATUS
