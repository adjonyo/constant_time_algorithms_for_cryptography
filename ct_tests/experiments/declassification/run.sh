#!/bin/sh
# Builds the six variants of declassification.c and runs each of them under Valgrind (the tool behind Timecop),
# in the image of the toolchain. Usage, from the root of the repository:
#   ./ct_tests/experiments/declassification/run.sh > ct_tests/experiments/declassification/results.txt
set -eu
here=$(cd "$(dirname "$0")" && pwd)
image=${CT_IMAGE:-olivierkoffi/ct-fuzzing-toolchain:2026-12-21}
docker run --entrypoint sh -v "$here":/experiment:ro "$image" -c '
    gcc --version | head -n 1
    valgrind --version
    for variant in 0 1 2 3 4 5; do
        gcc -g -O2 -DVARIANT=$variant -o /tmp/declassification_$variant /experiment/declassification.c
        echo "=== variant $variant"
        valgrind -q --error-exitcode=0 /tmp/declassification_$variant 2>&1 \
            | sed -e "s/^==[0-9]*== //" -e "s/ (in \/tmp[^)]*)//" | grep -v "^$" | grep -v "^   by \|below main" || true
    done
'
