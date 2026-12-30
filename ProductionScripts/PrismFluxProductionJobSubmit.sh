#!/bin/bash

##################################################
#
#   PrismFluxProductionJobSubmit.sh - one-stop submitter
#   for makeFluxHistogramsPrismL grid jobs (ND / FD).
#
#   chmod +x PrismFluxProductionJobSubmit.sh PrismFluxProductionJob.sh
#
#   Examples:
#     ./PrismFluxProductionJobSubmit.sh -l FD -m OEDS21_HornCEllipticityInducedBField_pX_1sigma -c antineutrino -v v4.0.0
#     ./PrismFluxProductionJobSubmit.sh -l ND -m OfficialEngDesignSept2021 -c neutrino -v v4.0.0
#     ./PrismFluxProductionJobSubmit.sh -l BOTH -m OfficialEngDesignSept2021 -c neutrino -v v4.0.0
#     ./PrismFluxProductionJobSubmit.sh -l FD -m ... -c antineutrino --indices 12,47,300   -v v4.0.0 # redo missing chunks
#     ./PrismFluxProductionJobSubmit.sh -l ND -m ... --test -v v4.0.0                                # single job
#     ./PrismFluxProductionJobSubmit.sh -l ND -m ... --dry-run -v v4.0.0                             # print, don't submit
#
#   2026/07/22 Yuri Bae) First release.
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
  if [[ "$(basename "$SCRIPT_DIR")" == "ProductionScripts" ]]; then
    APP_DIR=$(dirname "$SCRIPT_DIR")
  elif [[ -d "$SCRIPT_DIR/ProductionScripts" ]]; then
    APP_DIR="$SCRIPT_DIR"
  else
    APP_DIR="/exp/dune/app/users/${LOCAL_USER}/g4lbne"
  fi
fi
JOB_SCRIPT_NAME="PrismFluxProductionJob.sh"
TARBALL_NAME="PrismFluxProduction_exec.tar.gz"
EXE_NAME="makeFluxHistogramsPrismL"

LOCATION=""                 # ND | FD | BOTH (required)
MACRO="OfficialEngDesignSept2021"
CURRENT="neutrino"          # neutrino | antineutrino
VERSION=""                  # version directory of the dk2nu files (required)
PHYSICS_LIST="QGSP_BERT"
DISK="scratch"              # input disk
OUT_DISK="scratch"          # output disk
PRISM_USER="${LOCAL_USER}"
CHUNK_SIZE=10
TOTAL_FILES=5000
POT_PER_FILE=500000
DPRISM="auto"               # auto | LAr | GAr | MPD | SAND | ALL | none
TOLERATE_EXEC_FAIL="auto"   # auto | yes | no (auto = yes at FD, no at ND)
INDICES=""                  # comma-separated chunk indices (redo mode)
NJOBS_OVERRIDE=""
# auto = per-detector production values: FD 8GB/12GB/4h, ND 12GB/16GB/12h
# (ND jobs are heavier: osc+unosc DUNEPRISM 2-D passes over the same chunk).
MEMORY="auto"
DISK_REQ="auto"
LIFETIME="auto"
USAGE_MODEL="DEDICATED,OPPORTUNISTIC"
DRY_RUN=false
TEST_MODE=false
FORCE_TAR=false

