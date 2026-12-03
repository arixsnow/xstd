# Benchmarks

`xb.h` and `xb.c` are the benchmark harness. A benchmark program includes `xb.h` and
links `xb.c`, which provides `main()`.

## Writing a benchmark

```c
#include "xb.h"

XB_BENCH(hash_short_key)
{
    for (uint64_t i = 0; i < n; i++) {
        XB_KEEP(hash(key, 8));
    }
}
```

The body runs its work `n` times, and the harness chooses `n`. `XB_KEEP(value)` makes
the compiler compute `value`, so that the compiler cannot remove the work.
`XB_CLOBBER()` makes the compiler assume that memory has changed. Benchmarks run in
source order.

## Timing runs

```sh
make bench
build/bench/bench_self [-c CPU] [-r REPS] [-n N] [NAME...]
```

The harness pins itself to one CPU, by default the one it starts on (`-c` selects
another), and counts the user-mode cycles and instructions of each benchmark with the
hardware counters. Unless `-n` sets `n`, it doubles `n` until one run takes at least
2^25 cycles, about 10 ms at 3 GHz. It then runs `REPS` rounds (11 by default), and each
round runs every benchmark once. Each output line holds the name, `n`, and the median
and median absolute deviation, per call, of the cycles and of the instructions.

If the hardware counters are not available, the harness exits with status 77, which
`meson test` reports as SKIP. If the kernel shares the counters with another program
during a run, the harness stops with an error and prints no partial counts.

## Instruction counts

```sh
bench/callgrind.py build/bench/bench_self [NAME...]
```

`callgrind.py` runs the program under valgrind's callgrind tool, which needs no
hardware counters, and prints the exact number of instructions per call of each
benchmark. It needs valgrind 3.28 or later, and an xstd built with valgrind's headers
installed.

```sh
bench/callgrind.py --save-baseline base.json build/bench/bench_self
bench/callgrind.py --baseline base.json build/bench/bench_self
```

`--save-baseline` writes the counts to a file, and `--baseline` prints a table of the
change of each benchmark against that file. CI uses these two options to report how a
pull request changes the counts of its base.

## Machine setup

The hardware counters need `kernel.perf_event_paranoid` at 2 or lower.

Where the code waits for memory, its cycle count depends on the core clock, because
memory runs on a clock of its own. Governors other than `performance` change the core
clock with the load, and turbo changes it with temperature and power, so the counts
vary between runs. The `performance` governor with turbo off holds every core at its
base clock.

`tune.sh` makes these settings and restores them:

```sh
bench/tune.sh              # show the settings
sudo bench/tune.sh tune    # save them, then set them up
sudo bench/tune.sh reset   # restore the saved settings
```

`tune` sets the `scaling_governor` of every CPU to `performance`. It turns turbo off
through `no_turbo` under the intel_pstate driver, or through `boost` under other
cpufreq drivers, and lowers `kernel.perf_event_paranoid` to 2 if it is higher. It
writes only the values that differ from these. If a write fails, or a signal stops it,
`tune` writes back the values it started from, so it changes every setting or none.

The saved settings stay in `/run/xstd_bench_tune` until `reset` or a reboot. If `reset`
cannot restore a setting, it keeps them, so that it can run again. `tune` and `reset`
need flock(1), and one of them exits at once while the other holds
`/run/lock/xstd_bench_tune`. A power service such as tuned can change the settings
back.

The harness warns when the governor of its CPU is not `performance`, or when turbo is
on for that CPU. Instruction counts do not depend on these settings.

## The harness's own benchmarks

`self.c` holds `empty`, which measures the loop alone, and `nop16`, whose body is 16
instructions. `meson test` checks that `nop16` costs 16 instructions per call more than
`empty`.
