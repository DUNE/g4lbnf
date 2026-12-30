#!/bin/bash

##################################################
#
#   prismHistJobSubmit.sh - one-stop submitter for prismHist grid jobs
#   (ND off-axis flux and/or FD spectra, raw chunks).
#
#   The build copies this script to bin/.
#
#   Examples:
#     bash bin/prismHistJobSubmit.sh -d BOTH -v v4.0.0 -m OfficialEngDesignSept2021 -c neutrino --dry-run   # print, don't submit
#     bash bin/prismHistJobSubmit.sh -d BOTH -v v4.0.0 -m OfficialEngDesignSept2021 -c neutrino --test      # single job, own output dir
#     bash bin/prismHistJobSubmit.sh -d BOTH -v v4.0.0 -m OfficialEngDesignSept2021 -c neutrino
#     bash bin/prismHistJobSubmit.sh -d ND -v v4.0.0 -m OfficialEngDesignSept2021 -c antineutrino --indices 12,47,150   # redo missing chunks
#
#   -d BOTH makes the ND and the FD file in the same job, from the same
#   staged dk2nu files. Afterwards: prismHistMerge.sh (hadd + --finalize).
#
#   2026/12/21 Yuri) First release :)!
#
##################################################

set -eu
set -o pipefail

##################################################
#   Defaults
##################################################
LOCAL_USER="${USER:-$(id -un)}"   # $USER can be unset under set -u (containers)

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
if [[ -z "${APP_DIR:-}" ]]; then
  if [[ "$(basename "$(dirname "$SCRIPT_DIR")")" == "utils" ]]; then
    APP_DIR=$(cd "$SCRIPT_DIR/../.." && pwd)   # <top of g4lbnf>/utils/<this directory>
  else
    APP_DIR=$(cd "$SCRIPT_DIR/.." && pwd)      # <top of g4lbnf>/bin, where the build copies this script
  fi
fi
JOB_SCRIPT_NAME="prismHistJob.sh"
TARBALL_NAME="prismHist_exec.tar.gz"
EXE_NAME="prismHist"
EXE_PATH=""                 # default: $APP_DIR/bin/prismHist

DETECTOR=""                 # ND | FD | BOTH (required)
MACRO="OfficialEngDesignSept2021"
CURRENT="neutrino"          # neutrino | antineutrino
VERSION=""                  # version directory of the dk2nu files (required)
PHYSICS_LIST="QGSP_BERT"
DISK="scratch"              # input disk
OUT_DISK="scratch"          # output disk
PRISM_USER="${LOCAL_USER}"
INPUT_USER=""               # default: $PRISM_USER
CHUNK_SIZE=25
TOTAL_FILES=5000
OUT_SUBDIR="prismHist"
ND_ARGS=""                  # extra prismHist options for --detector ND
FD_ARGS=""                  # extra prismHist options for --detector FD
INDICES=""                  # comma-separated chunk indices (redo mode)
NJOBS_OVERRIDE=""
ALLOW_MISSING=false         # leave out input files that cannot be copied
# auto: memory 4GB with the ND (2.8 GB at the peak), 5GB if --nd-args has --height (4.0 GB), 2GB for the FD alone;
# disk 0.65 GB per staged dk2nu file + 4 GB; lifetime 6 min per file with the ND (12 with --height, which
# doubles the time), 2 min for the FD alone, at least 2 h.
MEMORY="auto"
DISK_REQ="auto"
LIFETIME="auto"
USAGE_MODEL="DEDICATED,OPPORTUNISTIC"
DRY_RUN=false
TEST_MODE=false
FORCE_TAR=false
SPACK_SETUP=""              # default: that of the job script
SPACK_ENV_NAME=""           # default: that of the job script

