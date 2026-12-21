// Exercise M2: three ways of measuring the same piece of code.
//
//   wall clock   clock_gettime(CLOCK_MONOTONIC_RAW), in nanoseconds
//   TSC          the instruction RDTSC (x86 only)
//   PMU          the counters "CPU cycles" and "instructions" of the performance monitoring unit, read through
//                perf_event_open (Linux only; needs kernel.perf_event_paranoid <= 2, and is usually refused
//                in a container or a virtual machine)
//
// usage: m02_counters [iterations]        (default: 20 000 000)
#include "m_clock.h"

#ifdef __linux__
#include <errno.h>
#include <linux/perf_event.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>

static int open_counter(uint64_t config) {
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.type = PERF_TYPE_HARDWARE;
    attr.size = sizeof(attr);
    attr.config = config;
    attr.disabled = 1;
    attr.exclude_kernel = 1;   // user mode only
    attr.exclude_hv = 1;
    return (int) syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);   // this thread, on any CPU
}

static uint64_t read_counter(int fd) {
    uint64_t value = 0;
    if (fd < 0 || read(fd, &value, sizeof(value)) != (ssize_t) sizeof(value)) {
        return 0;
    }
    return value;
}
#endif

// the work which is measured: a fixed number of iterations of a fixed computation
static uint64_t work(uint64_t iterations) {
    uint64_t state = 0x9E3779B97F4A7C15u, sum = 0;
    for (uint64_t i = 0; i < iterations; i++) {
        sum += m_random(&state);
    }
    return sum;
}

int main(int argc, char **argv) {
    uint64_t iterations = argc > 1 ? strtoull(argv[1], NULL, 10) : 20000000u;
    volatile uint64_t sink = 0;
    int cycles_fd = -1, instructions_fd = -1;
#ifdef __linux__
    cycles_fd = open_counter(PERF_COUNT_HW_CPU_CYCLES);
    instructions_fd = open_counter(PERF_COUNT_HW_INSTRUCTIONS);
    if (cycles_fd < 0) {
        printf("PMU: not available (perf_event_open: %s); see /proc/sys/kernel/perf_event_paranoid\n", strerror(errno));
    }
#else
    (void) instructions_fd;
    printf("PMU: not available (this program reads it on Linux only)\n");
#endif
    if (!M_HAS_TSC) {
        printf("TSC: not available (not an x86 processor)\n");
    }
    printf("%4s %14s %16s %16s %16s %12s\n", "run", "wall clock ns", "TSC ticks", "PMU cycles", "instructions", "ticks/cycle");
    for (int run = 0; run < 8; run++) {
#ifdef __linux__
        if (cycles_fd >= 0) {
            ioctl(cycles_fd, PERF_EVENT_IOC_RESET, 0);
            ioctl(cycles_fd, PERF_EVENT_IOC_ENABLE, 0);
        }
        if (instructions_fd >= 0) {
            ioctl(instructions_fd, PERF_EVENT_IOC_RESET, 0);
            ioctl(instructions_fd, PERF_EVENT_IOC_ENABLE, 0);
        }
#endif
        uint64_t ns = m_nanoseconds();
        uint64_t ticks = m_ticks();
        sink += work(iterations);
        ticks = m_ticks() - ticks;
        ns = m_nanoseconds() - ns;
        uint64_t cycles = 0, instructions = 0;
#ifdef __linux__
        if (cycles_fd >= 0) {
            ioctl(cycles_fd, PERF_EVENT_IOC_DISABLE, 0);
        }
        if (instructions_fd >= 0) {
            ioctl(instructions_fd, PERF_EVENT_IOC_DISABLE, 0);
        }
        cycles = read_counter(cycles_fd);
        instructions = read_counter(instructions_fd);
#endif
        printf("%4d %14llu ", run, (unsigned long long) ns);
        if (M_HAS_TSC) {
            printf("%16llu ", (unsigned long long) ticks);
        } else {
            printf("%16s ", "-");
        }
        if (cycles_fd >= 0) {
            printf("%16llu %16llu ", (unsigned long long) cycles, (unsigned long long) instructions);
        } else {
            printf("%16s %16s ", "-", "-");
        }
        if (M_HAS_TSC && cycles > 0) {
            printf("%12.3f\n", (double) ticks / (double) cycles);
        } else {
            printf("%12s\n", "-");
        }
    }
    return (int) (sink & 0);
}
