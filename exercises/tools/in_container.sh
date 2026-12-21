#!/bin/sh
# Runs inside the image of the toolchain (started by ../ct.sh).
# /repo = this repository (read only), /toolchain = the ct-fuzzing-toolchain project, /work = outputs
set -e
# the toolchain: the checkout mounted on /toolchain when there is one, otherwise the one which the image contains
CT_TOOLS=/toolchain/ct-tools; [ -d "$CT_TOOLS" ] || CT_TOOLS=/tii_dast/ct-tools; export CT_TOOLS
MODE=$1; shift
if [ "$MODE" = shell ]; then exec bash; fi
GATE_TOOL=""
if [ "$MODE" = gate ]; then GATE_TOOL=$1; shift; fi
EP_ARG=$1; shift
POLICY=""
if [ "$MODE" = gate ]; then POLICY=$1; shift; fi

resolve() {   # a path relative to exercises/; when the solutions are tested, the file of exercises_solutions/ comes first
    if [ "$EX_SOLUTIONS" = 1 ] && [ -f "/repo/exercises_solutions/$1" ]; then echo "/repo/exercises_solutions/$1"
    elif [ -f "/repo/exercises/$1" ]; then echo "/repo/exercises/$1"
    elif [ -f "$1" ]; then echo "$1"
    else echo "no such file: $1" >&2; exit 1; fi
}
EP=$(resolve "$EP_ARG")
[ -n "$POLICY" ] && POLICY=$(resolve "$POLICY")
FLAGS=$(python3 -c "import json,sys; print(json.load(open(sys.argv[1])).get('compilation_flags', '-g -O2'))" "$EP")
[ $# -gt 0 ] || set -- $(python3 -c "import json,sys; print(' '.join(json.load(open(sys.argv[1]))['targets']))" "$EP")

# one output directory for each entry point (and, in it, one for each tool)
NAME=$(basename "$EP" .json)
RUN=/work/$NAME
mkdir -p "$RUN/lib" && cd "$RUN"

# the library under test: the library of the book and the C files of the exercises, with the flags of the entry point
SOURCES=""
for f in /repo/exercises/*/*.c; do
    s=/repo/exercises_solutions/$(basename "$(dirname "$f")")/$(basename "$f")
    if [ "$EX_SOLUTIONS" = 1 ] && [ -f "$s" ]; then SOURCES="$SOURCES $s"; else SOURCES="$SOURCES $f"; fi
done
if [ "$EX_SOLUTIONS" = 1 ]; then
    for s in /repo/exercises_solutions/*/*.c; do
        [ -f "$s" ] || continue
        [ -f "/repo/exercises/$(basename "$(dirname "$s")")/$(basename "$s")" ] || SOURCES="$SOURCES $s"
    done
fi
INCLUDES="-I/repo -I/repo/exercises"
[ "$EX_SOLUTIONS" = 1 ] && INCLUDES="$INCLUDES -I/repo/exercises_solutions"
# shellcheck disable=SC2086
gcc $FLAGS -fPIC -shared $INCLUDES -o lib/libexercises.so /repo/src/*/*.c $SOURCES

INCDIRS="/repo /repo/exercises"
[ "$EX_SOLUTIONS" = 1 ] && INCDIRS="$INCDIRS /repo/exercises_solutions"
COMMON="--path_to_library $RUN/lib --path_to_includes $INCDIRS --libraries exercises --base-dirs /repo/src /repo/exercises /repo/exercises_solutions"
OPTIONS="--additional_tool_options timeout=${CT_TIMEOUT:-300}"
BINSEC="--binsec_features control-flow memory-access divisor dividend"

case "$MODE" in
timecop)
    # shellcheck disable=SC2086
    python3 $CT_TOOLS/tiicttools.py ct-tests --entry_point "$EP" --tools timecop --target_basename "$@" \
        $COMMON $OPTIONS > timecop.log 2>&1 || true
    python3 /repo/exercises/tools/verdict.py "$RUN" timecop "$@"
    ;;
binsec)
    # shellcheck disable=SC2086
    python3 $CT_TOOLS/tiicttools.py ct-tests --entry_point "$EP" --tools binsec --target_basename "$@" \
        $COMMON $OPTIONS $BINSEC > binsec.log 2>&1 || true
    python3 /repo/exercises/tools/verdict.py "$RUN" binsec "$@"
    ;;
gate)
    EXTRA=""; [ "$GATE_TOOL" = binsec ] && EXTRA=$BINSEC
    set +e
    # shellcheck disable=SC2086
    python3 $CT_TOOLS/ctagent.py run --workdir . --out "ct_results_$GATE_TOOL" --tools "$GATE_TOOL" \
        --entry_point "$EP" --policy "$POLICY" --targets "$@" \
        --base-dirs /repo/src /repo/exercises /repo/exercises_solutions --path_to_library "$RUN/lib" --libraries exercises \
        --toolchain-args="$COMMON $OPTIONS $EXTRA" > "gate_$GATE_TOOL.log" 2>&1
    CODE=$?
    set -e
    cat "ct_results_$GATE_TOOL/report.md" 2>/dev/null || tail -20 "gate_$GATE_TOOL.log"
    echo "gate exit code ($GATE_TOOL): $CODE"
    ;;
*)
    echo "unknown mode: $MODE" >&2; exit 1
    ;;
esac
