#!/bin/sh
# Builds the variants of taint_loss.c and runs each of them under Valgrind (the tool behind Timecop),
# in the image of the toolchain. Usage, from the root of the repository:
#   ./ct_tests/experiments/taint_loss/run.sh > ct_tests/experiments/taint_loss/results.txt
set -eu
here=$(cd "$(dirname "$0")" && pwd)
image=${CT_IMAGE:-olivierkoffi/ct-fuzzing-toolchain:2026-12-21}
docker run --entrypoint sh -v "$here":/experiment:ro "$image" -c '
    gcc --version | head -n 1
    valgrind --version
    for variant in 0 1 2 3 4 5 6 7; do
        gcc -g -O2 -DVARIANT=$variant -o /tmp/taint_loss_$variant /experiment/taint_loss.c
        echo "=== variant $variant"
        valgrind -q --error-exitcode=0 /tmp/taint_loss_$variant 2>&1 \
            | sed -e "s/^==[0-9]*== //" -e "s/ (in \/tmp[^)]*)//" | grep -v "^$" | grep -v "below main" || true
    done
'
