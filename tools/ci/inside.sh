#!/bin/sh
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

# CI's jobs, run in CI's image by tools/ci/run.sh.  The source is /src,
# read-only, and builds go to /tmp/build.
#
# Usage: inside.sh style|sanitize|bench|perf
#        inside.sh test gcc|clang

set -u

SRC=/src
B=/tmp/build
# Tests left out under qemu-user.  xt_death checks the stderr of a child that
# a signal kills, and qemu writes its own message there.
EMULATION_SKIP=xt_death
TEST_ARGS=
if [ -n "${CI_EMULATED:-}" ]; then
    for t in $EMULATION_SKIP; do
        TEST_ARGS="$TEST_ARGS --exclude $t"
    done
fi

usage()
{
    echo "usage: $0 style|sanitize|bench|perf|test gcc|clang" >&2
    exit 2
}

# test_build NAME CC [MESON-OPTION...]
test_build()
{
    name=$1
    cc=$2
    shift 2
    make -C "$SRC" BUILD="$B/$name" CC="$cc" SETUP_ARGS="$*" \
        TEST_ARGS="$TEST_ARGS" test
}

job_style()
{
    make -C "$SRC" BUILD="$B/style" check check-style tidy
}

job_test()
{
    if [ -n "$TEST_ARGS" ]; then
        echo "inside.sh: left out under emulation: $EMULATION_SKIP" >&2
    fi
    test_build "$1" "$1" -Dwerror=true
}

job_sanitize()
{
    test_build asan-gcc gcc -Dwerror=true -Db_sanitize=address,undefined &&
        test_build asan-clang clang -Dwerror=true \
            -Db_sanitize=address,undefined -Db_lundef=false
}

# Fedora's packaging flags, then the benchmarks under callgrind.
job_bench()
{
    flags=$(rpm --eval '%{set_build_flags}') || exit 1
    eval "$flags"
    "$SRC/tools/check_tools.sh" build test bench &&
        meson setup "$B/distro" "$SRC" --buildtype=plain \
            --wrap-mode=nodownload &&
        meson compile -C "$B/distro" &&
        meson test -C "$B/distro" --print-errorlogs &&
        python3 "$SRC/bench/callgrind.py" "$B/distro/bench/bench_self"
}

# build NAME TREE, with the output to stderr.
build()
{
    { meson setup "$B/$1" "$2" && meson compile -C "$B/$1"; } >&2
}

# The base tree is /base.  Only the table goes to stdout.
job_perf()
{
    if [ -f /base/bench/callgrind.py ]; then
        build base /base &&
            python3 /base/bench/callgrind.py --save-baseline "$B/base.json" \
                "$B/base/bench/bench_self" >&2 || return 1
    fi
    build head "$SRC" &&
        python3 "$SRC/bench/callgrind.py" --baseline "$B/base.json" \
            "$B/head/bench/bench_self"
}

mkdir -p "$B" || exit 1
case ${1:-} in
    style) job_style ;;
    sanitize) job_sanitize ;;
    bench) job_bench ;;
    perf) job_perf ;;
    test)
        case ${2:-} in
            gcc | clang) job_test "$2" ;;
            *) usage ;;
        esac ;;
    *) usage ;;
esac