usage() {
  cat <<EOF
Usage: $(basename "$0") -d <ND|FD|BOTH> [options] [-- <extra jobsub_submit args>]

Required:
  -d, --detector <ND|FD|BOTH>   Detector(s); BOTH makes both files in the same job
  -v, --version <tag>           Version directory of the dk2nu files, e.g. v4.0.0

Physics / dataset options:
  -m, --macro <name>            Macro name                      [default: $MACRO]
  -c, --current <name>          neutrino | antineutrino         [default: $CURRENT]
  -p, --physics-list <name>     Physics list                    [default: $PHYSICS_LIST]
      --disk <name>             Input disk (scratch|persistent) [default: $DISK]
      --out-disk <name>         Output disk                     [default: $OUT_DISK]
      --user <name>             /pnfs user for input & output   [default: $PRISM_USER]
      --input-user <name>       /pnfs user of the dk2nu files, if another one than --user
      --subdir <name>           Last directory of the output    [default: $OUT_SUBDIR]
      --nd-args "<options>"     Extra prismHist options for the ND, e.g. "--height 300 --decay-position --angle"
      --fd-args "<options>"     Extra prismHist options for the FD, e.g.
                                "--xsec-graph-file /cvmfs/.../xsec_graphs.root"

Job splitting options:
      --chunk <n>               Files per job                   [default: $CHUNK_SIZE]
      --total-files <n>         Total input files               [default: $TOTAL_FILES]
      --indices <i,j,k>         Only (re)run these chunk indices (0-based;
                                chunk k covers files k*chunk+1 .. (k+1)*chunk)
  -N, --njobs <n>               Override the computed number of jobs
      --allow-missing           Leave out a dk2nu file that cannot be copied (after three
                                attempts) instead of failing the job. The normalization
                                stays right: the POT is counted from the files read.

Submission options:
      --memory <val>            jobsub memory request             [default: auto -> 4GB with ND (5GB with --height), 2GB FD alone]
      --job-disk <val>          jobsub disk request               [default: auto -> 0.65 GB x chunk + 4 GB]
      --lifetime <val>          jobsub expected lifetime          [default: auto -> 6 min x chunk (12 with --height, FD alone 2), >= 2h]
      --usage-model <val>       jobsub usage_model                [default: $USAGE_MODEL]
      --app-dir <path>          Top directory of g4lbnf           [default: $APP_DIR]
      --exe <path>              prismHist executable              [default: <app-dir>/bin/prismHist]
      --spack-setup <file>      Spack setup script of the job     [default: that of $JOB_SCRIPT_NAME]
      --spack-env <name>        Spack environment of the job      [default: that of $JOB_SCRIPT_NAME]
      --force-tar               Rebuild the tarball even if up to date
      --test                    Submit a single job (index 0) only, into the
                                output directory <subdir>_test_<date>_<time>
      --dry-run                 Print the jobsub command without submitting
  -h, --help                    Show this help

Everything after "--" is appended to jobsub_submit verbatim.
EOF
}

##################################################
#   Parse arguments
##################################################
need_value() {
  if [[ -z "${2:-}" ]]; then
    echo "[ERROR] Option $1 requires a value." >&2
    exit 1
  fi
}

EXTRA_JOBSUB_ARGS=()
while (( $# > 0 )); do
  case "$1" in
    -d|--detector)      need_value "$1" "${2:-}"; DETECTOR="$2"; shift 2 ;;
    -m|--macro)         need_value "$1" "${2:-}"; MACRO="$2"; shift 2 ;;
    -c|--current)       need_value "$1" "${2:-}"; CURRENT="$2"; shift 2 ;;
    -v|--version)       need_value "$1" "${2:-}"; VERSION="$2"; shift 2 ;;
    -p|--physics-list)  need_value "$1" "${2:-}"; PHYSICS_LIST="$2"; shift 2 ;;
    --disk)             need_value "$1" "${2:-}"; DISK="$2"; shift 2 ;;
    --out-disk)         need_value "$1" "${2:-}"; OUT_DISK="$2"; shift 2 ;;
    --user)             need_value "$1" "${2:-}"; PRISM_USER="$2"; shift 2 ;;
    --input-user)       need_value "$1" "${2:-}"; INPUT_USER="$2"; shift 2 ;;
    --subdir)           need_value "$1" "${2:-}"; OUT_SUBDIR="$2"; shift 2 ;;
    --nd-args)          need_value "$1" "${2:-}"; ND_ARGS="$2"; shift 2 ;;
    --fd-args)          need_value "$1" "${2:-}"; FD_ARGS="$2"; shift 2 ;;
    --chunk)            need_value "$1" "${2:-}"; CHUNK_SIZE="$2"; shift 2 ;;
    --total-files)      need_value "$1" "${2:-}"; TOTAL_FILES="$2"; shift 2 ;;
    --indices)          need_value "$1" "${2:-}"; INDICES="${2// /}"; shift 2 ;;
    -N|--njobs)         need_value "$1" "${2:-}"; NJOBS_OVERRIDE="$2"; shift 2 ;;
    --memory)           need_value "$1" "${2:-}"; MEMORY="$2"; shift 2 ;;
    --job-disk)         need_value "$1" "${2:-}"; DISK_REQ="$2"; shift 2 ;;
    --lifetime)         need_value "$1" "${2:-}"; LIFETIME="$2"; shift 2 ;;
    --usage-model)      need_value "$1" "${2:-}"; USAGE_MODEL="$2"; shift 2 ;;
    --app-dir)          need_value "$1" "${2:-}"; APP_DIR="$2"; shift 2 ;;
    --spack-setup)      need_value "$1" "${2:-}"; SPACK_SETUP="$2"; shift 2 ;;
    --spack-env)        need_value "$1" "${2:-}"; SPACK_ENV_NAME="$2"; shift 2 ;;
    --exe)              need_value "$1" "${2:-}"; EXE_PATH="$2"; shift 2 ;;
    --allow-missing)    ALLOW_MISSING=true; shift ;;
    --force-tar)        FORCE_TAR=true; shift ;;
    --test)             TEST_MODE=true; shift ;;
    --dry-run)          DRY_RUN=true; shift ;;
    -h|--help)          usage; exit 0 ;;
    --)                 shift; EXTRA_JOBSUB_ARGS=("$@"); break ;;
    *) echo "[ERROR] Unknown argument: $1" >&2; usage >&2; exit 1 ;;
  esac
