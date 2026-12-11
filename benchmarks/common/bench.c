#if defined(__linux__)
#define _GNU_SOURCE
#endif

#include "bench.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>

#if defined(__APPLE__)
#include <pthread.h>
#include <pthread/qos.h>
#endif

#if defined(__linux__)
#include <sched.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <linux/perf_event.h>
#endif

static int bench_initialised = 0;
static int bench_cycles_fd = -1, bench_instructions_fd = -1;
static uint64_t bench_sample_ns = 200000u;
static uint32_t bench_samples = 301;
static const char *bench_filter = NULL;
static FILE *bench_csv = NULL;
static double bench_overhead_ns = 0, bench_overhead_cycles = 0;

static uint64_t bench_time_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC_RAW, &t);
    return (uint64_t) t.tv_sec * 1000000000u + (uint64_t) t.tv_nsec;
}

#if defined(__linux__)
// PMU counter of this thread, user mode only: the kernel saves and restores it at each context switch, so that
// the cycles of the other processes and of the interrupts are not counted. Cycles spent in system calls are not
// counted either: a function which relies on the kernel must be judged on its wall-clock time.
static int bench_open_counter(uint64_t config) {
    struct perf_event_attr attributes;
    memset(&attributes, 0, sizeof(attributes));
    attributes.type = PERF_TYPE_HARDWARE;
    attributes.size = sizeof(attributes);
    attributes.config = config;
    attributes.exclude_kernel = 1;
    attributes.exclude_hv = 1;
    return (int) syscall(SYS_perf_event_open, &attributes, 0, -1, -1, 0);
}

static uint64_t bench_read_counter(int fd) {
    uint64_t value = 0;
    if (fd < 0 || read(fd, &value, sizeof(value)) != (ssize_t) sizeof(value))
        return 0;
    return value;
}

static void bench_print_file(const char *label, const char *path) {
    char line[256];
    FILE *file = fopen(path, "r");
    if (file == NULL)
        return;
    if (fgets(line, sizeof(line), file) != NULL) {
        line[strcspn(line, "\n")] = 0;
        printf("#   %-28s %s\n", label, line);
    }
    fclose(file);
}

static int bench_read_int(const char *path, int fallback) {
    int value = fallback;
    FILE *file = fopen(path, "r");
    if (file == NULL)
        return fallback;
    if (fscanf(file, "%d", &value) != 1)
        value = fallback;
    fclose(file);
    return value;
}
#else
static uint64_t bench_read_counter(int fd) {
    (void) fd;
    return 0;
}
#endif

static int bench_compare(const void *a, const void *b) {
    double x = *(const double *) a, y = *(const double *) b;
    return (x > y) - (x < y);
}

