#!/bin/sh
# Run Timecop and Binsec, through the ct-fuzzing-toolchain, on the targets of one module.
#
# usage: ct_tests/run.sh <module> [target ...]
#
# The entry points and the policy are the committed files ct_tests/entry_points/{timecop,binsec,policy}/<module>*.json;
# the run stops if they are not the ones generated from ct_tests/targets (python3 ct_tests/make_entry_point.py tree).
#
# environment:
#   CT_TOOLCHAIN  path of a checkout of the toolchain project (default: ../adjonyok-project)
#   CT_IMAGE      Docker image of the toolchain (default: olivierkoffi/ct-fuzzing-toolchain:2026-12-21)
#   CT_WORK       directory for the outputs of the tools (default: build/ct/<module>, large: it contains core snapshots)
#   CT_JOBS       number of parallel jobs (default: 4)
#   CT_TIMEOUT    timeout of a target, in seconds (default: 300)
set -e
REPO=$(cd "$(dirname "$0")/.." && pwd)
MODULE=$1; shift
TOOLCHAIN=${CT_TOOLCHAIN:-$REPO/../adjonyok-project}
IMAGE=${CT_IMAGE:-olivierkoffi/ct-fuzzing-toolchain:2026-12-21}
WORK=${CT_WORK:-$REPO/build/ct/$MODULE}
mkdir -p "$WORK" "$REPO/ct_tests/results"
# without a checkout of the toolchain, an empty directory is mounted and the toolchain of the image is used
[ -d "$TOOLCHAIN/ct-tools" ] || { TOOLCHAIN="$WORK/no_toolchain_checkout"; mkdir -p "$TOOLCHAIN"; }
docker run --rm -e CT_TIMEOUT="${CT_TIMEOUT:-300}" -v "$REPO":/repo:ro -v "$TOOLCHAIN":/toolchain:ro -v "$WORK":/work -w /work "$IMAGE" \
  sh /repo/ct_tests/in_container.sh "$MODULE" "${CT_JOBS:-4}" "$@"
# when a subset of the targets is run, the results of the module are not replaced
if [ $# -eq 0 ]; then
  cp "$WORK/captures.json" "$REPO/ct_tests/results/$MODULE.json"
  cp "$WORK/versions.txt" "$REPO/ct_tests/results/versions.txt"
  (cd "$TOOLCHAIN" && git rev-parse HEAD 2>/dev/null) > "$REPO/ct_tests/results/toolchain_commit.txt" || true
fi
