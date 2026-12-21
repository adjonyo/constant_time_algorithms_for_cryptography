#!/bin/sh
# Run dudect (statistics only) and RTLF on a collection made with variants or repetitions:
# the A/A controls (ct_tests/measurements_controls) or the variants of the classes (ct_tests/measurements_investigation).
#
# usage: ct_tests/run_statistics_collection.sh controls | investigation
#
# Same tools, same parameters and same two values of Delta as run_statistics.sh (ct_tests/entry_points/rtlf/).
# The verdicts go to ct_tests/results_statistical/<name>.json. Environment: CT_TOOLCHAIN, CT_IMAGE, CT_WORK, CT_JOBS,
# and CT_RESUME (with CT_WORK set to the directory of an interrupted run: only the missing runs are made).
set -e
REPO=$(cd "$(dirname "$0")/.." && pwd)
NAME=$1
[ -d "$REPO/ct_tests/measurements_$NAME" ] || { sed -n '2,8p' "$0"; exit 2; }
TOOLCHAIN=${CT_TOOLCHAIN:-$REPO/../adjonyok-project}
IMAGE=${CT_IMAGE:-olivierkoffi/ct-fuzzing-toolchain:2026-12-21}
WORK=${CT_WORK:-$REPO/build/ct_statistical/${NAME}_$(date +%Y%m%d_%H%M%S)}
mkdir -p "$WORK"
# without a checkout of the toolchain, an empty directory is mounted and the toolchain of the image is used
[ -d "$TOOLCHAIN/ct-tools" ] || { TOOLCHAIN="$WORK/no_toolchain_checkout"; mkdir -p "$TOOLCHAIN"; }
docker run --rm -e CT_RESUME -v "$REPO":/repo:ro -v "$TOOLCHAIN":/toolchain:ro -v "$WORK":/work -w /work "$IMAGE" \
  python3 /repo/ct_tests/statistics_collection.py "$NAME" "${CT_JOBS:-4}"
CUT=$(grep -l "exceeded 1800s" "$WORK"/rtlf/*.toolchain.log "$WORK"/rtlf_noise_floor/*.toolchain.log 2>/dev/null || true)
if [ -n "$CUT" ]; then echo "RTLF runs stopped by the time limit of the toolchain, results NOT stored"; exit 1; fi
cp "$WORK/statistics.json" "$REPO/ct_tests/results_statistical/$NAME.json"
