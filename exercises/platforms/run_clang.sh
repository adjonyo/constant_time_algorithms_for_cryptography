#!/bin/sh
# Run Timecop or Binsec on the code of the series P compiled with the clang of the image of the toolchain,
# instead of gcc (which ../ct.sh uses).
#
# usage: platforms/run_clang.sh <timecop|binsec> <entry point> [target ...]
#   e.g. platforms/run_clang.sh timecop platforms/entry_points/p_clang_O3.json
#
# The compiler and its flags are the ones written in the entry point ("compiler", "compilation_flags").
# Only the files platforms/*.c are compiled. With EX_SOLUTIONS=1, a file of ../exercises_solutions/platforms/
# replaces the file of the same name.
#
# environment: CT_TOOLCHAIN, CT_IMAGE, EX_SOLUTIONS, EX_WORK (default: build/ct_clang), as for ../ct.sh
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
REPO=$(cd "$HERE/.." && pwd)
TOOLCHAIN=${CT_TOOLCHAIN:-$REPO/../adjonyok-project}
IMAGE=${CT_IMAGE:-olivierkoffi/ct-fuzzing-toolchain:2026-12-21}
[ $# -ge 2 ] || { sed -n '2,7p' "$0"; exit 1; }
if [ "${EX_SOLUTIONS:-0}" = 1 ]; then WORK=${EX_WORK:-$REPO/exercises_solutions/build/ct_clang}; else WORK=${EX_WORK:-$HERE/build/ct_clang}; fi
mkdir -p "$WORK"
# without a checkout of the toolchain, an empty directory is mounted and the toolchain of the image is used
[ -d "$TOOLCHAIN/ct-tools" ] || { TOOLCHAIN="$WORK/no_toolchain_checkout"; mkdir -p "$TOOLCHAIN"; }
docker run --rm -e EX_SOLUTIONS="${EX_SOLUTIONS:-0}" -e CT_TIMEOUT="${CT_TIMEOUT:-300}" \
    -v "$REPO":/repo:ro -v "$TOOLCHAIN":/toolchain:ro -v "$WORK":/work -w /work "$IMAGE" sh -c '
set -e
CT_TOOLS=/toolchain/ct-tools; [ -d "$CT_TOOLS" ] || CT_TOOLS=/tii_dast/ct-tools
TOOL=$1; EP=/repo/exercises/$2; shift 2
CC=$(python3 -c "import json,sys; print(json.load(open(sys.argv[1]))[\"compiler\"])" "$EP")
FLAGS=$(python3 -c "import json,sys; print(json.load(open(sys.argv[1]))[\"compilation_flags\"])" "$EP")
[ $# -gt 0 ] || set -- $(python3 -c "import json,sys; print(\" \".join(json.load(open(sys.argv[1]))[\"targets\"]))" "$EP")
RUN=/work/$(basename "$EP" .json); mkdir -p "$RUN/lib"; cd "$RUN"
SOURCES=""
for f in /repo/exercises/platforms/*.c; do
    s=/repo/exercises_solutions/platforms/$(basename "$f")
    if [ "$EX_SOLUTIONS" = 1 ] && [ -f "$s" ]; then SOURCES="$SOURCES $s"; else SOURCES="$SOURCES $f"; fi
done
echo "library: $CC $FLAGS" "($($CC --version | head -1))"
$CC $FLAGS -fPIC -shared -I/repo -I/repo/exercises -o lib/libexercises.so $SOURCES
EXTRA=""; [ "$TOOL" = binsec ] && EXTRA="--binsec_features control-flow memory-access divisor dividend"
python3 $CT_TOOLS/tiicttools.py ct-tests --entry_point "$EP" --tools "$TOOL" --target_basename "$@" \
    --path_to_library "$RUN/lib" --path_to_includes /repo /repo/exercises --libraries exercises \
    --base-dirs /repo/exercises /repo/exercises_solutions --additional_tool_options timeout=${CT_TIMEOUT:-300} $EXTRA > "$TOOL.log" 2>&1 || true
python3 /repo/exercises/tools/verdict.py "$RUN" "$TOOL" "$@"
' sh "$@"
