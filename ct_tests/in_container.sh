#!/bin/sh
# Runs inside the toolchain container. usage: in_container.sh <module> <jobs> [target ...]
# /repo = this repository (read only), /toolchain = the ct-fuzzing-toolchain project, /work = output directory
set -e
MODULE=$1; JOBS=$2; shift 2
cd /work
python3 /repo/ct_tests/make_entry_point.py /work "$MODULE"
mkdir -p lib
WRAPPERS=""
[ -f /repo/ct_tests/wrappers/ctw_$MODULE.c ] && WRAPPERS=/repo/ct_tests/wrappers/ctw_$MODULE.c
# the library under test: all the modules of the book, plus the wrappers of the module, with the flags of the entry point
gcc -g -O2 -fPIC -shared -I/repo -I/repo/ct_tests/wrappers -o lib/libctalgo.so /repo/src/*/*.c $WRAPPERS
COMMON="--path_to_includes /repo /repo/ct_tests/wrappers --libraries ctalgo --base-dirs /repo/src --jobs $JOBS --additional_tool_options timeout=${CT_TIMEOUT:-300} --binsec_features control-flow memory-access divisor dividend"
: > gate.log
# each tool is gated on the targets which declare it (field 'tools' of the target)
for TOOL in timecop binsec; do
  DECLARED=$(cat targets_$TOOL.txt)
  if [ $# -gt 0 ]; then
    SELECTED=""
    for T in "$@"; do for D in $DECLARED; do [ "$T" = "$D" ] && SELECTED="$SELECTED $T"; done; done
  else
    SELECTED=$DECLARED
  fi
  [ -z "$SELECTED" ] && continue
  set +e
  python3 /toolchain/ct-tools/ctagent.py run --workdir . --out ct_results_$TOOL --tools $TOOL \
    --entry_point entry_point.json --policy policy.json --targets $SELECTED \
    --base-dirs /repo/src --path_to_library /work/lib --libraries ctalgo \
    --toolchain-args="--path_to_library /work/lib $COMMON" >> gate.log 2>&1
  echo "gate exit code ($TOOL): $?" >> gate.log
  set -e
done
grep -E "^=== |^  (PASS|FAIL|ERROR|UNKNOWN)|gate exit code" gate.log | tail -400
if [ $# -eq 0 ]; then
  # Binsec on the targets which do not declare it: not gated, only recorded
  if python3 -c "import json,sys; sys.exit(0 if json.load(open('entry_point_binsec_attempt.json'))['targets'] else 1)"; then
    mkdir -p attempt
    cd attempt
    python3 /toolchain/ct-tools/tiicttools.py ct-tests --entry_point ../entry_point_binsec_attempt.json --tools binsec \
      --path_to_library /work/lib $COMMON > binsec_attempt.log 2>&1 || true
    cd ..
  fi
  # second pass, without optimisation, for the targets marked 'no-leak-in-this-build' (not gated: only recorded)
  if python3 -c "import json,sys; sys.exit(0 if json.load(open('entry_point_O0.json'))['targets'] else 1)"; then
    mkdir -p O0/lib
    gcc -g -O0 -fPIC -shared -I/repo -I/repo/ct_tests/wrappers -o O0/lib/libctalgo.so /repo/src/*/*.c $WRAPPERS
    cd O0
    for TOOL in timecop binsec; do
      python3 /toolchain/ct-tools/tiicttools.py ct-tests --entry_point ../entry_point_O0.json --tools $TOOL \
        --path_to_library /work/O0/lib $COMMON > ${TOOL}_O0.log 2>&1 || true
    done
    cd ..
  fi
fi
python3 /repo/ct_tests/collect.py /work "$MODULE"
{ echo "gcc: $(gcc --version | head -1)"; echo "binsec: $(binsec -version 2>&1 | head -1)"; echo "valgrind: $(valgrind --version)"; } > versions.txt
