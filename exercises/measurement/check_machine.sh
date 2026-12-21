#!/bin/sh
# Exercise M1: print what matters, on this machine, for a timing measurement. Nothing is changed, no root needed.
#
# usage: ./check_machine.sh [cpu]        cpu: the logical CPU on which you intend to measure (default: 0)
#
# Each line gives a setting, its value, and the value which a measurement machine should have.
# A file which does not exist on this machine is reported as "not available".
CPU="${1:-0}"
SYS=/sys/devices/system/cpu

line() { printf '%-34s %-28s %s\n' "$1" "$2" "$3"; }
value() { if [ -r "$1" ]; then v=$(head -1 "$1" 2>/dev/null); echo "${v:-(empty)}"; else echo "not available"; fi; }

if [ "$(uname -s)" != Linux ]; then
    echo "This script reads the settings of a Linux machine (/sys and /proc); this is $(uname -s)."
    echo "On this system the frequency, the choice of the core and the counters are not under your control:"
    echo "it can compare two implementations measured in the same run, it cannot be a measurement machine."
    exit 0
fi

printf '%-34s %-28s %s\n' "setting" "value" "wanted"
line "kernel" "$(uname -r)" "(record it)"
line "processor" "$(grep -m1 'model name' /proc/cpuinfo 2>/dev/null | cut -d: -f2 | sed 's/^ //' | cut -c1-28)" "(record it)"
line "virtualisation" "$( (grep -qw hypervisor /proc/cpuinfo 2>/dev/null && echo 'hypervisor present') || echo 'none detected')" "none detected"
line "container" "$( ( [ -f /.dockerenv ] || grep -qE 'docker|kubepods|containerd' /proc/1/cgroup 2>/dev/null ) && echo 'yes' || echo 'none detected')" "none detected"
line "logical CPUs online" "$(value $SYS/online)" ""
line "SMT (hyper-threading) active" "$(value $SYS/smt/active)" "0"
line "thread siblings of CPU $CPU" "$(value $SYS/cpu$CPU/topology/thread_siblings_list)" "$CPU alone"
line "turbo disabled (intel_pstate)" "$(value $SYS/intel_pstate/no_turbo)" "1"
line "boost enabled (cpufreq)" "$(value $SYS/cpufreq/boost)" "0"
line "governor of CPU $CPU" "$(value $SYS/cpu$CPU/cpufreq/scaling_governor)" "performance"
line "frequency of CPU $CPU, kHz" "$(value $SYS/cpu$CPU/cpufreq/scaling_cur_freq)" "constant, = the base frequency"
line "min and max frequency, kHz" "$(value $SYS/cpu$CPU/cpufreq/scaling_min_freq) $(value $SYS/cpu$CPU/cpufreq/scaling_max_freq)" "equal"
line "isolated CPUs (isolcpus)" "$(value $SYS/isolated)" "contains $CPU"
line "CPUs without timer tick (nohz_full)" "$(value $SYS/nohz_full)" "contains $CPU"
line "kernel command line" "" ""
tr ' ' '\n' < /proc/cmdline 2>/dev/null | grep -E '^(isolcpus|nohz_full|rcu_nocbs|rcu_nocb_poll|irqaffinity|nmi_watchdog|intel_idle|processor\.max_cstate|tsc|clocksource|transparent_hugepage|skew_tick)' | sed 's/^/    /'
line "clock source" "$(value /sys/devices/system/clocksource/clocksource0/current_clocksource)" "tsc"
line "address randomisation (ASLR)" "$(value /proc/sys/kernel/randomize_va_space)" "0 (or setarch -R)"
line "perf_event_paranoid" "$(value /proc/sys/kernel/perf_event_paranoid)" "2 or less, to read the PMU"
line "transparent huge pages" "$(value /sys/kernel/mm/transparent_hugepage/enabled | cut -c1-28)" "[never]"
line "irqbalance running" "$( (pgrep -x irqbalance >/dev/null 2>&1 && echo yes) || echo no)" "no"
if [ -r /proc/interrupts ]; then
    line "interrupts counted on CPU $CPU" "$(awk -v c="$CPU" 'NR == 1 { for (i = 1; i <= NF; i++) if ($i == "CPU" c) col = i + 1 } NR > 1 && col && $col ~ /^[0-9]+$/ { s += $col } END { print s + 0 }' /proc/interrupts)" "does not grow during a run"
fi
for zone in /sys/class/thermal/thermal_zone*; do
    [ -r "$zone/temp" ] && line "temperature ($(cat "$zone/type" 2>/dev/null))" "$(awk '{ printf "%.1f C", $1 / 1000 }' "$zone/temp" 2>/dev/null)" "stable, far from the limit"
done
line "load average" "$(cut -d' ' -f1-3 /proc/loadavg 2>/dev/null)" "close to 0"
