#!/bin/sh
# Run dudect (statistics only) and RTLF, through the ct-fuzzing-toolchain, on the saved measurements of a module.
#
# usage: ct_tests/run_statistics.sh <module> | all
#
# The measurements are read from ct_tests/measurements/ (collected with measure_remote.sh); nothing is measured here.
# environment:
#   CT_TOOLCHAIN  path of a checkout of the toolchain project (default: ../adjonyok-project)
#   CT_IMAGE      Docker image of the toolchain (default: olivierkoffi/ct-fuzzing-toolchain:2026-12-21)
#   CT_WORK       directory for the outputs of the tools (default: build/ct_statistical/<module>_<date and time>, always a new one)
#   CT_JOBS       number of parallel jobs (default: 4)
#   CT_RESUME     with CT_WORK set to the directory of an earlier run: run RTLF again only where it was stopped
#                 by the time limit of the toolchain (see below), keep the other outputs, and collect again
# The batch size of each target, the parameters of RTLF and its two values of Delta are read from the committed
# files ct_tests/entry_points/dudect/<module>_runs.json and ct_tests/entry_points/rtlf/<module>.json.
set -e
REPO=$(cd "$(dirname "$0")/.." && pwd)
TOOLCHAIN=${CT_TOOLCHAIN:-$REPO/../adjonyok-project}
IMAGE=${CT_IMAGE:-olivierkoffi/ct-fuzzing-toolchain:2026-12-21}
if [ "$1" = all ]; then
  STATUS=0
  for F in "$REPO"/ct_tests/targets/*.py; do "$0" "$(basename "$F" .py)" || STATUS=1; done
  exit $STATUS
fi
MODULE=$1
WORK=${CT_WORK:-$REPO/build/ct_statistical/${MODULE}_$(date +%Y%m%d_%H%M%S)}
mkdir -p "$WORK" "$REPO/ct_tests/results_statistical"
# without a checkout of the toolchain, an empty directory is mounted and the toolchain of the image is used
[ -d "$TOOLCHAIN/ct-tools" ] || { TOOLCHAIN="$WORK/no_toolchain_checkout"; mkdir -p "$TOOLCHAIN"; }
docker run --rm -e CT_RESUME -v "$REPO":/repo:ro -v "$TOOLCHAIN":/toolchain:ro -v "$WORK":/work -w /work "$IMAGE" \
  sh /repo/ct_tests/in_container_statistics.sh "$MODULE" "${CT_JOBS:-4}"
# The toolchain stops an RTLF run after 30 minutes of the clock of the container. When the host is suspended during
# the run (a laptop which goes to sleep), the clock jumps and runs are stopped which had hardly started:
# such a result is not a result of the tool, and it is not stored. Keep the host awake (caffeinate, on macOS) and run again.
CUT=$(grep -l "exceeded 1800s" "$WORK"/rtlf/*.toolchain.log "$WORK"/rtlf_noise_floor/*.toolchain.log 2>/dev/null || true)
if [ -n "$CUT" ]; then
  echo "$MODULE: RTLF runs stopped by the time limit of the toolchain, results NOT stored:"; echo "$CUT" | sed 's|_measurements.csv.toolchain.log||; s|.*/\(rtlf[a-z_]*\)/|  \1: |'
  exit 1
fi
cp "$WORK/statistics.json" "$REPO/ct_tests/results_statistical/$MODULE.json"
cp "$WORK/versions_statistical.txt" "$REPO/ct_tests/results_statistical/versions.txt"
