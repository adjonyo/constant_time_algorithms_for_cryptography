#!/bin/sh
# Runs inside the toolchain container. usage: in_container_statistics.sh <module> <jobs>
# /repo = this repository (read only), /toolchain = the ct-fuzzing-toolchain project (read only),
# /work = a fresh output directory. No measurement is made here: the two tools only read the saved files.
set -e
MODULE=$1; JOBS=$2
ALPHA=${RTLF_ALPHA:-0.05}; BOOTSTRAP=${RTLF_B:-10000}; DELTA=${RTLF_DELTA:-0.01}
INDEX=/repo/ct_tests/measurements/index.csv
cd /work
if [ -n "$CT_RESUME" ] && [ -d rtlf ] && [ -d csv ]; then
  # resume in an existing work directory: dudect is not run again, and RTLF only on the files whose run was
  # stopped by the time limit of the toolchain (or was never started)
  RESUME=1
else
  RESUME=""
fi
if [ -z "$RESUME" ]; then
python3 /repo/ct_tests/make_entry_point.py /work "$MODULE"
mkdir -p lib csv rtlf
WRAPPERS=""
[ -f /repo/ct_tests/wrappers/ctw_$MODULE.c ] && WRAPPERS=/repo/ct_tests/wrappers/ctw_$MODULE.c
# the statistics harness does not call the library, but the toolchain links it
gcc -g -O2 -fPIC -shared -I/repo -I/repo/ct_tests/wrappers -o lib/libctalgo.so /repo/src/*/*.c $WRAPPERS
for F in /repo/ct_tests/measurements/$MODULE/*_measurements.csv.gz; do
  [ -f "$F" ] || continue
  gzip -dc "$F" > csv/$(basename "${F%.gz}")
done
# dudect, statistics only: the batch size must be the one of the collection (column batch_size of the index)
for N in 1000 100 20; do
  TARGETS=$(awk -F, -v m="$MODULE" -v n="$N" '$1 == m && $4 == n && $7 > 0 { printf "%s ", $2 }' $INDEX)
  [ -z "$TARGETS" ] && continue
  mkdir -p dudect_n$N
  (cd dudect_n$N && python3 /toolchain/ct-tools/tiicttools.py ct-tests --entry_point ../entry_point.json --tools dudect \
     --target_basename $TARGETS --path_to_library /work/lib --path_to_includes /repo /repo/ct_tests/wrappers \
     --libraries ctalgo --jobs "$JOBS" --dudect_mode statistics --dudect_measurements_file /work/csv/ \
     --additional_tool_options measurements=$N timeout=600 > ../dudect_n$N.log 2>&1) || echo "dudect (N=$N): the toolchain reported an error, see dudect_n$N.log"
done
fi
# RTLF on the same files. The tool is started from the directory of the image which holds its R scripts.
: > /work/rtlf_todo.txt
for F in $(ls /work/csv/ | grep '_measurements\.csv$'); do
  LOG=/work/rtlf/$F.toolchain.log
  if [ -z "$RESUME" ] || [ ! -f "$LOG" ] || grep -q "exceeded 1800s" "$LOG"; then echo "$F" >> /work/rtlf_todo.txt; fi
done
echo "RTLF: $(wc -l < /work/rtlf_todo.txt) file(s) to analyse"
cd /tii_dast
export R_PROFILE_USER=/repo/ct_tests/rtlf_seed.R
cat /work/rtlf_todo.txt | xargs -P "$JOBS" -I{} sh -c \
  "python3 /toolchain/ct-tools/tiicttools.py ct-tests --tools rtlf --input_file /work/csv/{} --output_folder /work/rtlf \
     --alpha $ALPHA --b $BOOTSTRAP --delta $DELTA > /work/rtlf/{}.toolchain.log 2>&1 || true"
cd /work
{ echo "rtlf: SILENT.R, alpha=$ALPHA, bootstrap samples B=$BOOTSTRAP, Delta=$DELTA, seed: ct_tests/rtlf_seed.R"
  echo "rtlf scripts: $(cd /tii_dast/SILENT && git log -1 --format='tls-attacker/SILENT commit %H (%cd)' --date=short 2>/dev/null)"
  echo "R: $(R --version | head -1)"; echo "gcc: $(gcc --version | head -1)"
  echo "dudect: ct-tools/includes/dudect.h of the toolchain, DUDECT_STATISTICS_ONLY, thresholds |t| > 10 and |t| > 500, at least 10000 measurements"; } > versions_statistical.txt
python3 /repo/ct_tests/collect_statistics.py /work "$MODULE"
