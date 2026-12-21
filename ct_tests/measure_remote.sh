#!/bin/sh
# Collect the timing measurements of the targets on a dedicated measurement machine, through ssh, with the
# dudect harness of the ct-fuzzing-toolchain in its mode "measurements only" (no statistics on the machine).
#
# usage: CT_MEASURE_HOST=user@machine ct_tests/measure_remote.sh start|again|status|fetch [...]
#
#   start [options]  copy this repository and the toolchain to the machine and start measure_on_machine.py under
#                    nohup; the options are given to measure_on_machine.py (--modules, --targets, --variants, --repeat)
#   again [options]  start another collection from the copy which is already on the machine (same sources, same
#                    toolchain), in another output directory (CT_MEASURE_OUT): control measurements, variants
#   status           show the end of the log, and whether the collection is finished
#   fetch [dest]     copy the measurements to dest (default: ct_tests/measurements/, which is replaced), and the log,
#                    which contains paths of the machine, to build/ct_statistical/, outside the tracked files
#
# environment:
#   CT_MEASURE_HOST  ssh destination of the machine (required; it is never written in the repository)
#   CT_MEASURE_DIR   directory on the machine, relative to the home directory (default: ct_bench/ct_statistical)
#   CT_MEASURE_OUT   name of the output directory of the collection, in CT_MEASURE_DIR (default: out)
#   CT_TOOLCHAIN     path of a checkout of the toolchain project (default: ../adjonyok-project)
#   CT_IMAGE         Docker image of the toolchain, from which the Python module xmltodict is taken (default: olivierkoffi/ct-fuzzing-toolchain:2026-12-21)
#   CT_CORE          isolated core on which the harnesses are pinned (default: 3)
#   CT_CAP           time cap of one target, in seconds (default: 60)
#
# The machine needs gcc, python3 and gzip; neither Docker nor root is needed.
# scp is not used: the files go through tar and ssh.
set -e
REPO=$(cd "$(dirname "$0")/.." && pwd)
: "${CT_MEASURE_HOST:?set CT_MEASURE_HOST to the ssh destination of the measurement machine}"
DIR=${CT_MEASURE_DIR:-ct_bench/ct_statistical}
OUT=${CT_MEASURE_OUT:-out}
TOOLCHAIN=${CT_TOOLCHAIN:-$REPO/../adjonyok-project}
IMAGE=${CT_IMAGE:-olivierkoffi/ct-fuzzing-toolchain:2026-12-21}
remote() { ssh -o BatchMode=yes "$CT_MEASURE_HOST" "$@"; }
# the files which are measured: the working tree, without the book and the files which are not needed
shipped() { (cd "$REPO" && git ls-files -co --exclude-standard | grep -v -E '^benchmarks/workshop|^book/|\.pdf$|^ct_tests/results|^ct_tests/measurements.*\.gz$' | while read -r F; do [ -f "$F" ] && echo "$F"; done); }
# what identifies the source which is measured: the commit, and a digest of the library, the wrappers and the targets
source_id() { (cd "$REPO" && echo "commit $(git rev-parse --short HEAD), digest of src/ ct_tests/wrappers/ ct_tests/targets/: $(shipped | grep -E '^(src|ct_tests/wrappers|ct_tests/targets)/' | LC_ALL=C sort | xargs shasum -a 256 | shasum -a 256 | cut -c1-16)"); }
toolchain_id() { (cd "$TOOLCHAIN" && echo "commit $(git rev-parse --short HEAD)$(git diff --quiet HEAD -- ct-tools || echo ' with local changes')"); }
run_collection() {
  remote "cd $DIR && test ! -e $OUT || { echo 'the output directory already exists: choose another CT_MEASURE_OUT'; exit 1; }"
  remote "cd $DIR && (nohup python3 repo/ct_tests/measure_on_machine.py . --core ${CT_CORE:-3} --cap ${CT_CAP:-60} --out $OUT --source \"\$(cat source_id.txt)\" --toolchain \"\$(cat toolchain_id.txt)\" $* > nohup_$OUT.log 2>&1 < /dev/null &) ; echo started"
}

case "$1" in
start)
  shift
  remote "test ! -e $DIR/repo || { echo 'the directory already holds a copy: choose another CT_MEASURE_DIR, or use again'; exit 1; }; mkdir -p $DIR/repo $DIR/toolchain $DIR/pydeps"
  (cd "$REPO" && python3 ct_tests/make_entry_point.py check)
  shipped | (cd "$REPO" && COPYFILE_DISABLE=1 tar --no-xattrs -czf - -T -) | remote "tar -xzf - -C $DIR/repo"
  (cd "$TOOLCHAIN" && git ls-files ct-tools | grep -v -E 'ct_agent|\.md$' | COPYFILE_DISABLE=1 tar --no-xattrs -czf - -T -) | remote "tar -xzf - -C $DIR/toolchain"
  # a module imported by the toolchain (by its Timecop parser), which the machine may not have
  docker run --rm "$IMAGE" cat /usr/lib/python3/dist-packages/xmltodict.py | remote "cat > $DIR/pydeps/xmltodict.py"
  source_id | remote "cat > $DIR/source_id.txt"
  toolchain_id | remote "cat > $DIR/toolchain_id.txt"
  run_collection "$@"
  ;;
again)
  shift
  remote "test -d $DIR/repo" || { echo "no copy on the machine: use start"; exit 1; }
  run_collection "$@"
  ;;
status)
  remote "cd $DIR && tail -n ${2:-5} nohup_$OUT.log; test -f $OUT/DONE && echo FINISHED: \$(cat $OUT/DONE) || echo running; grep -c '^..:..:.. measured' nohup_$OUT.log || true"
  ;;
fetch)
  DEST=${2:-$REPO/ct_tests/measurements}
  remote "test -f $DIR/$OUT/DONE" || { echo "the collection is not finished"; exit 1; }
  mkdir -p "$DEST" "$REPO/build/ct_statistical"
  TMP=$(mktemp -d "$REPO/build/ct_statistical/fetch.XXXXXX")
  remote "tar -cf - -C $DIR/$OUT measurements index.csv environment.txt collection.json" | tar -xf - -C "$TMP"
  # the directories of the collection replace the ones of the destination (measurements/<x>/... becomes <dest>/<x>/...)
  for D in "$TMP"/measurements/*; do
    N=$(basename "$D")
    if [ -d "$DEST/$N" ]; then mv "$DEST/$N" "$TMP/replaced_$N"; fi
    mv "$D" "$DEST/$N"
  done
  mv "$TMP/index.csv" "$TMP/environment.txt" "$TMP/collection.json" "$DEST/"
  remote "cat $DIR/$OUT/collection.log" > "$REPO/build/ct_statistical/collection_$OUT.log"
  ls "$DEST"
  echo "the files which were replaced are in $TMP"
  ;;
*)
  sed -n '2,26p' "$0"; exit 2 ;;
esac
