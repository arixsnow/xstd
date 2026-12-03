# xstd - eXtra STanDard

xstd adds interfaces that the C library lacks. It is built on the C library and
replaces none of its functions. Every symbol that it exports begins with `xstd_`. xstd
currently supports Linux on x86-64 and aarch64.

Its interfaces are divided into five layers, each declared in its own header.
`<xstd/xstd.h>` includes all five.

- `<xstd/base.h>`: Error codes, run-time checks that report misuse of the interfaces,
  and the string and string view types that the other layers share.
- `<xstd/mem.h>`: Allocators. Every function in xstd that allocates memory takes an
  allocator as an argument. An allocator can wrap another, for example to trace or check
  its allocations.
- `<xstd/hash.h>`: The rapidhash hash function.
- `<xstd/fmt.h>`: Formatted output with printf-style format strings, and parsing of
  integers and floating-point numbers. These functions ignore the locale. The decimal
  point is always a period, and the `'` flag groups digits with commas. The compiler
  checks each format string against the types of its arguments.
- `<xstd/str.h>`: Operations on strings and string views. Both store their length,
  which the operations use instead of a terminating null byte.

## Requirements

xstd builds and runs on Linux 7.0 or later, on x86-64 or aarch64, with glibc 2.44 or
later. Building it needs GCC 16 or Clang 23, Meson 1.12, Ninja 1.13, and Python 3.15,
or later versions of each. [docs/building.md](docs/building.md) lists every tool and
its minimum version, and `tools/check_tools.sh` checks them.

## Build

```sh
make
make install
```

`make` checks the tools, sets up the `build/` directory with Meson, and compiles.
`make help` lists the other targets. [docs/building.md](docs/building.md) describes the
Meson commands, the build options, sanitizer builds, and how to reproduce a CI run.

## Documentation

The manual pages in `man/` are the reference. After installation, `man 7 xstd` gives
the overview. [docs/contributing.md](docs/contributing.md) describes the source layout
and the code style.

## License

xstd is distributed under the BSD 3-Clause License. See [LICENSE](LICENSE).