usage() {
  cat <<EOF
Usage: $(basename "$0") -l <ND|FD|BOTH> [options] [-- <extra jobsub_submit args>]

Required:
  -l, --location <ND|FD|BOTH>   Detector location(s) to submit for

Physics / dataset options:
  -m, --macro <name>            Macro name                      [default: $MACRO]
  -c, --current <name>          neutrino | antineutrino         [default: $CURRENT]
  -v, --version <tag>           Version directory of the dk2nu files, e.g. v4.0.0 (required)
  -p, --physics-list <name>     Physics list                    [default: $PHYSICS_LIST]
      --disk <name>             Input disk (scratch|persistent) [default: $DISK]
      --out-disk <name>         Output disk                     [default: $OUT_DISK]
      --user <name>             /pnfs user for input & output   [default: $PRISM_USER]
      --dprism <opt>            auto|LAr|GAr|MPD|SAND|ALL|none  [default: $DPRISM]
                                (auto = LAr at ND, none at FD)
      --tolerate-exec-fail <v>  auto|yes|no — stage outputs even if the
                                executable exits nonzero (ROOT teardown
                                abort). auto = yes at FD, no at ND
                                                                [default: $TOLERATE_EXEC_FAIL]

Job splitting options:
      --chunk <n>               Files per job                   [default: $CHUNK_SIZE]
      --total-files <n>         Total input files               [default: $TOTAL_FILES]
      --pot <n>                 POT per input file              [default: $POT_PER_FILE]
      --indices <i,j,k>         Only (re)run these chunk indices (0-based;
                                chunk k covers files k*chunk+1 .. (k+1)*chunk)
  -N, --njobs <n>               Override the computed number of jobs

Submission options:
      --memory <val>            jobsub memory request             [default: auto -> FD 8GB,  ND 12GB]
      --job-disk <val>          jobsub disk request               [default: auto -> FD 12GB, ND 16GB]
      --lifetime <val>          jobsub expected lifetime          [default: auto -> FD 4h,   ND 12h]
      --usage-model <val>       jobsub usage_model                [default: $USAGE_MODEL]
      --app-dir <path>          Dir containing ProductionScripts/ [default: $APP_DIR]
      --force-tar               Rebuild the tarball even if up to date
      --test                    Submit a single job (index 0) only
      --dry-run                 Print the jobsub command(s) without submitting
  -h, --help                    Show this help

Everything after "--" is appended to jobsub_submit verbatim.
EOF
}

##################################################
#   Parse arguments
##################################################
need_value() {
  if [[ -z "${2:-}" || "${2:-}" == -* ]]; then
    echo "[ERROR] Option $1 requires a value." >&2
    exit 1
  fi
}

EXTRA_JOBSUB_ARGS=()
while (( $# > 0 )); do
  case "$1" in
    -l|--location)      need_value "$1" "${2:-}"; LOCATION="$2"; shift 2 ;;
    -m|--macro)         need_value "$1" "${2:-}"; MACRO="$2"; shift 2 ;;
    -c|--current)       need_value "$1" "${2:-}"; CURRENT="$2"; shift 2 ;;
    -v|--version)       need_value "$1" "${2:-}"; VERSION="$2"; shift 2 ;;
    -p|--physics-list)  need_value "$1" "${2:-}"; PHYSICS_LIST="$2"; shift 2 ;;
    --disk)             need_value "$1" "${2:-}"; DISK="$2"; shift 2 ;;
    --out-disk)         need_value "$1" "${2:-}"; OUT_DISK="$2"; shift 2 ;;
    --user)             need_value "$1" "${2:-}"; PRISM_USER="$2"; shift 2 ;;
    --dprism)           need_value "$1" "${2:-}"; DPRISM="$2"; shift 2 ;;
    --tolerate-exec-fail) need_value "$1" "${2:-}"; TOLERATE_EXEC_FAIL="$2"; shift 2 ;;
    --chunk)            need_value "$1" "${2:-}"; CHUNK_SIZE="$2"; shift 2 ;;
    --total-files)      need_value "$1" "${2:-}"; TOTAL_FILES="$2"; shift 2 ;;
    --pot)              need_value "$1" "${2:-}"; POT_PER_FILE="$2"; shift 2 ;;
    --indices)          need_value "$1" "${2:-}"; INDICES="${2// /}"; shift 2 ;;
    -N|--njobs)         need_value "$1" "${2:-}"; NJOBS_OVERRIDE="$2"; shift 2 ;;
    --memory)           need_value "$1" "${2:-}"; MEMORY="$2"; shift 2 ;;
    --job-disk)         need_value "$1" "${2:-}"; DISK_REQ="$2"; shift 2 ;;
    --lifetime)         need_value "$1" "${2:-}"; LIFETIME="$2"; shift 2 ;;
    --usage-model)      need_value "$1" "${2:-}"; USAGE_MODEL="$2"; shift 2 ;;
    --app-dir)          need_value "$1" "${2:-}"; APP_DIR="$2"; shift 2 ;;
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
LOCATION_UC=$(printf '%s' "$LOCATION" | tr '[:lower:]' '[:upper:]')
case "$LOCATION_UC" in
  ND|DUNEND)     LOCATIONS=(DUNEND) ;;
  FD|DUNEFD)     LOCATIONS=(DUNEFD) ;;
  BOTH|ALL)      LOCATIONS=(DUNEND DUNEFD) ;;
  "")            echo "[ERROR] --location is required (ND, FD, or BOTH)." >&2; usage >&2; exit 1 ;;
  *)             echo "[ERROR] Bad --location \"$LOCATION\" (want ND, FD, or BOTH)." >&2; exit 1 ;;
