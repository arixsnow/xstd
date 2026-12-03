# Contributing

## Source layout

| Path | Contents |
|---|---|
| `include/xstd/` | public headers: one per layer, and `xstd.h`, which includes them all |
| `src/<layer>/` | the library's sources for base, mem, hash, fmt, and str |
| `src/libxstd.sym` | the shared library's export list |
| `tests/` | tests: the harness in `xt.h` and `xt.c`, its own tests in `tests/harness/`, compile-fail cases in `tests/compile_fail/`, the format-check probe in `tests/probe/`, and the checks' negative controls in `tests/checks/` |
| `bench/` | benchmarks: the harness in `xb.h` and `xb.c`, its own benchmarks in `self.c`, the machine setup in `tune.sh`, and how to run and write them in `README.md` |
| `fuzz/` | fuzz targets |
| `man/` | manual pages |
| `docs/` | these guides |
| `tools/gen/` | generators for lookup tables |
| `tools/abi/` | ABI tools |
| `tools/check/` | checks on the build's output and on the docs |
| `tools/check_tools.sh` | the minimum tool versions, and the check against them |
| `tools/ci/` | CI's jobs: `run.sh` builds the image and starts a job in it, and `inside.sh` holds the jobs' commands |
| `.github/workflows/` | the CI workflow |
| `Containerfile` | CI's build environment |
| `Makefile` | targets over Meson |
| `ChangeLog` | every change, newest first |
| `CREDITS` | the sources of the published algorithms that xstd implements |
| `LICENSE` | the BSD 3-Clause License |
| `AUTHORS` | the copyright holders, "The xstd Authors" |

File and directory names separate words with underscores, as in `check_tools.sh`.
Names that a tool expects keep their usual form, such as `.clang-format`.

## Code style

C code follows `.clang-format` and `.clang-tidy`, checked with clang-format 23 and
clang-tidy 23, the versions CI uses. Editors that support EditorConfig read the
indentation rules from `.editorconfig`. The rules below cover what those tools do not
check.

Every local variable is declared at the top of its function, before the first
statement. A `for` statement may declare its counter. A declaration may initialize a
variable with a constant or with the value of another variable, never with the result
of a function call. That result is assigned after the declarations. The build warns
about a declaration that follows a statement, with `-Wdeclaration-after-statement`.

The code is C23 and uses its forms: `nullptr`, `= {}`, `static constexpr` for typed
constants, `typeof`, `alignas`, `static_assert`, `bool` and `true` without
`<stdbool.h>`, and `while (true)` for an endless loop. Attributes use the C23 syntax:
`[[noreturn]]`, `[[maybe_unused]]` (never a cast to `void`), `[[nodiscard]]`,
`[[fallthrough]]`, and the compiler's own attributes as `[[gnu::x]]`, for example
`[[gnu::format(printf, 2, 3)]]`.

Every call that can fail has its result checked, and clang-tidy reports an ignored
result of the C library and POSIX functions listed in `.clang-tidy`. Writes to standard
output are checked once, with `fflush` and `ferror` before the program exits. The
result of `fork()` is tested with a `switch`: `case -1`, then `case 0` for the child,
then `default` for the parent.

Public headers stay within C11, and so do the probe, compile-fail, and header-check
cases that test them. They write attributes as `__attribute__((__x__))` and include
`<stdbool.h>` where they use `bool`.

Comments are `/* */`. The compile-fail and probe cases use `//` only for their pins.

```sh
make format       # reformat
make check-style  # check the formatting, as CI does
make tidy         # run clang-tidy, as CI does
make check        # check the docs and the manual pages, as CI does
```

## Tests

A test program includes `xt.h` and links `xt.c`, which provides `main()`:

```c
#include "xt.h"

XT_TEST(empty_input)
{
    XT_ASSERT(parse("") == 0);
}
```

