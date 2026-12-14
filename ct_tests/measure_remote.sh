#!/bin/sh
# Collect the timing measurements of all the targets on a dedicated measurement machine, through ssh, with the
# dudect harness of the ct-fuzzing-toolchain in its mode "measurements only" (no statistics on the machine).
#
# usage: CT_MEASURE_HOST=user@machine ct_tests/measure_remote.sh start|status|fetch
#
#   start   copy this repository and the toolchain to the machine, patch the copy of the toolchain so that the
#           harness is pinned with taskset (patch_dudect_taskset.py), and start measure_on_machine.py under nohup
#   status  show the end of the log, and whether the collection is finished
#   fetch   copy the measurements to ct_tests/measurements/ (and the log, which contains paths of the machine,
#           to build/ct_statistical/collection.log, outside the tracked files)
#
# environment:
#   CT_MEASURE_HOST  ssh destination of the machine (required; it is never written in the repository)
#   CT_MEASURE_DIR   directory on the machine, relative to the home directory (default: ct_bench/ct_statistical)
#   CT_TOOLCHAIN     path of a checkout of the toolchain project (default: ../adjonyok-project)
#   CT_IMAGE         Docker image of the toolchain, from which the Python module xmltodict is taken (default: ct-fuzzing-toolchain:dev)
#   CT_CORE          isolated core on which the harnesses are pinned (default: 3)
#   CT_CAP           time cap of one target, in seconds (default: 60)
#
# The machine needs gcc, python3, taskset and gzip; neither Docker nor root is needed.
# scp is not used: the files go through tar and ssh.
set -e
REPO=$(cd "$(dirname "$0")/.." && pwd)
: "${CT_MEASURE_HOST:?set CT_MEASURE_HOST to the ssh destination of the measurement machine}"
DIR=${CT_MEASURE_DIR:-ct_bench/ct_statistical}
TOOLCHAIN=${CT_TOOLCHAIN:-$REPO/../adjonyok-project}
IMAGE=${CT_IMAGE:-ct-fuzzing-toolchain:dev}
remote() { ssh -o BatchMode=yes "$CT_MEASURE_HOST" "$@"; }

case "$1" in
start)
  remote "test ! -e $DIR/out || { echo 'the directory already holds results: choose another CT_MEASURE_DIR'; exit 1; }; mkdir -p $DIR/repo $DIR/toolchain $DIR/pydeps"
  # the working tree, without the book and the files which are not needed
  (cd "$REPO" && git ls-files -co --exclude-standard | grep -v -E '^benchmarks/workshop|^book/|\.pdf$|^ct_tests/results|^ct_tests/measurements' \
     | COPYFILE_DISABLE=1 tar --no-xattrs -czf - -T -) | remote "tar -xzf - -C $DIR/repo"
  (cd "$TOOLCHAIN" && git ls-files ct-tools | grep -v -E 'ct_agent|\.md$' | COPYFILE_DISABLE=1 tar --no-xattrs -czf - -T -) | remote "tar -xzf - -C $DIR/toolchain"
  # a module imported by the toolchain (by its Timecop parser), which the machine may not have
  docker run --rm "$IMAGE" cat /usr/lib/python3/dist-packages/xmltodict.py | remote "cat > $DIR/pydeps/xmltodict.py"
  remote "cd $DIR && python3 repo/ct_tests/patch_dudect_taskset.py toolchain/ct-tools/dudect.py"
  remote "cd $DIR && (nohup python3 repo/ct_tests/measure_on_machine.py . --core ${CT_CORE:-3} --cap ${CT_CAP:-60} > nohup.log 2>&1 < /dev/null &) ; echo started"
  mkdir -p "$REPO/build"
  { (cd "$REPO" && git rev-parse HEAD && git status --short); (cd "$TOOLCHAIN" && echo "toolchain: $(git rev-parse HEAD)"); } > "$REPO/build/ct_statistical_source.txt" 2>/dev/null || true
  ;;
status)
  remote "cd $DIR && tail -n ${2:-5} nohup.log; test -f out/DONE && echo FINISHED: \$(cat out/DONE) || echo running; grep -c '^..:..:.. measured' nohup.log || true"
  ;;
fetch)
  remote "test -f $DIR/out/DONE" || { echo "the collection is not finished"; exit 1; }
  mkdir -p "$REPO/ct_tests/measurements" "$REPO/build/ct_statistical"
  remote "tar -cf - -C $DIR/out measurements index.csv environment.txt" | tar -xf - -C "$REPO/ct_tests/measurements"
  # measurements/<module>/... is unpacked one level too deep: move the modules up
  (cd "$REPO/ct_tests/measurements" && for d in measurements/*; do mv "$d" .; done && rmdir measurements)
  remote "cat $DIR/out/collection.log" > "$REPO/build/ct_statistical/collection.log"
  ls "$REPO/ct_tests/measurements"
  ;;
*)
  sed -n '2,24p' "$0"; exit 2 ;;
esac
