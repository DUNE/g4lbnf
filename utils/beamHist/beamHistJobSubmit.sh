#!/bin/bash
# Submits beamHistJob.sh: beamHist over a whole dk2nu production, in chunks of files, at several points.
#
#   beamHistJobSubmit.sh -v v4.0.0 -m OfficialEngDesignSept2021 -c neutrino [--planes "z574 FD"] [--dry-run | --test]
#
# Points: for each plane of --planes (z574 = 57400 cm, z562 = 56211.79 cm) the centers of six 5 cm off-axis bins of
# prismHist (on axis, 6, 12, 18, 24, 30 m), and for FD the far detector. Default: z574 FD. Or any points, with
# --points "name:x:y:z,name:x:y:z" (cm). The output is one file per point and job: merge the files of a point with
# mergeBeamHist.py, not with hadd (each file is already normalized).
# dCache does not overwrite: a second submission must not name a point that is already there.
# All options: -h.

set -euo pipefail
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
APP_DIR=$(cd "$SCRIPT_DIR/.." && pwd)   # top directory of g4lbnf: the build copies this script to bin/
EXE="$APP_DIR/bin/beamHist"; VERSION=""; MACRO="OfficialEngDesignSept2021"; CURRENT=""
PHYSICS_LIST="QGSP_BERT"; DISK="scratch"; OUT_DISK="scratch"
PRISM_USER="${USER:-$(id -un)}"; INPUT_USER=""
CHUNK_SIZE=25; TOTAL_FILES=5000; OUT_SUBDIR="beamHist"
PLANES="z574 FD"; POINTS=""; BEAMHIST_ARGS=""; INDICES=""
MEMORY="2GB"; DISK_REQ="21GB"; LIFETIME="8h"
SPACK_SETUP=""; SPACK_ENV_NAME=""   # default: those of beamHistJob.sh
DRY_RUN=false; TEST_MODE=false

usage() {
  cat <<EOF
Usage: $(basename "$0") -v <version> -c <neutrino|antineutrino> [options]

  -v, --version <tag>         Version directory of the dk2nu files, e.g. v4.0.0 (required)
  -c, --current <name>        neutrino | antineutrino (required)
  -m, --macro <name>          Macro name                              [default: $MACRO]
  -p, --physics-list <name>   Physics list                            [default: $PHYSICS_LIST]
      --user <name>           /pnfs user for input and output         [default: $PRISM_USER]
      --input-user <name>     /pnfs user of the dk2nu files, if another one than --user
      --disk <name>           Input disk (scratch|persistent)         [default: $DISK]
      --out-disk <name>       Output disk                             [default: $OUT_DISK]
      --subdir <name>         Last directory of the output            [default: $OUT_SUBDIR]
      --planes "<list>"       z574, z562, FD                          [default: $PLANES]
      --points "<list>"       name:x:y:z,... in cm, instead of --planes
      --beamhist-args "<o>"   Extra beamHist options
      --chunk <n>             Files per job                           [default: $CHUNK_SIZE]
      --total-files <n>       Total input files                       [default: $TOTAL_FILES]
      --indices <i,j,k>       Only (re)run these jobs (0-based)
      --lifetime <val>        jobsub expected lifetime                [default: $LIFETIME]
      --exe <path>            beamHist executable                     [default: $EXE]
      --spack-setup <file>    Spack setup script of the job           [default: that of beamHistJob.sh]
      --spack-env <name>      Spack environment of the job            [default: that of beamHistJob.sh]
      --test                  One job, into the output directory <subdir>_test_<date>_<time>
      --dry-run               Print the jobsub command without submitting
EOF
}

need_value() { if [[ -z "${2:-}" ]]; then echo "[ERROR] Option $1 requires a value." >&2; exit 1; fi; }
while (( $# > 0 )); do
  case "$1" in
    --exe)            need_value "$1" "${2:-}"; EXE="$2"; shift 2 ;;
    -v|--version)     need_value "$1" "${2:-}"; VERSION="$2"; shift 2 ;;
    -m|--macro)       need_value "$1" "${2:-}"; MACRO="$2"; shift 2 ;;
    -c|--current)     need_value "$1" "${2:-}"; CURRENT="$2"; shift 2 ;;
    -p|--physics-list) need_value "$1" "${2:-}"; PHYSICS_LIST="$2"; shift 2 ;;
    --user)           need_value "$1" "${2:-}"; PRISM_USER="$2"; shift 2 ;;
    --input-user)     need_value "$1" "${2:-}"; INPUT_USER="$2"; shift 2 ;;
    --disk)           need_value "$1" "${2:-}"; DISK="$2"; shift 2 ;;
    --out-disk)       need_value "$1" "${2:-}"; OUT_DISK="$2"; shift 2 ;;
    --spack-setup)    need_value "$1" "${2:-}"; SPACK_SETUP="$2"; shift 2 ;;
    --spack-env)      need_value "$1" "${2:-}"; SPACK_ENV_NAME="$2"; shift 2 ;;
    --planes)         need_value "$1" "${2:-}"; PLANES="$2"; shift 2 ;;
    --points)         need_value "$1" "${2:-}"; POINTS="$2"; shift 2 ;;
    --beamhist-args)  need_value "$1" "${2:-}"; BEAMHIST_ARGS="$2"; shift 2 ;;
    --subdir)         need_value "$1" "${2:-}"; OUT_SUBDIR="$2"; shift 2 ;;
    --chunk)          need_value "$1" "${2:-}"; CHUNK_SIZE="$2"; shift 2 ;;
    --total-files)    need_value "$1" "${2:-}"; TOTAL_FILES="$2"; shift 2 ;;
    --indices)        need_value "$1" "${2:-}"; INDICES="${2// /}"; shift 2 ;;
    --lifetime)       need_value "$1" "${2:-}"; LIFETIME="$2"; shift 2 ;;
    --test)           TEST_MODE=true; shift ;;
    --dry-run)        DRY_RUN=true; shift ;;
    -h|--help)        usage; exit 0 ;;
    *) echo "[ERROR] Unknown argument: $1" >&2; usage >&2; exit 1 ;;
  esac
