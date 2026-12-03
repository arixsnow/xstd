#!/bin/sh
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

# Check that the build tools are present and new enough.
#
# Usage: check_tools.sh [GROUP...]   build (default), test, format, tidy,
#                                    lint, bench, image, all
#        check_tools.sh --min TOOL   print the minimum version of TOOL
#
# The minimums are the versions in CI's Fedora 45 image.  The podman minimum is
# the version on CI's GitHub runners.  $CC, $MESON and $PODMAN select those
# tools.  Exit status: 1 if a tool is missing or too old, 2 on a usage error.

export LC_ALL=C

min_version()
{
    case $1 in
        gcc) echo 16 ;;
        clang) echo 23 ;;
        glibc) echo 2.44 ;;
        linux) echo 7.0 ;;
        meson) echo 1.12 ;;
        ninja) echo 1.13 ;;
        python3) echo 3.15 ;;
        binutils) echo 2.47 ;;
        make) echo 4.4 ;;
        clang-format) echo 23 ;;
        clang-tidy) echo 23 ;;
        podman) echo 5.7 ;;
        valgrind | valgrind.h) echo 3.28 ;;
        shellcheck) echo 0.11 ;;
        groff) echo 1.24 ;;
        *) return 1 ;;
    esac
}

group_tools()
{
    case $1 in
        build) echo cc meson ninja python3 readelf nm make glibc ;;
        test) echo linux ;;
        format) echo clang-format meson ;;
        tidy) echo clang-tidy ;;
        lint) echo shellcheck mandoc groff ;;
        bench) echo valgrind valgrind.h ;;
        image) echo podman ;;
        all) echo cc meson ninja python3 readelf nm make glibc linux \
            clang-format clang-tidy shellcheck mandoc groff valgrind \
            valgrind.h podman ;;
        *) return 1 ;;
    esac
}

# The first dotted number in the input.
first_version()
{
    sed -n 's/^[^0-9]*\([0-9][0-9]*\(\.[0-9][0-9]*\)*\).*/\1/p' | head -n 1
}

# True if version $1 >= $2, compared on the fields of $2.
at_least()
{
    awk -v have="$1" -v want="$2" 'BEGIN {
        nh = split(have, h, ".")
        nw = split(want, w, ".")
        for (i = 1; i <= nw; i++) {
            x = i <= nh ? h[i] + 0 : 0
            if (x != w[i] + 0)
                exit x > w[i] + 0 ? 0 : 1
        }
        exit 0
    }'
}

failed=0
seen=' '

report()
{
    printf '%-14s %-15s %-9s %s\n' "$1" "$2" "$3" "$4"
}

check()
{
    tool=$1
    case $seen in *" $tool "*) return ;; esac
    seen="$seen$tool "

    case $tool in
        cc)
            cmd=${CC:-cc}
            # $CC may carry flags, as in make.  Look up its first word only.
            if ! command -v "${cmd%% *}" >/dev/null 2>&1; then
                report "$cmd" - - missing
                failed=1
                return
            fi
            # shellcheck disable=SC2086
            case $($cmd --version 2>/dev/null | head -n 1) in
                *clang*)
                    key=clang
                    # shellcheck disable=SC2086
                    have=$($cmd -dumpversion 2>/dev/null | first_version)
                    ;;
                *)
                    key=gcc
                    # shellcheck disable=SC2086
                    have=$($cmd -dumpfullversion 2>/dev/null | first_version)
                    ;;
            esac
            tool="$cmd ($key)"
            ;;
        glibc)
            key=glibc
            have=$(getconf GNU_LIBC_VERSION 2>/dev/null | first_version)
            ;;
        linux)
            key=linux
            have=$(uname -r | first_version)
            ;;
        valgrind.h)
            key=valgrind.h
            have=$(printf '#include <valgrind/valgrind.h>\n' \
                | ${CC:-cc} -dM -E -x c - 2>/dev/null \
                | awk '$2 == "__VALGRIND_MAJOR__" { major = $3 }
                    $2 == "__VALGRIND_MINOR__" { minor = $3 }
                    END { if (major != "") print major "." minor }')
            if [ -z "$have" ]; then
                report "$tool" - ">= $(min_version "$key")" missing
                failed=1
                return
            fi
            ;;
        mandoc)
            # mandoc has no version option.
            if command -v mandoc >/dev/null 2>&1; then
                report mandoc present - ok
            else
                report mandoc - - missing
                failed=1
            fi
            return
            ;;
        readelf | nm)
            key=binutils
            if ! command -v "$tool" >/dev/null 2>&1; then
                report "$tool" - ">= $(min_version "$key")" missing
                failed=1
                return
            fi
            have=$("$tool" --version 2>/dev/null | first_version)
            ;;
        *)
            key=$tool
            case $tool in
                meson) cmd=${MESON:-meson} ;;
                podman) cmd=${PODMAN:-podman} ;;
                *) cmd=$tool ;;
            esac
            if ! command -v "$cmd" >/dev/null 2>&1; then
                report "$cmd" - ">= $(min_version "$key")" missing
                failed=1
                return
            fi
            have=$("$cmd" --version 2>/dev/null | first_version)
            ;;
    esac

    min=$(min_version "$key")
    if [ -z "$have" ]; then
        report "$tool" unknown ">= $min" "no version found"
        failed=1
    elif ! at_least "$have" "$min"; then
        report "$tool" "$have" ">= $min" old
        failed=1
    elif [ "$key" = clang-format ] && ! at_least "$min" "${have%%.*}"; then
        # Its output differs between major versions.
        report "$tool" "$have" ">= $min" "ok, but newer than CI's $min"
    else
        report "$tool" "$have" ">= $min" ok
    fi
}

if [ "${1-}" = --min ]; then
    if [ $# -ne 2 ] || ! min_version "$2"; then
        echo "usage: $0 --min TOOL" >&2
        exit 2
    fi
    exit 0
fi

[ $# -eq 0 ] && set -- build
for group in "$@"; do
    if ! group_tools "$group" >/dev/null; then
        echo "check_tools.sh: unknown group '$group'" >&2
        exit 2
    fi
done
for group in "$@"; do
    for tool in $(group_tools "$group"); do
        check "$tool"
    done
done

if [ "$failed" -ne 0 ]; then
    echo 'Install or update the tools marked above (see docs/building.md).' >&2
fi
exit "$failed"