void bench_environment(void) {
    const char *value;
    if (bench_initialised)
        return;
    bench_initialised = 1;

    if ((value = getenv("BENCH_SAMPLE_US")) != NULL && atoi(value) > 0)
        bench_sample_ns = (uint64_t) atoi(value) * 1000u;
    if ((value = getenv("BENCH_SAMPLES")) != NULL && atoi(value) >= 3)
        bench_samples = (uint32_t) atoi(value);
    if (bench_samples > BENCH_MAX_SAMPLES)
        bench_samples = BENCH_MAX_SAMPLES;
    bench_filter = getenv("BENCH_FILTER");

    printf("\n# Measurement environment\n");
#if defined(__linux__)
    {
        char path[128];
        int cpu, paranoid, no_turbo, boost;
        if ((value = getenv("BENCH_CPU")) != NULL) {
            cpu_set_t set;
            CPU_ZERO(&set);
            CPU_SET(atoi(value), &set);
            if (sched_setaffinity(0, sizeof(set), &set) != 0)
                printf("#   WARNING: cannot pin the process to the CPU %s\n", value);
        }
        cpu = sched_getcpu();
        printf("#   %-28s %d%s\n", "running on logical CPU", cpu,
               getenv("BENCH_CPU") != NULL ? " (pinned)" : " (NOT pinned: set BENCH_CPU, on a hybrid processor choose a performance core)");
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cpufreq/scaling_governor", cpu);
        bench_print_file("frequency governor", path);
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cpufreq/scaling_cur_freq", cpu);
        bench_print_file("current frequency (kHz)", path);
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cpufreq/base_frequency", cpu);
        bench_print_file("base frequency (kHz)", path);
        no_turbo = bench_read_int("/sys/devices/system/cpu/intel_pstate/no_turbo", -1);
        boost = bench_read_int("/sys/devices/system/cpu/cpufreq/boost", -1);
        if (no_turbo >= 0)
            printf("#   %-28s %s\n", "turbo", no_turbo ? "off" : "ON (turn it off: the frequency depends on the load and on the temperature)");
        else if (boost >= 0)
            printf("#   %-28s %s\n", "turbo", boost ? "ON (turn it off: the frequency depends on the load and on the temperature)" : "off");
        bench_print_file("SMT (hyper-threading)", "/sys/devices/system/cpu/smt/control");
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/topology/thread_siblings_list", cpu);
        bench_print_file("thread siblings of this CPU", path);
        bench_print_file("isolated CPUs (isolcpus)", "/sys/devices/system/cpu/isolated");
        paranoid = bench_read_int("/proc/sys/kernel/perf_event_paranoid", 99);
        printf("#   %-28s %d\n", "perf_event_paranoid", paranoid);

        bench_cycles_fd = bench_open_counter(PERF_COUNT_HW_CPU_CYCLES);
        bench_instructions_fd = bench_open_counter(PERF_COUNT_HW_INSTRUCTIONS);
        if (bench_cycles_fd < 0)
            printf("#   WARNING: no access to the PMU cycle counter (virtual machine or container, or\n"
                   "#   perf_event_paranoid too high: sysctl kernel.perf_event_paranoid=1). Only the wall-clock time is reported.\n");
        else
            printf("#   %-28s PMU (perf_event), this thread, user mode only\n", "cycle counter");
    }
#else
#if defined(__APPLE__)
    // macOS has no public interface to pin a thread to a core. The quality-of-service class is a hint to the
    // scheduler: "user initiated" work is scheduled on the performance cores
    if (pthread_set_qos_class_self_np(QOS_CLASS_USER_INITIATED, 0) == 0)
        printf("#   %-28s QOS_CLASS_USER_INITIATED (hint to run on a performance core)\n", "scheduling class");
#endif
    printf("#   operating system without access to the PMU from user code (macOS): only the wall-clock time is reported.\n"
           "#   Turbo, the frequency governor and the pinning to a core cannot be controlled here: use these numbers to\n"
           "#   compare implementations measured in the same run, not as absolute values.\n");
#endif
    printf("#   %-28s CLOCK_MONOTONIC_RAW\n", "wall clock");
    printf("#   %-28s %u samples, each of about %.0f microseconds, after a warm-up\n", "protocol", bench_samples,
           (double) bench_sample_ns / 1e3);
    printf("#   %-28s 5th percentile (p5) and median of the samples\n", "reported");

    // keep the processor busy for 200 ms before the first measurement: a frequency governor other than
    // "performance" needs tens of milliseconds to raise the clock of an idle core
    {
        uint64_t start = bench_time_ns();
        volatile uint64_t spin = 0;
        while (bench_time_ns() - start < 200000000u)
            spin += 1;
    }

    // cost of one empty measurement (two readings of the clock and of the counters)
    {
        double ns[51], cycles[51];
        for (int i = 0; i < 51; ++i) {
            uint64_t t0 = bench_time_ns();
            uint64_t c0 = bench_read_counter(bench_cycles_fd);
            (void) bench_read_counter(bench_instructions_fd);
            uint64_t c1 = bench_read_counter(bench_cycles_fd);
            (void) bench_read_counter(bench_instructions_fd);
            uint64_t t1 = bench_time_ns();
            ns[i] = (double) (t1 - t0);
            cycles[i] = (double) (c1 - c0);
        }
        qsort(ns, 51, sizeof(double), bench_compare);
        qsort(cycles, 51, sizeof(double), bench_compare);
        bench_overhead_ns = ns[25];
        bench_overhead_cycles = cycles[25];
        printf("#   %-28s %.0f ns", "cost of one measurement", bench_overhead_ns);
        if (bench_cycles_fd >= 0)
            printf(", %.0f cycles", bench_overhead_cycles);
        printf(" (amortised over the calls of a sample)\n");
    }

    if ((value = getenv("BENCH_CSV")) != NULL) {
        int is_new = 1;
        FILE *existing = fopen(value, "r");
        if (existing != NULL) {
            is_new = fgetc(existing) == EOF;
            fclose(existing);
        }
        bench_csv = fopen(value, "a");
        if (bench_csv != NULL && is_new)
            fprintf(bench_csv, "module,function,kind,input,calls_per_sample,samples,median_ns,p5_ns,q1_ns,q3_ns,"
                               "median_cycles,p5_cycles,median_instructions\n");
    }
    printf("#\n# %-58s %-6s %-6s %12s %12s %7s %12s %12s %8s\n", "function", "kind", "input", "median ns", "p5 ns", "IQR %",
           "med. cycles", "p5 cycles", "ins/cyc");
}

