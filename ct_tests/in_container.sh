#!/bin/sh
# Runs inside the toolchain container. usage: in_container.sh <module> <jobs> [target ...]
# /repo = this repository (read only), /toolchain = the ct-fuzzing-toolchain project, /work = output directory
# The entry points and the policy are the committed files of /repo/ct_tests/entry_points (see its README.md).
set -e
# the toolchain: the checkout mounted on /toolchain when there is one, otherwise the one which the image contains
CT_TOOLS=/toolchain/ct-tools; [ -d "$CT_TOOLS" ] || CT_TOOLS=/tii_dast/ct-tools; export CT_TOOLS
MODULE=$1; JOBS=$2; shift 2
cd /work
EP=/repo/ct_tests/entry_points
# the committed entry points must be the ones generated from the targets
python3 /repo/ct_tests/make_entry_point.py check
python3 /repo/ct_tests/make_entry_point.py claims /work "$MODULE"
names() { python3 -c "import json,sys; print(' '.join(json.load(open(sys.argv[1]))['targets']))" "$1"; }
mkdir -p lib
WRAPPERS=""
[ -f /repo/ct_tests/wrappers/ctw_$MODULE.c ] && WRAPPERS=/repo/ct_tests/wrappers/ctw_$MODULE.c
# the library under test: all the modules of the book, plus the wrappers of the module, with the flags of the entry point
gcc -g -O2 -fPIC -shared -I/repo -I/repo/ct_tests/wrappers -o lib/libctalgo.so /repo/src/*/*.c $WRAPPERS
COMMON="--path_to_includes /repo /repo/ct_tests/wrappers --libraries ctalgo --base-dirs /repo/src --jobs $JOBS --additional_tool_options timeout=${CT_TIMEOUT:-300} --binsec_features control-flow memory-access divisor dividend"
: > gate.log
# each tool is gated on the targets of its entry point (the targets which declare it in their field 'tools')
for TOOL in timecop binsec; do
  DECLARED=$(names $EP/$TOOL/$MODULE.json)
  if [ $# -gt 0 ]; then
    SELECTED=""
    for T in "$@"; do for D in $DECLARED; do [ "$T" = "$D" ] && SELECTED="$SELECTED $T"; done; done
  else
    SELECTED=$DECLARED
  fi
  [ -z "$SELECTED" ] && continue
  set +e
  python3 $CT_TOOLS/ctagent.py run --workdir . --out ct_results_$TOOL --tools $TOOL \
    --entry_point $EP/$TOOL/$MODULE.json --policy $EP/policy/$MODULE.json --targets $SELECTED \
    --base-dirs /repo/src --path_to_library /work/lib --libraries ctalgo \
    --toolchain-args="--path_to_library /work/lib $COMMON" >> gate.log 2>&1
  echo "gate exit code ($TOOL): $?" >> gate.log
  set -e
done
grep -E "^=== |^  (PASS|FAIL|ERROR|UNKNOWN)|gate exit code" gate.log | tail -400
if [ $# -eq 0 ]; then
  # Binsec on the targets which do not declare it: not gated, only recorded
  if [ -f $EP/binsec/${MODULE}_attempt.json ]; then
    mkdir -p attempt
    cd attempt
    python3 $CT_TOOLS/tiicttools.py ct-tests --entry_point $EP/binsec/${MODULE}_attempt.json --tools binsec \
      --path_to_library /work/lib $COMMON > binsec_attempt.log 2>&1 || true
    cd ..
  fi
  # second pass, without optimisation, for the targets marked 'no-leak-in-this-build' (not gated: only recorded)
  if [ -f $EP/timecop/${MODULE}_O0.json ]; then
    mkdir -p O0/lib
    gcc -g -O0 -fPIC -shared -I/repo -I/repo/ct_tests/wrappers -o O0/lib/libctalgo.so /repo/src/*/*.c $WRAPPERS
    cd O0
    for TOOL in timecop binsec; do
      python3 $CT_TOOLS/tiicttools.py ct-tests --entry_point $EP/$TOOL/${MODULE}_O0.json --tools $TOOL \
        --path_to_library /work/O0/lib $COMMON > ${TOOL}_O0.log 2>&1 || true
    done
    cd ..
  fi
fi
python3 /repo/ct_tests/collect.py /work "$MODULE"
{ echo "gcc: $(gcc --version | head -1)"; echo "binsec: $(binsec -version 2>&1 | head -1)"; echo "valgrind: $(valgrind --version)"; } > versions.txt
