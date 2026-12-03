/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

#include "xb.h"

#include <errno.h>
#include <inttypes.h>
#include <linux/perf_event.h>
#include <sched.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>

#if XB_CALLGRIND
#include <valgrind/callgrind.h>
#endif

/* Weak, so that a program without entries links and reports the error. */
[[gnu::weak]] extern const struct xb_bench __start_xb_bench[];
[[gnu::weak]] extern const struct xb_bench __stop_xb_bench[];

static constexpr unsigned DEFAULT_REPS = 11;
/* A power of two, as compilers unroll loops by powers of two. */
static constexpr uint64_t DEFAULT_CALLGRIND_N = 1024;
/* Cycles of one calibrated repetition: about 10 ms at 3 GHz. */
static constexpr uint64_t CYCLE_BUDGET = UINT64_C(1) << 25U;
static constexpr uint64_t MAX_N = UINT64_C(1) << 40U;
/* Exit status for "cannot run here", which meson test reports as SKIP. */
static constexpr int EXIT_SKIP = 77;
static constexpr size_t LINE_SIZE = 64;
static constexpr size_t PATH_SIZE = 96;
/* The callgrind dump label: a benchmark's name and its call count. */
static constexpr size_t LABEL_SIZE = 128;

/* The words of a group read, in order. */
enum group_read {
    READ_COUNTERS,
    READ_ENABLED,
    READ_RUNNING,
    READ_CYCLES,
    READ_INSTRUCTIONS,
    READ_WORDS,
};

enum mode {
    MODE_PERF,
    MODE_CALLGRIND,
};

struct options {
    enum mode mode;
    int cpu;
    unsigned reps;
    uint64_t n;
};

struct counters {
    int group;
    int instructions;
};

struct sample {
    uint64_t cycles;
    uint64_t instructions;
};

[[noreturn, gnu::format(printf, 2, 3)]] static void die(int status,
    const char *fmt, ...)
{
    int saved = errno;
    va_list ap;

    fprintf(stderr, "%s: ", program_invocation_short_name);
    /* The write above can change errno, which a %m in fmt reads. */
    errno = saved;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    exit(status);
}

static void warn(const char *message)
{
    fprintf(stderr, "%s: warning: %s\n", program_invocation_short_name,
        message);
}

[[noreturn]] static void usage(void)
{
    fprintf(stderr,
        "usage: %s [-c CPU] [-r REPS] [-n N] [-m perf|callgrind] [NAME...]\n",
        program_invocation_short_name);
    exit(EXIT_FAILURE);
}

static uint64_t parse_number(const char *s, uint64_t min, uint64_t max)
{
    char *end;
    unsigned long long v;

    errno = 0;
    v = strtoull(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0' || v < min || v > max) {
        usage();
    }
    return v;
}

static int by_position(const void *a, const void *b)
{
    const struct xb_bench *x = *(const struct xb_bench *const *)a;
    const struct xb_bench *y = *(const struct xb_bench *const *)b;
    int c;

    c = strcmp(x->file, y->file);
    return c ? c : (x->line > y->line) - (x->line < y->line);
}

static int by_value(const void *a, const void *b)
{
    double x = *(const double *)a;
    double y = *(const double *)b;

    return (x > y) - (x < y);
}

/* The median of v[0..n), which it reorders. */
static double median(double *v, size_t n)
{
    qsort(v, n, sizeof(*v), by_value);
    return n % 2 ? v[n / 2] : (v[(n / 2) - 1] + v[n / 2]) / 2;
}

/* The median absolute deviation of v[0..n) from m, with n values in tmp. */
static double mad(const double *v, size_t n, double m, double *tmp)
{
    for (size_t i = 0; i < n; i++) {
        tmp[i] = v[i] > m ? v[i] - m : m - v[i];
    }
    return median(tmp, n);
}