void bench_start(bench_t *bench, const char *module, const char *name, const char *kind, const char *input) {
    bench_environment();
    memset(bench, 0, sizeof(*bench));
    bench->module = module;
    bench->name = name;
    bench->kind = kind;
    bench->input = input;
    bench->batch = 1;
    bench->samples = bench_samples;
    bench->skipped = (uint8_t) (bench_filter != NULL && strstr(name, bench_filter) == NULL);
}

static void bench_report(bench_t *bench) {
    uint32_t n = bench->samples;
    double median_ns, min_ns, q1, q3, median_cycles = 0, min_cycles = 0, median_instructions = 0;
    const char *kind = strcmp(bench->kind, "no-leak-in-this-build") == 0 ? "leak*" : bench->kind;
    qsort(bench->ns, n, sizeof(double), bench_compare);
    qsort(bench->cycles, n, sizeof(double), bench_compare);
    qsort(bench->instructions, n, sizeof(double), bench_compare);
    median_ns = bench->ns[n / 2];
    min_ns = bench->ns[n / 20];
    q1 = bench->ns[n / 4];
    q3 = bench->ns[(3 * n) / 4];
    printf("  %-58s %-6s %-6s %12.1f %12.1f %7.1f", bench->name, kind, bench->input, median_ns, min_ns,
           median_ns > 0 ? 100.0 * (q3 - q1) / median_ns : 0.0);
    if (bench_cycles_fd >= 0) {
        median_cycles = bench->cycles[n / 2];
        min_cycles = bench->cycles[n / 20];
        median_instructions = bench->instructions[n / 2];
        printf(" %12.1f %12.1f %8.2f", median_cycles, min_cycles,
               median_cycles > 0 ? median_instructions / median_cycles : 0.0);
    } else {
        printf(" %12s %12s %8s", "-", "-", "-");
    }
    printf("\n");
    if (bench_csv != NULL) {
        fprintf(bench_csv, "%s,%s,%s,%s,%llu,%u,%.2f,%.2f,%.2f,%.2f,", bench->module, bench->name, bench->kind,
                bench->input, (unsigned long long) bench->batch, n, median_ns, min_ns, q1, q3);
        if (bench_cycles_fd >= 0)
            fprintf(bench_csv, "%.2f,%.2f,%.2f\n", median_cycles, min_cycles, median_instructions);
        else
            fprintf(bench_csv, ",,\n");
        fflush(bench_csv);
    }
}

