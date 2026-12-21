#!/bin/sh
# Runs inside the toolchain container. usage: in_container_statistics.sh <module> <jobs>
# /repo = this repository (read only), /toolchain = the ct-fuzzing-toolchain project (read only),
# /work = a fresh output directory. No measurement is made here: the two tools only read the saved files.
# What is run is described by the committed files of /repo/ct_tests/entry_points:
#   dudect/<module>.json and dudect/<module>_runs.json (batch size of each target), rtlf/<module>.json (parameters, Delta)
set -e
# the toolchain: the checkout mounted on /toolchain when there is one, otherwise the one which the image contains
CT_TOOLS=/toolchain/ct-tools; [ -d "$CT_TOOLS" ] || CT_TOOLS=/tii_dast/ct-tools; export CT_TOOLS
MODULE=$1; JOBS=$2
EP=/repo/ct_tests/entry_points
cd /work
if [ -n "$CT_RESUME" ] && [ -d rtlf ] && [ -d csv ]; then
  # resume in an existing work directory: dudect is not run again, and RTLF only on the files whose run was
  # stopped by the time limit of the toolchain (or was never started)
  RESUME=1
else
  RESUME=""
fi
python3 /repo/ct_tests/make_entry_point.py check
if [ -z "$RESUME" ]; then
python3 /repo/ct_tests/make_entry_point.py claims /work "$MODULE"
mkdir -p lib csv rtlf rtlf_noise_floor
WRAPPERS=""
[ -f /repo/ct_tests/wrappers/ctw_$MODULE.c ] && WRAPPERS=/repo/ct_tests/wrappers/ctw_$MODULE.c
# the statistics harness does not call the library, but the toolchain links it
gcc -g -O2 -fPIC -shared -I/repo -I/repo/ct_tests/wrappers -o lib/libctalgo.so /repo/src/*/*.c $WRAPPERS
for F in /repo/ct_tests/measurements/$MODULE/*_measurements.csv.gz; do
  [ -f "$F" ] || continue
  gzip -dc "$F" > csv/$(basename "${F%.gz}")
done
# dudect, statistics only: the batch size must be the one of the collection (dudect/<module>_runs.json)
for N in 1000 100 20; do
  TARGETS=$(python3 -c "import json,sys; t=json.load(open(sys.argv[1]))['targets']; print(' '.join(n for n in t if t[n]['measured'] and t[n]['batch_size'] == int(sys.argv[2])))" $EP/dudect/${MODULE}_runs.json $N)
  [ -z "$TARGETS" ] && continue
  mkdir -p dudect_n$N
  (cd dudect_n$N && python3 $CT_TOOLS/tiicttools.py ct-tests --entry_point $EP/dudect/$MODULE.json --tools dudect \
     --target_basename $TARGETS --path_to_library /work/lib --path_to_includes /repo /repo/ct_tests/wrappers \
     --libraries ctalgo --jobs "$JOBS" --dudect_mode statistics --dudect_measurements_file /work/csv/ \
     --additional_tool_options measurements=$N timeout=600 > ../dudect_n$N.log 2>&1) || echo "dudect (N=$N): the toolchain reported an error, see dudect_n$N.log"
done
fi
# RTLF on the same files, once for each value of Delta of rtlf/<module>.json: lines "<file> <output directory> <Delta>".
# The tool is started from the directory of the image which holds its R scripts.
python3 - $EP/rtlf/$MODULE.json "$RESUME" > /work/rtlf_todo.txt <<'PY'
import json, os, sys
manifest, resume = json.load(open(sys.argv[1])), sys.argv[2]
for name, t in manifest['targets'].items():
    f = name + '_measurements.csv'
    for kind, directory in (('default', 'rtlf'), ('noise_floor', 'rtlf_noise_floor')):
        if kind not in t['delta']:
            continue
        log = '/work/%s/%s.toolchain.log' % (directory, f)
        if not resume or not os.path.isfile(log) or 'exceeded 1800s' in open(log).read():
            print(f, directory, t['delta'][kind])
PY
ALPHA=$(python3 -c "import json,sys; print(json.load(open(sys.argv[1]))['alpha'])" $EP/rtlf/$MODULE.json)
BOOTSTRAP=$(python3 -c "import json,sys; print(json.load(open(sys.argv[1]))['bootstrap_samples'])" $EP/rtlf/$MODULE.json)
echo "RTLF: $(wc -l < /work/rtlf_todo.txt) run(s)"
cd /tii_dast
export R_PROFILE_USER=/repo/ct_tests/rtlf_seed.R
cat /work/rtlf_todo.txt | xargs -P "$JOBS" -L 1 sh -c \
  'python3 $CT_TOOLS/tiicttools.py ct-tests --tools rtlf --input_file /work/csv/$0 --output_folder /work/$1 \
     --alpha '$ALPHA' --b '$BOOTSTRAP' --delta $2 > /work/$1/$0.toolchain.log 2>&1 || true'
cd /work
{ echo "rtlf: SILENT.R, alpha=$ALPHA, bootstrap samples B=$BOOTSTRAP, Delta=0.01 (default of the toolchain) and Delta=noise floor of the controls (ct_tests/rtlf_delta.json), seed: ct_tests/rtlf_seed.R"
  echo "rtlf scripts: $(cd /tii_dast/SILENT && git log -1 --format='tls-attacker/SILENT commit %H (%cd)' --date=short 2>/dev/null)"
  echo "R: $(R --version | head -1)"; echo "gcc: $(gcc --version | head -1)"
  echo "dudect: ct-tools/includes/dudect.h of the toolchain, DUDECT_STATISTICS_ONLY, thresholds |t| > 10 and |t| > 500, at least 10000 measurements"; } > versions_statistical.txt
python3 /repo/ct_tests/collect_statistics.py /work "$MODULE"