esac

case "$CURRENT" in
  neutrino|antineutrino) ;;
  *) echo "[ERROR] Bad --current \"$CURRENT\" (want neutrino or antineutrino)." >&2; exit 1 ;;
esac

if [[ -z "$VERSION" ]]; then
  echo "[ERROR] --version is required: the version directory of the dk2nu files, e.g. v4.0.0." >&2; exit 1
fi

for n in "$CHUNK_SIZE" "$TOTAL_FILES" "$POT_PER_FILE"; do
  if ! [[ "$n" =~ ^[0-9]+$ ]]; then
    echo "[ERROR] --chunk/--total-files/--pot must be integers (got \"$n\")." >&2; exit 1
  fi
done
if (( CHUNK_SIZE < 1 || TOTAL_FILES < 1 )); then
  echo "[ERROR] --chunk and --total-files must be >= 1." >&2; exit 1
fi

case "$DPRISM" in
  auto|LAr|GAr|MPD|SAND|ALL|none) ;;
  *) echo "[ERROR] Bad --dprism \"$DPRISM\" (want auto, LAr, GAr, MPD, SAND, ALL, or none)." >&2; exit 1 ;;
esac

# --DUNEPRISM at the FD makes the executable overwrite the FD position with
# ND geometry (makeFluxHistogramsPrismL.cc:187ff) — silently wrong output.
# Checked here, before anything submits, so a BOTH run can't half-submit.
if [[ "$DPRISM" != "auto" && "$DPRISM" != "none" ]]; then
  for LOC in "${LOCATIONS[@]}"; do
    if [[ "$LOC" == "DUNEFD" ]]; then
      echo "[ERROR] --dprism $DPRISM is invalid for the FD: the executable would place the" >&2
      echo "        FD at the ND hall z. Use --dprism auto (or none) when FD is included." >&2
      exit 1
    fi
  done
fi

case "$TOLERATE_EXEC_FAIL" in
  auto|yes|no) ;;
  *) echo "[ERROR] Bad --tolerate-exec-fail \"$TOLERATE_EXEC_FAIL\" (want auto, yes, or no)." >&2; exit 1 ;;
esac

if [[ -n "$INDICES" ]] && ! [[ "$INDICES" =~ ^[0-9]+(,[0-9]+)*$ ]]; then
  echo "[ERROR] --indices must be a comma-separated list of integers (got \"$INDICES\")." >&2
  exit 1
fi