done
if [[ -z "$VERSION" || ! "$CURRENT" =~ ^(neutrino|antineutrino)$ ]]; then
  echo "[ERROR] --version and --current (neutrino or antineutrino) are required." >&2; usage >&2; exit 1
fi
if [[ -z "$INPUT_USER" ]]; then INPUT_USER="$PRISM_USER"; fi
[[ -f "$EXE" ]] || { echo "[ERROR] Executable not found: $EXE (build it first, or give --exe)." >&2; exit 1; }
if [[ -z "$POINTS" ]]; then
  for plane in $PLANES; do
    case "$plane" in
      z574) z=57400 ;;
      z562) z=56211.79 ;;
      FD)   POINTS+="FD:0:0:129700000,"; continue ;;
      *)    echo "[ERROR] Bad --planes entry \"$plane\" (want z574, z562, FD)." >&2; exit 1 ;;
    esac
    for p in OA00:-2.5 OA06:-602.5 OA12:-1202.5 OA18:-1802.5 OA24:-2402.5 OA30:-3002.5; do
      POINTS+="${plane}_${p%%:*}:${p#*:}:0:$z,"
    done
  done
  POINTS=${POINTS%,}
fi

NJOBS=$(( (TOTAL_FILES + CHUNK_SIZE - 1) / CHUNK_SIZE ))
if [[ -n "$INDICES" ]]; then IFS=',' read -r -a INDEX_ARR <<< "$INDICES"; NJOBS=${#INDEX_ARR[@]}; fi
if $TEST_MODE; then NJOBS=1; OUT_SUBDIR="${OUT_SUBDIR}_test_$(date +%Y%m%d_%H%M%S)"; fi

INPUT_DIR="/pnfs/dune/${DISK}/users/${INPUT_USER}/fluxfiles/g4lbne/${VERSION}/${PHYSICS_LIST}/${MACRO}/${CURRENT}/flux"
NFOUND=$(ls "$INPUT_DIR" 2>/dev/null | grep -c '\.dk2nu\.root$' || true)
echo "[INFO] dk2nu files in $INPUT_DIR: $NFOUND"
if (( NFOUND < TOTAL_FILES )) && ! $DRY_RUN; then
  echo "[ERROR] Fewer than the $TOTAL_FILES files of --total-files. Not submitting." >&2; exit 1
fi

TARBALL="$APP_DIR/beamHist_exec.tar.gz"
chmod +x "$EXE" "$SCRIPT_DIR/beamHistJob.sh"
if [[ ! -f "$TARBALL" || "$EXE" -nt "$TARBALL" ]]; then
  echo "[INFO] Building tarball: $TARBALL"
  $DRY_RUN || tar -C "$(dirname "$EXE")" -czf "$TARBALL" "$(basename "$EXE")"
fi

EVARS=( -e "CURRENT=$CURRENT" -e "MACRO=$MACRO" -e "VERSION=$VERSION" -e "PHYSICS_LIST=$PHYSICS_LIST"
        -e "PRISM_USER=$PRISM_USER" -e "CHUNK_SIZE=$CHUNK_SIZE" -e "TOTAL_FILES=$TOTAL_FILES"
        -e "OUT_SUBDIR=$OUT_SUBDIR" -e "POINTS=$POINTS" -e "DISK=$DISK" -e "OUT_DISK=$OUT_DISK" -e "INPUT_USER=$INPUT_USER" )
if [[ -n "$SPACK_SETUP" ]]; then EVARS+=( -e "G4LBNF_SPACK_SETUP=$SPACK_SETUP" ); fi
if [[ -n "$SPACK_ENV_NAME" ]]; then EVARS+=( -e "G4LBNF_SPACK_ENV=$SPACK_ENV_NAME" ); fi
if [[ -n "$BEAMHIST_ARGS" ]]; then EVARS+=( -e "BEAMHIST_ARGS=$(printf '%s' "$BEAMHIST_ARGS" | tr -s ' ' | sed -e 's/^ //' -e 's/ $//' -e 's/ /__/g')" ); fi
if [[ -n "$INDICES" ]]; then EVARS+=( -e "INDEX_LIST=$INDICES" ); fi
CMD=( jobsub_submit -G dune -N "$NJOBS" --mail_on_error --resource-provides=usage_model=DEDICATED,OPPORTUNISTIC
      --memory="$MEMORY" --disk="$DISK_REQ" --expected-lifetime="$LIFETIME" "${EVARS[@]}"
      --tar_file_name="dropbox://$TARBALL" "file://$SCRIPT_DIR/beamHistJob.sh" )

echo "[INFO] ---- beamHist : $NJOBS job(s) x $CHUNK_SIZE files, $MACRO / $CURRENT, $(tr ',' '\n' <<< "$POINTS" | wc -l | tr -d ' ') points, mem=$MEMORY disk=$DISK_REQ life=$LIFETIME ----"
echo "[INFO] Output: /pnfs/dune/${OUT_DISK}/users/${PRISM_USER}/fluxfiles/g4lbne/${VERSION}/${PHYSICS_LIST}/${MACRO}/${CURRENT}/${OUT_SUBDIR}"
printf '[INFO] '; printf '%q ' "${CMD[@]}"; echo ""
if $DRY_RUN; then echo "[DRY-RUN] Not submitting."; else "${CMD[@]}"; fi
echo "[DONE] Submission processed."