[[gnu::format(printf, 3, 4)]] static void format(char *buf, size_t size,
    const char *fmt, ...)
{
    va_list ap;
    int len;

    va_start(ap, fmt);
    len = vsnprintf(buf, size, fmt, ap);
    va_end(ap);
    if (len < 0 || (size_t)len >= size) {
        die(EXIT_FAILURE, "a label or path is too long");
    }
}

/* The first line of a file, without its newline. */
static bool read_line(const char *path, char *buf, int size)
{
    FILE *f;
    char *newline;
    bool ok;

    f = fopen(path, "re");
    if (!f) {
        return false;
    }
    ok = fgets(buf, size, f) != nullptr;
    if (fclose(f) != 0 || !ok) {
        return false;
    }
    newline = strchr(buf, '\n');
    if (newline) {
        *newline = '\0';
    }
    return true;
}

static int pin(int cpu)
{
    cpu_set_t set;

    if (cpu < 0) {
        cpu = sched_getcpu();
        if (cpu < 0) {
            die(EXIT_FAILURE, "sched_getcpu: %m");
        }
    }
    CPU_ZERO(&set);
    CPU_SET((size_t)cpu, &set);
    if (sched_setaffinity(0, sizeof(set), &set) != 0) {
        die(EXIT_FAILURE, "pinning to CPU %d: %m", cpu);
    }
    return cpu;
}

/* Warn about a CPU state that makes cycle counts vary between runs. */
static void check_cpu(int cpu)
{
    char path[PATH_SIZE];
    char value[LINE_SIZE];
    bool turbo;

    format(path, sizeof(path),
        "/sys/devices/system/cpu/cpu%d/cpufreq/scaling_governor", cpu);
    if (read_line(path, value, sizeof(value))
        && strcmp(value, "performance") != 0) {
        warn("the CPU governor is not performance");
    }

    /* intel_pstate has only no_turbo.  Other drivers keep boost per policy. */
    if (read_line("/sys/devices/system/cpu/intel_pstate/no_turbo", value,
            sizeof(value))) {
        turbo = strcmp(value, "0") == 0;
    } else {
        format(path, sizeof(path),
            "/sys/devices/system/cpu/cpu%d/cpufreq/boost", cpu);
        turbo = read_line(path, value, sizeof(value))
            && strcmp(value, "1") == 0;
    }
    if (turbo) {
        warn("turbo is on");
    }
}

static int open_counter(uint64_t config, int group)
{
    struct perf_event_attr attr = {
        .size = sizeof(attr),
        .type = PERF_TYPE_HARDWARE,
        .config = config,
        .exclude_kernel = 1,
        .exclude_hv = 1,
        .read_format = (uint64_t)PERF_FORMAT_GROUP
            | (uint64_t)PERF_FORMAT_TOTAL_TIME_ENABLED
            | (uint64_t)PERF_FORMAT_TOTAL_TIME_RUNNING,
    };

    /* The group starts disabled.  Members follow their leader. */
    if (group < 0) {
        attr.disabled = 1;
    }
    return (int)syscall(SYS_perf_event_open, &attr, 0, -1, group, 0);
}

static struct counters open_counters(void)
{
    struct counters c = {.group = -1, .instructions = -1};

    c.group = open_counter(PERF_COUNT_HW_CPU_CYCLES, -1);
    if (c.group >= 0) {
        c.instructions = open_counter(PERF_COUNT_HW_INSTRUCTIONS, c.group);
    }
    if (c.instructions < 0) {
        die(EXIT_SKIP,
            "perf_event_open: %m (hardware counters must be available, and "
            "kernel.perf_event_paranoid 2 or lower)");
    }
    return c;
}

static void control(const struct counters *c, unsigned long request)
{
    if (ioctl(c->group, request, (unsigned long)PERF_IOC_FLAG_GROUP) != 0) {
        die(EXIT_FAILURE, "perf ioctl: %m");
    }
}

