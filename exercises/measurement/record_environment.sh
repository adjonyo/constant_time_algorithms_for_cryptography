#!/bin/sh
# Exercise M11: record the environment of a measurement, so that the result can be interpreted and reproduced.
#
# usage: ./record_environment.sh <cpu> [command of the compiler] > environment.txt
#
# The record contains nothing which identifies the machine on a network or its user: no host name,
# no address, no user name, no path. Read it before you publish it all the same.
CPU="${1:?usage: $0 <cpu> [compiler]}"
CC="${2:-cc}"
SYS=/sys/devices/system/cpu
value() { if [ -r "$1" ]; then v=$(head -1 "$1" 2>/dev/null); echo "${v:-(empty)}"; else echo "not available"; fi; }

echo "date (UTC): $(date -u '+%Y-%m-%d %H:%M')"
echo "system: $(uname -s) $(uname -r) $(uname -m)"
echo "compiler: $($CC --version 2>/dev/null | head -1)"
if [ "$(uname -s)" = Linux ]; then
    echo "processor: $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2 | sed 's/^ //')"
    echo "microcode: $(grep -m1 microcode /proc/cpuinfo | cut -d: -f2 | sed 's/^ //')"
    # only the parameters which matter for a measurement: the rest of the command line can identify the machine
    echo "kernel command line (measurement parameters): $(tr ' ' '\n' < /proc/cmdline | grep -E '^(isolcpus|nohz_full|rcu_nocbs|rcu_nocb_poll|irqaffinity|nmi_watchdog|intel_idle|processor\.max_cstate|tsc|clocksource|transparent_hugepage|skew_tick)' | tr '\n' ' ')"
    echo "measurement core: $CPU"
    echo "isolated cores: $(value $SYS/isolated)"
    echo "cores without timer tick: $(value $SYS/nohz_full)"
    echo "SMT active: $(value $SYS/smt/active)"
    echo "turbo disabled (intel_pstate): $(value $SYS/intel_pstate/no_turbo)"
    echo "boost (cpufreq): $(value $SYS/cpufreq/boost)"
    echo "governor of the measurement core: $(value $SYS/cpu$CPU/cpufreq/scaling_governor)"
    echo "frequency of the measurement core (kHz): $(value $SYS/cpu$CPU/cpufreq/scaling_cur_freq)"
    echo "clock source: $(value /sys/devices/system/clocksource/clocksource0/current_clocksource)"
    echo "randomize_va_space: $(value /proc/sys/kernel/randomize_va_space)"
    echo "perf_event_paranoid: $(value /proc/sys/kernel/perf_event_paranoid)"
    echo "transparent huge pages: $(value /sys/kernel/mm/transparent_hugepage/enabled)"
    echo "virtualisation: $( (grep -qw hypervisor /proc/cpuinfo && echo 'hypervisor present') || echo 'none detected')"
    for zone in /sys/class/thermal/thermal_zone*; do
        [ -r "$zone/temp" ] && echo "temperature ($(cat "$zone/type" 2>/dev/null)): $(awk '{ printf "%.1f C", $1 / 1000 }' "$zone/temp")"
    done
    echo "load average: $(cut -d' ' -f1-3 /proc/loadavg)"
else
    echo "processor: $(sysctl -n machdep.cpu.brand_string 2>/dev/null || echo 'not available')"
    echo "note: on this system the frequency, the core and the counters are not controlled"
fi
# what was measured: fill these lines by hand, or from your build script
echo "source: commit $(git rev-parse --short HEAD 2>/dev/null || echo unknown)$(git diff --quiet 2>/dev/null || echo ' plus local changes')"
echo "flags: (to fill)"
echo "pinning and command: (to fill)"
