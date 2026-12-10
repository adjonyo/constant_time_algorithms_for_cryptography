#!/bin/sh
# Configuration of a Linux machine for performance measurements, following the performance measurement workshop
# (benchmarks/workshop_material/performance_measurement_notes.pdf).
#
#   ./benchmarks/setup_linux_machine.sh check [cpu]     print the settings which matter (no root needed)
#   sudo ./benchmarks/setup_linux_machine.sh apply cpu   configure the machine to measure on the logical CPU <cpu>
#   sudo ./benchmarks/setup_linux_machine.sh restore     back to the usual settings
#
# "apply" changes the whole machine until the next reboot or "restore": turbo off, performance governor,
# SMT (hyper-threading) off, interrupts moved away from the CPU, access to the PMU counters for the users.
# On a hybrid processor choose a performance core. For the best isolation, also boot the kernel with
# isolcpus=<cpu> (this cannot be changed at run time), and disconnect the network during the measurements.
# Then run the benchmarks with:  BENCH_CPU=<cpu> ./main/ct-alg-executable benchmark-all
set -u
MODE="${1:-check}"
CPU="${2:-}"
SYS=/sys/devices/system/cpu

show() { [ -r "$2" ] && printf '  %-34s %s\n' "$1" "$(cat "$2")"; }

check() {
    echo "Settings which matter for a measurement:"
    show "turbo disabled (intel_pstate)" $SYS/intel_pstate/no_turbo
    show "boost enabled (cpufreq)" $SYS/cpufreq/boost
    show "SMT (hyper-threading)" $SYS/smt/control
    show "isolated CPUs (isolcpus)" $SYS/isolated
    show "perf_event_paranoid" /proc/sys/kernel/perf_event_paranoid
    printf '  %-34s %s\n' "governors in use" "$(cat $SYS/cpu*/cpufreq/scaling_governor 2>/dev/null | sort | uniq -c | tr '\n' ' ')"
    if [ -n "$CPU" ]; then
        show "governor of CPU $CPU" $SYS/cpu$CPU/cpufreq/scaling_governor
        show "frequency of CPU $CPU (kHz)" $SYS/cpu$CPU/cpufreq/scaling_cur_freq
        show "base frequency of CPU $CPU (kHz)" $SYS/cpu$CPU/cpufreq/base_frequency
        show "maximal frequency of CPU $CPU" $SYS/cpu$CPU/cpufreq/cpuinfo_max_freq
        show "thread siblings of CPU $CPU" $SYS/cpu$CPU/topology/thread_siblings_list
    fi
    if [ -r $SYS/types/intel_core/cpus ]; then
        show "performance cores" $SYS/types/intel_core/cpus
        show "efficiency cores" $SYS/types/intel_atom/cpus
    fi
}

need_root() { [ "$(id -u)" = 0 ] || { echo "this mode needs root"; exit 1; }; }

case "$MODE" in
check)
    check
    ;;
apply)
    need_root
    [ -n "$CPU" ] || { echo "usage: $0 apply <cpu>"; exit 1; }
    # 1. turbo off: with turbo the frequency depends on the load of the other cores and on the temperature
    [ -w $SYS/intel_pstate/no_turbo ] && echo 1 > $SYS/intel_pstate/no_turbo
    [ -w $SYS/cpufreq/boost ] && echo 0 > $SYS/cpufreq/boost
    # 2. performance governor: no ramp-up of the clock at the beginning of a measurement
    for g in $SYS/cpu*/cpufreq/scaling_governor; do echo performance > "$g" 2>/dev/null; done
    # 3. SMT off: a sibling thread, even idle but awake, takes a share of the core
    [ -w $SYS/smt/control ] && echo off > $SYS/smt/control
    # 4. interrupts away from the measurement CPU (some interrupts cannot be moved: errors are ignored)
    OTHERS=$(awk -v c="$CPU" -v n="$(nproc --all)" 'BEGIN { s = ""; for (i = 0; i < n; i++) if (i != c) s = s (s == "" ? "" : ",") i; print s }')
    for irq in /proc/irq/[0-9]*; do echo "$OTHERS" > "$irq/smp_affinity_list" 2>/dev/null; done
    # 5. access to the PMU counters (cycles, instructions) for the users
    echo 1 > /proc/sys/kernel/perf_event_paranoid
    check
    grep -qw "$CPU" $SYS/isolated 2>/dev/null || echo "note: CPU $CPU is not isolated from the scheduler (boot parameter isolcpus=$CPU)"
    ;;
restore)
    need_root
    [ -w $SYS/intel_pstate/no_turbo ] && echo 0 > $SYS/intel_pstate/no_turbo
    [ -w $SYS/cpufreq/boost ] && echo 1 > $SYS/cpufreq/boost
    for g in $SYS/cpu*/cpufreq/scaling_governor; do echo powersave > "$g" 2>/dev/null || echo schedutil > "$g" 2>/dev/null; done
    [ -w $SYS/smt/control ] && echo on > $SYS/smt/control
    ALL="0-$(( $(nproc --all) - 1 ))"
    for irq in /proc/irq/[0-9]*; do echo "$ALL" > "$irq/smp_affinity_list" 2>/dev/null; done
    echo 2 > /proc/sys/kernel/perf_event_paranoid
    check
    ;;
*)
    echo "usage: $0 check [cpu] | apply <cpu> | restore"
    exit 1
    ;;
esac
