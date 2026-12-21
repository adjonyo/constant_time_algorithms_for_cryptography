#!/bin/sh
# Exercise M7: count the interrupts which a logical CPU receives during an interval. No root needed.
#
# usage: ./irq_count.sh <cpu> [seconds]       (default: 10 seconds)
#
# It reads /proc/interrupts twice and prints, for each line whose count on this CPU has changed, the difference.
# On a core which is isolated, without timer tick and without device interrupt, and on which one task runs,
# almost nothing should be listed.
CPU="${1:?usage: $0 <cpu> [seconds]}"
SECONDS_TO_WAIT="${2:-10}"
[ -r /proc/interrupts ] || { echo "/proc/interrupts is not available on this system"; exit 0; }
snapshot() {
    awk -v c="$CPU" 'NR == 1 { for (i = 1; i <= NF; i++) if ($i == "CPU" c) col = i + 1; next }
        col && $col ~ /^[0-9]+$/ { name = $1; text = ""; for (i = NF - 2; i <= NF; i++) if (i > col) text = text " " $i; print name, $col, text }' /proc/interrupts
}
BEFORE=$(snapshot)
[ -n "$BEFORE" ] || { echo "CPU $CPU is not in /proc/interrupts"; exit 1; }
sleep "$SECONDS_TO_WAIT"
AFTER=$(snapshot)
echo "interrupts received by CPU $CPU in $SECONDS_TO_WAIT s:"
{ echo "$BEFORE" | sed 's/^/B /'; echo "$AFTER" | sed 's/^/A /'; } | awk '
    $1 == "B" { before[$2] = $3 }
    $1 == "A" { d = $3 - before[$2]; if (d > 0) { text = ""; for (i = 4; i <= NF; i++) text = text " " $i; printf "  %-8s %8d %s\n", $2, d, text; total += d } }
    END { printf "  %-8s %8d\n", "total", total + 0 }'
