#!/bin/sh
# Run a tool of the ct-fuzzing-toolchain on the code of the exercises, in the Docker image of the toolchain.
#
# usage: ./ct.sh timecop <entry point> [target ...]
#        ./ct.sh binsec  <entry point> [target ...]
#        ./ct.sh gate <timecop|binsec> <entry point> <policy> [target ...]
#        ./ct.sh shell
#
# The entry point is a path relative to this directory, e.g. reading/entry_points/r01.json (with
# EX_SOLUTIONS=1 it may also be a path of ../exercises_solutions, e.g. toolchain/entry_points/t02.json).
# The library under test is made of the library of the book (src/) and of every C file of the exercises
# (<series>/*.c); it is compiled with the compiler flags written in the entry point.
#
# environment:
#   CT_TOOLCHAIN  path of a checkout of the toolchain project (default: ../../adjonyok-project)
#   CT_IMAGE      Docker image of the toolchain (default: olivierkoffi/ct-fuzzing-toolchain:2026-12-21)
#   EX_SOLUTIONS  1: a file of ../exercises_solutions/<series>/ replaces the file of the same name here
#   EX_WORK       directory for the outputs (default: build/ct, or ../exercises_solutions/build/ct)
#   CT_TIMEOUT    timeout of a target, in seconds (default: 300)
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/.." && pwd)
TOOLCHAIN=${CT_TOOLCHAIN:-$REPO/../adjonyok-project}
IMAGE=${CT_IMAGE:-olivierkoffi/ct-fuzzing-toolchain:2026-12-21}
if [ "${EX_SOLUTIONS:-0}" = 1 ]; then WORK=${EX_WORK:-$REPO/exercises_solutions/build/ct}; else WORK=${EX_WORK:-$HERE/build/ct}; fi
[ $# -ge 1 ] || { sed -n '2,9p' "$0"; exit 1; }
mkdir -p "$WORK"
TTY=""; [ "$1" = shell ] && TTY="-it"
# without a checkout of the toolchain, an empty directory is mounted and the toolchain of the image is used
[ -d "$TOOLCHAIN/ct-tools" ] || { TOOLCHAIN="$WORK/no_toolchain_checkout"; mkdir -p "$TOOLCHAIN"; }
docker run --rm $TTY -e CT_TIMEOUT="${CT_TIMEOUT:-300}" -e EX_SOLUTIONS="${EX_SOLUTIONS:-0}" \
    -v "$REPO":/repo:ro -v "$TOOLCHAIN":/toolchain:ro -v "$WORK":/work -w /work "$IMAGE" \
    sh /repo/exercises/tools/in_container.sh "$@"