// phase 0: first call. phase 1: warm-up and calibration of the batch. phase 2: samples.
uint8_t bench_continue(bench_t *bench) {
    uint64_t now, cycles, instructions, elapsed;
    if (bench->skipped)
        return 0;
    now = bench_time_ns();
    cycles = bench_read_counter(bench_cycles_fd);
    instructions = bench_read_counter(bench_instructions_fd);

    if (bench->phase == 0) {
        bench->phase = 1;
        bench->warmup_start_ns = now;
    } else if (bench->phase == 1) {
        // warm-up: the batch is doubled until it lasts long enough for the caches, the branch predictor and the
        // clock of the processor to be in their steady state, then it is scaled to the duration of a sample
        elapsed = now - bench->start_ns;
        bench->calls += bench->batch;
        if (elapsed < 10 * bench_sample_ns && now - bench->warmup_start_ns < 200 * bench_sample_ns) {
            bench->batch *= 2;
        } else {
            double per_call = (double) elapsed / (double) bench->batch;
            uint64_t batch = per_call > 0 ? (uint64_t) ((double) bench_sample_ns / per_call) : bench->batch;
            bench->batch = batch < 1 ? 1 : batch;
            // a long operation is sampled fewer times: at most about 3 seconds for a function
            if (per_call * (double) bench->batch * bench->samples > 3e9) {
                uint32_t samples = (uint32_t) (3e9 / (per_call * (double) bench->batch));
                bench->samples = samples < 5 ? 5 : samples;
            }
            bench->phase = 2;
        }
    } else {
        double calls = (double) bench->batch;
        bench->ns[bench->sample] = (double) (now - bench->start_ns) / calls;
        bench->cycles[bench->sample] = (double) (cycles - bench->start_cycles) / calls;
        bench->instructions[bench->sample] = (double) (instructions - bench->start_instructions) / calls;
        if (++bench->sample == bench->samples) {
            bench_report(bench);
            return 0;
        }
    }
    bench->start_instructions = bench_read_counter(bench_instructions_fd);
    bench->start_cycles = bench_read_counter(bench_cycles_fd);
    bench->start_ns = bench_time_ns();
    return 1;
}

static void bench_probe_signal(int signal_number) {
    (void) signal_number;
    _exit(1);
}

int bench_probe_begin(void) {
    int pid;
    fflush(stdout);
    if (bench_csv != NULL)
        fflush(bench_csv);
    pid = (int) fork();
    if (pid == 0) {
        signal(SIGSEGV, bench_probe_signal);
        signal(SIGBUS, bench_probe_signal);
        signal(SIGILL, bench_probe_signal);
        signal(SIGFPE, bench_probe_signal);
        signal(SIGABRT, bench_probe_signal);
        signal(SIGALRM, bench_probe_signal);
        alarm(30);
    }
    return pid;
}

void bench_probe_exit(void) {
    _exit(0);
}

uint8_t bench_probe_end(int pid) {
    int status = 0;
    if (pid < 0 || waitpid(pid, &status, 0) != pid)
        return 0;
    return (uint8_t) (WIFEXITED(status) && WEXITSTATUS(status) == 0);
}

void bench_not_applicable(const char *module, const char *name, const char *kind, const char *input) {
    bench_environment();
    (void) module;
    if (bench_filter != NULL && strstr(name, bench_filter) == NULL)
        return;
    printf("  %-58s %-6s %-6s %12s (these inputs are not valid for this function)\n", name,
           strcmp(kind, "no-leak-in-this-build") == 0 ? "leak*" : kind, input, "n/a");
}

// The initial stack pointer of a process depends on the length of the name of the executable, of its arguments
// and of the environment. The position of the local variables relative to the pages and to the cache lines
// follows, and with it, sometimes, the speed of the code. Stack is consumed here until the pointer is on a page
// boundary, so that every run starts from the same alignment.
void bench_run_aligned(void (*function)(void)) {
    volatile uint8_t marker = 0;
    uintptr_t position = (uintptr_t) &marker;
    volatile uint8_t padding[(position & 4095u) + 64u];
    padding[0] = marker;
    function();
    marker = padding[0];
}

void bench_fill(void *buffer, uint32_t byte_size) {
    static uint64_t state = 0x9E3779B97F4A7C15u;
    uint8_t *bytes = (uint8_t *) buffer;
    for (uint32_t i = 0; i < byte_size; ++i) {
        state ^= state << 13u;
        state ^= state >> 7u;
        state ^= state << 17u;
        bytes[i] = (uint8_t) (state >> 32u);
    }
}