static struct sample measure(const struct counters *c, const struct xb_bench *b,
    uint64_t n)
{
    uint64_t v[READ_WORDS];

    control(c, PERF_EVENT_IOC_RESET);
    control(c, PERF_EVENT_IOC_ENABLE);
    b->run(n);
    control(c, PERF_EVENT_IOC_DISABLE);
    if (read(c->group, v, sizeof(v)) != (ssize_t)sizeof(v)) {
        die(EXIT_FAILURE, "reading the counters: %m");
    }
    /* Other users shared the counters, so the counts are partial. */
    if (v[READ_RUNNING] != v[READ_ENABLED]) {
        die(EXIT_FAILURE,
            "the counters were multiplexed: stop other users of "
            "the hardware counters (perf, the NMI watchdog)");
    }
    return (struct sample){
        .cycles = v[READ_CYCLES],
        .instructions = v[READ_INSTRUCTIONS],
    };
}

static uint64_t calibrate(const struct counters *c, const struct xb_bench *b)
{
    uint64_t n = 1;

    while (n < MAX_N && measure(c, b, n).cycles < CYCLE_BUDGET) {
        n *= 2;
    }
    return n;
}

static void run_perf(const struct xb_bench **v, size_t count,
    const struct options *opt)
{
    size_t reps = opt->reps;
    uint64_t *n;
    double *cycles;
    double *instructions;
    double *tmp;
    double *cy;
    double *in;
    double cy_med;
    double in_med;
    struct counters c;
    struct sample s;
    size_t k;
    int cpu;

    if (count == 0) {
        return;
    }
    n = calloc(count, sizeof(*n));
    cycles = calloc(count * reps, sizeof(*cycles));
    instructions = calloc(count * reps, sizeof(*instructions));
    tmp = calloc(reps, sizeof(*tmp));
    if (!n || !cycles || !instructions || !tmp) {
        die(EXIT_FAILURE, "out of memory");
    }
    cpu = pin(opt->cpu);
    check_cpu(cpu);
    c = open_counters();

    for (size_t i = 0; i < count; i++) {
        n[i] = opt->n ? opt->n : calibrate(&c, v[i]);
        v[i]->run(n[i]);
    }
    /* Interleaved, so that a drift of the machine spreads over all. */
    for (size_t r = 0; r < reps; r++) {
        for (size_t i = 0; i < count; i++) {
            s = measure(&c, v[i], n[i]);
            k = (i * reps) + r;
            cycles[k] = (double)s.cycles / (double)n[i];
            instructions[k] = (double)s.instructions / (double)n[i];
        }
    }

    printf("# CPU %d, %zu repetitions, per call: median and MAD\n", cpu, reps);
    printf("# name n cycles mad instructions mad\n");
    for (size_t i = 0; i < count; i++) {
        cy = &cycles[i * reps];
        in = &instructions[i * reps];
        cy_med = median(cy, reps);
        in_med = median(in, reps);
        printf("%s %" PRIu64 " %.2f %.2f %.2f %.2f\n", v[i]->name, n[i], cy_med,
            mad(cy, reps, cy_med, tmp), in_med, mad(in, reps, in_med, tmp));
    }
    free(tmp);
    free(instructions);
    free(cycles);
    free(n);
}

#if XB_CALLGRIND
/*
 * One function for both passes, so that both measure the same instructions
 * around the benchmark's own.
 */
[[gnu::noinline]] static void callgrind_window(void (*run)(uint64_t),
    uint64_t calls, const char *label)
{
    CALLGRIND_ZERO_STATS;
    run(calls);
    CALLGRIND_DUMP_STATS_AT(label);
}
#endif