Tests run in source order, in one process. `XT_ASSERT(expr)` fails the test and
returns from it. `XT_SKIP(reason)` ends the test as skipped, and `xt_todo(reason)` marks
the running test as expected to fail. `XT_REQUIRE(name)` defines a precondition of the
whole program. When its body returns a reason, every test is skipped.
`xt_bail_out(reason)` stops the run.

`XT_ASSERT_DIES(sig, statements)` runs the statements in a child process and fails
unless the child is killed by `sig`. `xt_death_stderr()` returns what the child wrote
to standard error.

The programs in `tests/harness/` test the harness. The output of each must match its
`.tap` file byte for byte. A change to the harness's output updates those files in the
same commit.

A case in `tests/compile_fail/` must fail to compile with `-std=c11` and with
`-std=gnu11`. The comments at its end, called pins, give the first diagnostic that each
compiler must report, in the form `// COMPILER: LINE: SEVERITY: TEXT`:

```c
_Static_assert(0, "compile-fail self-test");

/* The first diagnostic each compiler must report. */
// gcc: 1: error: static assertion failed: "compile-fail self-test"
// clang: 1: error: static assertion failed: compile-fail self-test
```

`LINE` counts from the top of the file, the license header included. A diagnostic
matches a pin when it is reported on that line, with that severity, and its message
contains `TEXT`. A diagnostic reported in another file is pinned as `name.h:LINE`. Pin
the words that identify the diagnostic, without the `[-W...]` option name, which
compilers rename between versions.

A case in `tests/probe/` pins every diagnostic of each compiler in the same form. Its
diagnostics and its pins must match one to one, with none missing and none extra.

## Comments

A comment says what the code does, and why where that is not obvious. It does not
explain how the code works, and it does not record history, milestones, or the reasons
for a past change. The commit message does that.

## Writing the docs

Write the docs and the manual pages in plain technical English. State each rule as it
is now, and give a reason only where a reader would otherwise get the rule wrong or
undo it. Keep sentences short, with one fact each, and use parentheses only where they
carry meaning. Use American spelling and the terms "nonzero", "bit mask", "filename",
"zeros", "64-bit", and "x86-64" (`x86_64` only inside code).

Leave out significance claims, "not X but Y" constructions, "-ing" tails that add a
judgment, recaps, editorial frames such as `it is worth noting`, and filler words such
as `robust` or `leverage`. Use lists only for items that are parallel, and bold
almost never in running text. Write headings in sentence case, and use straight quotes.
Wrap Markdown at 88 columns and manual page source at 75. State each rule and its reason
on their own, without citing other projects, papers, guides, or links as the source of
an idea.

`tools/check/docs_lint.py` checks the rules that a script can check:

```sh
tools/check/docs_lint.py
```

## Change log

Every change adds an entry at the top of `ChangeLog`. Its first line holds the date,
the author's name, and the author's email in angle brackets, two spaces apart. A
tab-indented one-sentence summary follows, then one line per changed file, with the
changed functions in parentheses:

```
	Add the Meson build

	* src/meson.build: New file.  Build libxstd.
	* src/libxstd.sym: New file.  Export xstd_* names only.
```

## License headers

xstd is distributed under the BSD 3-Clause License, in `LICENSE`. Every source file
starts with its SPDX line and copyright notice. In C:

```c
/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */
```

Scripts, Meson files, the `Makefile`, the `Containerfile`, and the CI workflow carry
the same lines as `#` comments, after the `#!` line if there is one. Manual pages carry
them as `.\"` comments. Markdown files, configuration files, and data files carry none.

The year is the year the file is added, and it is not updated when the file changes.
"The xstd Authors" are the people listed in `AUTHORS`, and a first contribution adds
its author there. Contributions are licensed under the same license.

## Credits

A source file that implements a published algorithm names its sources in its header
comment: the paper or write-up, the original implementation, and any implementation
studied.
`CREDITS` lists every such source, in the format given at its top. The code is written
from the algorithm, never translated from another implementation.

## Changing behavior

A change in behavior updates the code and the affected manual pages in the same commit.