done

##################################################
#   Validate inputs
##################################################
DETECTOR_UC=$(printf '%s' "$DETECTOR" | tr '[:lower:]' '[:upper:]')
case "$DETECTOR_UC" in
  ND)        DETECTORS="ND" ;;
  FD)        DETECTORS="FD" ;;
  BOTH|ALL)  DETECTORS="ND,FD" ;;
  "")        echo "[ERROR] --detector is required (ND, FD, or BOTH)." >&2; usage >&2; exit 1 ;;
  *)         echo "[ERROR] Bad --detector \"$DETECTOR\" (want ND, FD, or BOTH)." >&2; exit 1 ;;
esac

case "$CURRENT" in
  neutrino|antineutrino) ;;
  *) echo "[ERROR] Bad --current \"$CURRENT\" (want neutrino or antineutrino)." >&2; exit 1 ;;
esac

for n in "$CHUNK_SIZE" "$TOTAL_FILES"; do
  if ! [[ "$n" =~ ^[0-9]+$ ]]; then
    echo "[ERROR] --chunk/--total-files must be integers (got \"$n\")." >&2; exit 1
  fi
done
if (( CHUNK_SIZE < 1 || TOTAL_FILES < 1 )); then
  echo "[ERROR] --chunk and --total-files must be >= 1." >&2; exit 1
fi

if [[ -n "$INDICES" ]] && ! [[ "$INDICES" =~ ^[0-9]+(,[0-9]+)*$ ]]; then
  echo "[ERROR] --indices must be a comma-separated list of integers (got \"$INDICES\")." >&2
  exit 1
fi

# The job gets these through the environment, where a space is not safe: "__" stands for it.
for a in "$ND_ARGS" "$FD_ARGS"; do
  if [[ "$a" == *__* ]]; then
    echo "[ERROR] --nd-args/--fd-args may not contain \"__\" (got \"$a\")." >&2; exit 1
  fi
done
if [[ "$DETECTORS" != *ND* && -n "$ND_ARGS" ]] || [[ "$DETECTORS" != *FD* && -n "$FD_ARGS" ]]; then
  echo "[ERROR] --nd-args/--fd-args given for a detector that is not submitted." >&2; exit 1
fi
ND_ARGS_ENV=$(printf '%s' "$ND_ARGS" | tr -s ' ' | sed -e 's/^ //' -e 's/ $//' -e 's/ /__/g')
FD_ARGS_ENV=$(printf '%s' "$FD_ARGS" | tr -s ' ' | sed -e 's/^ //' -e 's/ $//' -e 's/ /__/g')