static void run_callgrind([[maybe_unused]] const struct xb_bench **v,
    [[maybe_unused]] size_t count, [[maybe_unused]] uint64_t n)
{
#if XB_CALLGRIND
    char label[LABEL_SIZE];

    if (!RUNNING_ON_VALGRIND) {
        die(EXIT_FAILURE, "-m callgrind runs under valgrind --tool=callgrind");
    }
    /* Two dumps per benchmark, after n and after 2n calls. */
    for (size_t i = 0; i < count; i++) {
        v[i]->run(1);
        for (uint64_t k = 1; k <= 2; k++) {
            format(label, sizeof(label), "%s %" PRIu64, v[i]->name, k * n);
            callgrind_window(v[i]->run, k * n, label);
        }
    }
#else
    die(EXIT_SKIP, "built without <valgrind/callgrind.h>");
#endif
}

static struct options parse_options(int argc, char **argv)
{
    struct options opt = {.mode = MODE_PERF, .cpu = -1, .reps = DEFAULT_REPS};
    int c;

    while ((c = getopt(argc, argv, "c:r:n:m:")) != -1) {
        switch (c) {
            case 'c':
                opt.cpu = (int)parse_number(optarg, 0, CPU_SETSIZE - 1);
                break;
            case 'r':
                opt.reps = (unsigned)parse_number(optarg, 1, UINT16_MAX);
                break;
            case 'n':
                opt.n = parse_number(optarg, 1, MAX_N);
                break;
            case 'm':
                if (strcmp(optarg, "perf") == 0) {
                    opt.mode = MODE_PERF;
                } else if (strcmp(optarg, "callgrind") == 0) {
                    opt.mode = MODE_CALLGRIND;
                } else {
                    usage();
                }
                break;
            default:
                usage();
        }
    }
    return opt;
}

static bool named(const char *name, char **names, int count)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(name, names[i]) == 0) {
            return true;
        }
    }
    return false;
}

static bool registered(const char *name, const struct xb_bench **v,
    size_t total)
{
    for (size_t i = 0; i < total; i++) {
        if (strcmp(v[i]->name, name) == 0) {
            return true;
        }
    }
    return false;
}

/*
 * Sorts v[0..total) into source order and keeps the benchmarks in names, or
 * all if there are none.  Returns how many are kept.
 */
static size_t select_benchmarks(const struct xb_bench **v, size_t total,
    char **names, int count)
{
    size_t kept = 0;

    qsort((void *)v, total, sizeof(*v), by_position);
    if (count == 0) {
        return total;
    }
    for (int a = 0; a < count; a++) {
        if (!registered(names[a], v, total)) {
            die(EXIT_FAILURE, "no benchmark named %s", names[a]);
        }
    }
    for (size_t i = 0; i < total; i++) {
        if (named(v[i]->name, names, count)) {
            v[kept++] = v[i];
        }
    }
    return kept;
}

int main(int argc, char **argv)
{
    /* The bounds are separate objects, so count from their addresses. */
    size_t total = ((uintptr_t)__stop_xb_bench - (uintptr_t)__start_xb_bench)
        / sizeof(struct xb_bench);
    const struct xb_bench **v;
    struct options opt;
    size_t count;

    opt = parse_options(argc, argv);
    if (total == 0) {
        die(EXIT_FAILURE, "no benchmarks registered");
    }
    v = (const struct xb_bench **)malloc(total * sizeof(*v));
    if (!v) {
        die(EXIT_FAILURE, "out of memory");
    }
    for (size_t i = 0; i < total; i++) {
        v[i] = &__start_xb_bench[i];
    }
    count = select_benchmarks(v, total, &argv[optind], argc - optind);

    if (opt.mode == MODE_CALLGRIND) {
        run_callgrind(v, count, opt.n ? opt.n : DEFAULT_CALLGRIND_N);
    } else {
        run_perf(v, count, &opt);
    }
    free((void *)v);
    errno = 0;
    if (fflush(stdout) != EOF && !ferror(stdout)) {
        return EXIT_SUCCESS;
    }
    /* errno is 0 when the failure was an earlier write. */
    if (errno != 0) {
        die(EXIT_FAILURE, "cannot write to standard output: %m");
    }
    die(EXIT_FAILURE, "cannot write to standard output");
}
