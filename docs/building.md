# Building xstd

## Requirements

| Tool | Minimum | Needed for |
|---|---|---|
| Linux on x86-64 or aarch64 | 7.0 | building and running the tests |
| glibc | 2.44 | building |
| GCC or Clang | GCC 16, Clang 23 | building |
| Meson | 1.12 | building |
| Ninja | 1.13 | building |
| Python 3 | 3.15 | `meson setup`, the tests, and the checks |
| GNU binutils (`readelf`, `nm`) | 2.47 | the tests |
| GNU make | 4.4 | the `Makefile` |
| clang-format | 23 | `make format` |
| clang-tidy | 23 | `make tidy` |
| ShellCheck | 0.11 | `make check-style` |
| mandoc, groff | groff 1.24 | `make check` |
| valgrind, with its headers | 3.28 | instruction counts of the benchmarks |
| podman | 5.7 | `make ci`, `make image`, and `make shell` |

The minimums are the versions in the Fedora 45 image that CI uses, except for podman,
whose minimum is the version on CI's GitHub runners. Newer versions also work, but a
clang-format newer than 23 can format code differently from CI.

`tools/check_tools.sh` checks that each tool is installed and new enough, and exits
with status 1 if one is not:

```sh
tools/check_tools.sh          # the build tools
tools/check_tools.sh all      # every tool in the table
```

The script takes the groups `build`, `test`, `format`, `tidy`, `lint`, `bench`, `image`,
and `all`, and each `make` target checks its group first. `meson setup` reads its
minimums from the same script. It fails on a system other than Linux on x86-64 or
aarch64, and on a compiler or glibc older than its minimum.

## Build and install

```sh
meson setup build
meson compile -C build
meson install -C build
```

Without `--buildtype`, Meson builds with `-O2 -g` (`debugoptimized`). A distribution
build passes `--buildtype=plain` with its own `CFLAGS`, and xstd adds no optimization
flags to them.

`meson install` puts these files under the prefix, where `<libdir>` is the system's
library directory (`lib64` on Fedora):

- `<libdir>/libxstd.so.0.0.0`, with the links `libxstd.so.0.0` (the SONAME) and
  `libxstd.so`
- `<libdir>/libxstd.a`
- `<libdir>/pkgconfig/xstd.pc`
- `include/xstd/*.h`
- `share/man/man7/xstd.7`

## Tests

```sh
meson test -C build
```

`make test` runs the same command. The test programs write TAP version 14, which
`meson test` reads. A test reported as SKIP cannot run on this system, and
`build/meson-logs/testlog.txt` gives the reason.

The probe in `tests/probe/` tests the compile-time format check of fmt. The compiler
must diagnose a wrong argument type, a wrong argument count, `%n`, and an unsupported
pointer type, and must accept correct calls without a diagnostic under
`-std=c11 -pedantic`. The check must leave no code in the object file. Its checker
function must not appear there at any optimization level, or with sanitizers, LTO, or
coverage.

The compile-fail cases and the probe use only the build's compiler, so a GCC build and
a Clang build together test both compilers.

`meson test` also checks the benchmark harness. A body of 16 instructions must cost
exactly 16 instructions per call more than an empty body. It runs the checks in
`tools/check/` on the build's output, and runs each check on a negative control in
`tests/checks/`, where the check must fail. Sanitizer and coverage builds skip the
`needed` and `no_runtime` checks, because their runtimes add libraries and constructors.
The checks need `default_library=both`.

## Make targets

The `Makefile` runs the same Meson commands. `BUILD` and `CC` select the build
directory and the compiler, as in `make BUILD=build-clang CC=clang`.

| Target | Effect |
|---|---|
| `build` | the default: set up the build directory if needed, then compile |
| `test` | run the tests |
| `bench` | run the benchmarks ([bench/README.md](../bench/README.md)) |
| `install` | install the build |
| `check` | check the docs and the manual pages |
| `check-style` | check the formatting of the C, Meson, and shell files |
| `tidy` | run clang-tidy on a Clang build in `$(BUILD)-clang` |
| `format` | format the C sources and the Meson files |
| `check-tools` | check every tool in the requirements table |
| `clean` | remove the build outputs |
| `distclean` | remove every build directory, the Python caches, and the compile database link |
| `ci` | run CI's jobs in its image (`JOB` selects one job, `ARCH` the architecture) |
| `image`, `image-clean` | build or remove the image that CI uses: `xstd-dev`, or `xstd-dev-ARCH` with `ARCH` |
| `shell` | open a shell in that image |

## Using the library

A program gets its compiler and linker flags from pkg-config:

```sh
cc -o prog prog.c $(pkg-config --cflags --libs xstd)
```

Link a program with either the shared library or the static archive, and link the
static archive into only one executable or shared library. Each copy of xstd in a
process has its own process-wide state, such as its hash secret and its violation
handler.

## Options

Meson's own options apply:

| Option | Default | Effect |
|---|---|---|
| `default_library` | `both` | `shared`, `static`, or `both` |
| `buildtype` | `debugoptimized` | `plain`, `debug`, `debugoptimized`, or `release` |
| `prefix` | `/usr/local` | install prefix |
| `werror` | `false` | turn warnings into errors |
| `b_sanitize` | `none` | for example `address,undefined` |
| `b_coverage` | `false` | build for gcov |
| `b_lto` | `false` | link-time optimization |

xstd's own options are in `meson.options`:

| Option | Default | Effect |
|---|---|---|
| `internal_checks` | `false` | build with xstd's internal assertions, for xstd's own tests |
| `usdt` | `true` | build the USDT probes into the library |
| `track` | `auto` | support for ASan, LSan, MSan, TSan, and Valgrind |

No xstd option changes the ABI.

## Development builds

Development and CI builds treat warnings as errors:

```sh
meson setup build -Dwerror=true
```

xstd is compiled as GNU C23 (`c_std=gnu23`, the default), and `meson setup` fails if
`c_std` is set to anything else. Programs that use xstd can be compiled as C11 or
later.

## Sanitizer builds

```sh
meson setup build-asan -Dwerror=true -Db_sanitize=address,undefined
```

With Clang, also pass `-Db_lundef=false`. Clang does not link the sanitizer runtime
into a shared library, so without that option the link fails on undefined sanitizer
symbols:

```sh
CC=clang meson setup build-asan -Dwerror=true -Db_sanitize=address,undefined -Db_lundef=false
```

## Reproducing a CI run

CI runs its jobs through `tools/ci/run.sh`, in the Fedora 45 image that `Containerfile`
defines. `make ci` runs them the same way on the local machine:

```sh
make ci                  # style, test gcc, test clang, sanitize, and bench
make ci JOB='test clang' # one job
make ci ARCH=aarch64     # the jobs in the aarch64 image
make shell               # a shell in the image, with the source tree at /src
```

`ARCH`, either `x86_64` or `aarch64`, selects the image's architecture. The default is
the host's. Another architecture runs under emulation, which needs a static qemu-user
registered with binfmt_misc's `F` flag. Fedora's `qemu-user-static-aarch64` and
`qemu-user-static-x86` packages provide it. `run.sh` first checks that emulation works,
by running `uname -m` in a container of that architecture. Under emulation, only the
test jobs run, and they leave out `xt_death`. qemu writes its own message to the
standard error of a program that a signal kills, and that test checks the standard
error.

A container uses the host's kernel, so a test that needs a newer kernel than the
host's cannot run in it.