if [[ -z "$INPUT_USER" ]]; then INPUT_USER="$PRISM_USER"; fi
DK2NU_TOP="/pnfs/dune/${DISK}/users/${INPUT_USER}/fluxfiles/g4lbne"
if [[ -z "$VERSION" ]]; then
  echo "[ERROR] --version is required: the version directory of the dk2nu files." >&2
  for d in "$DK2NU_TOP"/*/"$PHYSICS_LIST/$MACRO/$CURRENT"; do
    if [[ -d "$d" ]]; then v="${d#"$DK2NU_TOP"/}"; echo "        $MACRO / $CURRENT exists in ${v%%/*}" >&2; fi
  done
  exit 1
fi

if [[ -z "$EXE_PATH" ]]; then EXE_PATH="$APP_DIR/bin/$EXE_NAME"; fi
if [[ ! -f "$EXE_PATH" ]]; then
  echo "[ERROR] Executable not found: $EXE_PATH (build it first, or give --exe)." >&2
  exit 1
fi
TARBALL="$APP_DIR/$TARBALL_NAME"

JOB_SCRIPT="$SCRIPT_DIR/$JOB_SCRIPT_NAME"
if [[ ! -f "$JOB_SCRIPT" ]]; then
  echo "[ERROR] Job script not found: $JOB_SCRIPT" >&2
  exit 1
fi

##################################################
#   Number of jobs
##################################################
if [[ -n "$INDICES" ]]; then
  IFS=',' read -r -a INDEX_ARR <<< "$INDICES"
  NJOBS=${#INDEX_ARR[@]}
elif [[ -n "$NJOBS_OVERRIDE" ]]; then
  NJOBS="$NJOBS_OVERRIDE"
else
  NJOBS=$(( (TOTAL_FILES + CHUNK_SIZE - 1) / CHUNK_SIZE ))
fi
if $TEST_MODE; then
  NJOBS=1
  # its own directory: dCache does not overwrite, so a test output would block the real chunk
  OUT_SUBDIR="${OUT_SUBDIR}_test_$(date +%Y%m%d_%H%M%S)"
fi

##################################################
#   Are the dk2nu files of these jobs there?
#   (a job fails on a missing file, unless --allow-missing)
##################################################
INPUT_DIR="$DK2NU_TOP/$VERSION/$PHYSICS_LIST/$MACRO/$CURRENT/flux"
if [[ ! -d "/pnfs/dune/$DISK" ]]; then
  echo "[WARNING] /pnfs is not mounted here: the dk2nu files are not checked."
else
  read -r NEEDED NMISSING MISSING_FILES <<< "$(ls "$INPUT_DIR" 2>/dev/null |
    awk -v total="$TOTAL_FILES" -v chunk="$CHUNK_SIZE" -v jobs="$NJOBS" -v list="$INDICES" '
      /\.dk2nu\.root$/ { sub(/\.dk2nu\.root$/, ""); sub(/.*_/, ""); there[$0 + 0] = 1 }
      END {
        n = split(list, index_of, ",")
        for (j = 1; j <= jobs; j++) {
          k = n ? index_of[j] : j - 1
          for (i = k * chunk + 1; i <= (k + 1) * chunk && i <= total; i++) {
            needed++
            if (!(i in there)) { missing++; if (missing <= 10) first = first " " i }
          }
        }
        print needed + 0, missing + 0, first
      }')"
  echo "[INFO] dk2nu files in $INPUT_DIR: $((NEEDED - NMISSING)) of the $NEEDED that are needed"
  if (( NMISSING > 0 )); then
    echo "[WARNING] Missing: $MISSING_FILES$( (( NMISSING > 10 )) && echo " ..." || true)"
    if (( NMISSING == NEEDED )) || { ! $ALLOW_MISSING && ! $DRY_RUN; }; then
      echo "[ERROR] Not submitting. Check --version, --macro and --current, or leave the missing files out with --allow-missing." >&2
      exit 1
    fi
  fi
fi

##################################################
#   Resource requests
##################################################
if [[ "$MEMORY" == "auto" ]]; then
  if [[ "$ND_ARGS" == *--height* ]]; then MEM_OPT="5GB"
  elif [[ "$DETECTORS" == *ND* ]]; then MEM_OPT="4GB"
  else MEM_OPT="2GB"; fi
else MEM_OPT="$MEMORY"; fi
if [[ "$DISK_REQ" == "auto" ]]; then
  DISK_OPT="$(( (CHUNK_SIZE * 65 + 99) / 100 + 4 ))GB"
else DISK_OPT="$DISK_REQ"; fi
if [[ "$LIFETIME" == "auto" ]]; then
  if [[ "$ND_ARGS" == *--height* ]]; then MIN_PER_FILE=12
  elif [[ "$DETECTORS" == *ND* ]]; then MIN_PER_FILE=6
  else MIN_PER_FILE=2; fi
  HOURS=$(( (CHUNK_SIZE * MIN_PER_FILE + 59) / 60 ))
  if (( HOURS < 2 )); then HOURS=2; fi
  LIFE_OPT="${HOURS}h"
else LIFE_OPT="$LIFETIME"; fi

##################################################
#   Build the tarball: the executable alone
#   (skip if it is not newer than the tarball)
##################################################
chmod +x "$EXE_PATH" "$JOB_SCRIPT"

if $FORCE_TAR || [[ ! -f "$TARBALL" || "$EXE_PATH" -nt "$TARBALL" ]]; then
  echo "[INFO] Building tarball: $TARBALL"
  if $DRY_RUN; then
    echo "[DRY-RUN] tar -C \"$(dirname "$EXE_PATH")\" -czf \"$TARBALL\" \"$(basename "$EXE_PATH")\""
  else
    tar -C "$(dirname "$EXE_PATH")" -czf "$TARBALL" "$(basename "$EXE_PATH")"
  fi
else
  echo "[INFO] Tarball up to date, skipping tar: $TARBALL"
fi

##################################################
#   Submit
##################################################
EVARS=(
  -e "DETECTORS=$DETECTORS"
  -e "CURRENT=$CURRENT"
  -e "MACRO=$MACRO"
  -e "VERSION=$VERSION"
  -e "PHYSICS_LIST=$PHYSICS_LIST"
  -e "DISK=$DISK"
  -e "OUT_DISK=$OUT_DISK"
  -e "PRISM_USER=$PRISM_USER"
  -e "INPUT_USER=$INPUT_USER"
  -e "CHUNK_SIZE=$CHUNK_SIZE"
  -e "TOTAL_FILES=$TOTAL_FILES"
  -e "OUT_SUBDIR=$OUT_SUBDIR"
  -e "EXE_NAME=$(basename "$EXE_PATH")"
)
if [[ -n "$ND_ARGS_ENV" ]]; then EVARS+=( -e "ND_ARGS=$ND_ARGS_ENV" ); fi
if [[ -n "$FD_ARGS_ENV" ]]; then EVARS+=( -e "FD_ARGS=$FD_ARGS_ENV" ); fi
if [[ -n "$INDICES" ]]; then EVARS+=( -e "INDEX_LIST=$INDICES" ); fi
if $ALLOW_MISSING; then EVARS+=( -e "ALLOW_MISSING=yes" ); fi
if [[ -n "$SPACK_SETUP" ]]; then EVARS+=( -e "G4LBNF_SPACK_SETUP=$SPACK_SETUP" ); fi
if [[ -n "$SPACK_ENV_NAME" ]]; then EVARS+=( -e "G4LBNF_SPACK_ENV=$SPACK_ENV_NAME" ); fi

CMD=(
  jobsub_submit
  -G dune
  -N "$NJOBS"
  --mail_on_error
  --resource-provides=usage_model="$USAGE_MODEL"
  --memory="$MEM_OPT"
  --disk="$DISK_OPT"
  --expected-lifetime="$LIFE_OPT"
  "${EVARS[@]}"
  --tar_file_name="dropbox://$TARBALL"
  ${EXTRA_JOBSUB_ARGS[@]+"${EXTRA_JOBSUB_ARGS[@]}"}
  "file://$JOB_SCRIPT"
)

OUTPUT_DIR="/pnfs/dune/${OUT_DISK}/users/${PRISM_USER}/fluxfiles/g4lbne/${VERSION}/${PHYSICS_LIST}/${MACRO}/${CURRENT}/${OUT_SUBDIR}"

echo ""
echo "[INFO] ---- $DETECTORS : $NJOBS job(s) x $CHUNK_SIZE files, $MACRO / $CURRENT, mem=$MEM_OPT disk=$DISK_OPT life=$LIFE_OPT ----"
echo "[INFO] Executable: $EXE_PATH"
echo "[INFO] Output:     $OUTPUT_DIR"
printf '[INFO] '
printf '%q ' "${CMD[@]}"
echo ""

if $DRY_RUN; then
  echo "[DRY-RUN] Not submitting."
else
  "${CMD[@]}"
fi

echo ""
echo "[DONE] Submission processed."