if [[ -n "$INDICES" && ${#LOCATIONS[@]} -gt 1 ]]; then
  echo "[ERROR] --indices cannot be combined with -l BOTH: missing chunks differ per detector," >&2
  echo "        and dCache refuses to overwrite existing outputs. Submit ND and FD separately." >&2
  exit 1
fi

TARBALL="$APP_DIR/$TARBALL_NAME"
EXE_PATH="$APP_DIR/ProductionScripts/$EXE_NAME"

JOB_SCRIPT=""
for cand in "$SCRIPT_DIR/$JOB_SCRIPT_NAME" "$APP_DIR/$JOB_SCRIPT_NAME" "$APP_DIR/ProductionScripts/$JOB_SCRIPT_NAME"; do
  if [[ -f "$cand" ]]; then JOB_SCRIPT="$cand"; break; fi
done
if [[ -z "$JOB_SCRIPT" ]]; then
  echo "[ERROR] Job script $JOB_SCRIPT_NAME not found in $SCRIPT_DIR, $APP_DIR, or $APP_DIR/ProductionScripts." >&2
  exit 1
fi
if [[ ! -f "$EXE_PATH" ]]; then
  echo "[ERROR] Executable not found: $EXE_PATH (compile it first)." >&2; exit 1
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
fi

##################################################
#   Build the tarball (skip if nothing changed)
##################################################
chmod +x "$EXE_PATH" "$JOB_SCRIPT"

NEED_TAR=false
if $FORCE_TAR || [[ ! -f "$TARBALL" ]]; then
  NEED_TAR=true
elif [[ -n "$(find "$APP_DIR/ProductionScripts" -newer "$TARBALL" -print -quit)" ]]; then
  NEED_TAR=true
fi

if $NEED_TAR; then
  echo "[INFO] Building tarball: $TARBALL"
  if $DRY_RUN; then
    echo "[DRY-RUN] tar -C \"$APP_DIR\" -czf \"$TARBALL\" ProductionScripts"
  else
    tar -C "$APP_DIR" -czf "$TARBALL" ProductionScripts
  fi
else
  echo "[INFO] Tarball up to date, skipping tar: $TARBALL"
fi

##################################################
#   Submit
##################################################
for LOC in "${LOCATIONS[@]}"; do

  # Resolve DUNEPRISM option per location
  if [[ "$DPRISM" == "auto" ]]; then
    if [[ "$LOC" == "DUNEND" ]]; then DP_OPT="LAr"; else DP_OPT="none"; fi
  else
    DP_OPT="$DPRISM"
  fi

  # Resolve per-location resource requests
  if [[ "$MEMORY" == "auto" ]]; then
    if [[ "$LOC" == "DUNEND" ]]; then MEM_OPT="12GB"; else MEM_OPT="8GB"; fi
  else MEM_OPT="$MEMORY"; fi
  if [[ "$DISK_REQ" == "auto" ]]; then
    if [[ "$LOC" == "DUNEND" ]]; then DISK_OPT="16GB"; else DISK_OPT="12GB"; fi
  else DISK_OPT="$DISK_REQ"; fi
  if [[ "$LIFETIME" == "auto" ]]; then
    if [[ "$LOC" == "DUNEND" ]]; then LIFE_OPT="12h"; else LIFE_OPT="4h"; fi
  else LIFE_OPT="$LIFETIME"; fi


  EVARS=(
    -e "LOCATION=$LOC"
    -e "CURRENT=$CURRENT"
    -e "MACRO=$MACRO"
    -e "VERSION=$VERSION"
    -e "PHYSICS_LIST=$PHYSICS_LIST"
    -e "DISK=$DISK"
    -e "OUT_DISK=$OUT_DISK"
    -e "PRISM_USER=$PRISM_USER"
    -e "CHUNK_SIZE=$CHUNK_SIZE"
    -e "TOTAL_FILES=$TOTAL_FILES"
    -e "POT_PER_FILE=$POT_PER_FILE"
    -e "DUNEPRISM_OPT=$DP_OPT"
    -e "EXE_NAME=$EXE_NAME"
    -e "TOLERATE_EXEC_FAIL=$TOLERATE_EXEC_FAIL"
  )
  if [[ -n "$INDICES" ]]; then
    EVARS+=( -e "INDEX_LIST=$INDICES" )
  fi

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

  echo ""
  echo "[INFO] ---- $LOC : $NJOBS job(s), $MACRO / $CURRENT, DUNEPRISM='$DP_OPT', mem=$MEM_OPT disk=$DISK_OPT life=$LIFE_OPT ----"
  printf '[INFO] '
  printf '%q ' "${CMD[@]}"
  echo ""

  if $DRY_RUN; then
    echo "[DRY-RUN] Not submitting."
  else
    "${CMD[@]}"
  fi

done

echo ""
echo "[DONE] All submissions processed."