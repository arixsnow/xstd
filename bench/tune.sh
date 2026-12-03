#!/bin/sh
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

# Set up the machine for stable cycle counts, and restore it.
#
# Usage: tune.sh [show]   print the settings
#        tune.sh tune     save the settings, then set the performance
#                         governor, turn turbo off, and lower
#                         kernel.perf_event_paranoid to 2
#        tune.sh reset    restore the saved settings
#
# tune and reset need root and flock(1), and exclude each other.  tune changes
# every setting or none: if a write fails or a signal stops it, it restores the
# values it started from.  The saved settings stay in /run until reset or a
# reboot.  Exit status: 1 if a setting cannot be changed or restored, 2 on a
# usage error.

set -u

CPU=/sys/devices/system/cpu
PARANOID=/proc/sys/kernel/perf_event_paranoid
STATE=/run/xstd_bench_tune
LOCK=/run/lock/xstd_bench_tune

usage()
{
    echo "usage: $0 [show|tune|reset]" >&2
    exit 2
}

need_root()
{
    if [ "$(id -u)" != 0 ]; then
        echo "tune.sh: $1 needs root: sudo $0 $1" >&2
        exit 1
    fi
}

# Hold the lock until the script exits, or exit if another tune.sh holds it.
lock()
{
    if ! command -v flock >/dev/null 2>&1; then
        echo "tune.sh: flock is required" >&2
        exit 1
    fi
    if ! command exec 9>"$LOCK"; then
        echo "tune.sh: cannot open $LOCK" >&2
        exit 1
    fi
    if ! flock -n 9; then
        echo "tune.sh: another tune.sh is running" >&2
        exit 1
    fi
}

# The settings that exist here, in the order they are written.  A policy's boost
# cannot be written while the global boost is 0, so the global one comes first.
files()
{
    for f in "$CPU"/cpufreq/policy*/scaling_governor \
        "$CPU"/intel_pstate/no_turbo "$CPU"/cpufreq/boost \
        "$CPU"/cpufreq/policy*/boost "$PARANOID"; do
        if [ -f "$f" ]; then
            echo "$f"
        fi
    done
}

# The value of setting $1.
value()
{
    if ! cat -- "$1" 2>/dev/null; then
        echo "tune.sh: cannot read $1" >&2
        return 1
    fi
}

# Every setting and its value, one "SETTING VALUE" line each.
snapshot()
{
    for f in $(files); do
        v=$(value "$f") || return 1
        printf '%s %s\n' "$f" "$v"
    done
}

# The value tune gives setting $1, whose value is $2.
tuned_value()
{
    case $1 in
        */scaling_governor) echo performance ;;
        */no_turbo) echo 1 ;;
        */boost) echo 0 ;;
        "$PARANOID") if [ "$2" -gt 2 ]; then echo 2; else echo "$2"; fi ;;
        *) echo "$2" ;;
    esac
}

# Write $3 to setting $1, whose value is $2, unless they are equal.
set_value()
{
    if [ "$2" = "$3" ]; then
        return 0
    fi
    if printf '%s\n' "$3" 2>/dev/null >"$1"; then
        echo "$1: $2 -> $3"
    else
        echo "tune.sh: cannot write $3 to $1" >&2
        return 1
    fi
}

# Write back the "SETTING VALUE" lines read from standard input, in order.
restore()
{
    failed=0
    while read -r f v; do
        case $f in
            "$CPU"/* | "$PARANOID") ;;
            *)
                echo "tune.sh: not a setting: $f" >&2
                failed=1
                continue
                ;;
        esac
        if [ ! -f "$f" ]; then
            echo "tune.sh: $f no longer exists, so it is not restored" >&2
        elif ! cur=$(value "$f") || ! set_value "$f" "$cur" "$v"; then
            failed=1
        fi
    done
    return "$failed"
}

remove()
{
    if ! rm -f -- "$1"; then
        echo "tune.sh: cannot remove $1" >&2
        return 1
    fi
}

# Undo a tune that failed, or that signal $interrupted stopped: restore the
# values it started from, and remove $STATE if this tune created it.  A signal
# then ends the script as it would have without the trap.
rollback()
{
    trap - HUP INT TERM
    remove "$STATE.new"
    if [ -n "$before" ]; then
        echo "tune.sh: restoring the settings" >&2
        if printf '%s\n' "$before" | restore; then
            if [ -n "$created" ]; then
                remove "$STATE"
            fi
        elif [ -n "$created" ]; then
            echo "tune.sh: keeping $STATE, so that reset can try again" >&2
        fi
    fi
    if [ -n "$interrupted" ]; then
        kill -s "$interrupted" "$$"
    fi
    exit 1
}

show()
{
    found=
    for f in $(files); do
        v=$(value "$f") && echo "$f: $v"
        case $f in "$CPU"/*) found=1 ;; esac
    done
    if [ -z "$found" ]; then
        echo "tune.sh: no cpufreq settings here, so the clock is not set"
    fi
    if [ -f "$STATE" ]; then
        echo "tune.sh: saved settings in $STATE"
    fi
}

tune()
{
    need_root tune
    lock
    before=
    created=
    interrupted=
    trap 'interrupted=HUP; rollback' HUP
    trap 'interrupted=INT; rollback' INT
    trap 'interrupted=TERM; rollback' TERM
    if ! before=$(snapshot); then
        before=
        rollback
    fi
    # An earlier tune's $STATE holds the values from before any tune.
    if [ -f "$STATE" ]; then
        echo "tune.sh: keeping the settings saved in $STATE"
    else
        created=1
        if ! (umask 077 && printf '%s\n' "$before" >"$STATE.new") ||
            ! mv -- "$STATE.new" "$STATE"; then
            echo "tune.sh: cannot save the settings in $STATE" >&2
            rollback
        fi
    fi
    found=
    for f in $(files); do
        case $f in "$CPU"/*) found=1 ;; esac
        if ! old=$(value "$f") ||
            ! set_value "$f" "$old" "$(tuned_value "$f" "$old")"; then
            rollback
        fi
    done
    trap - HUP INT TERM
    if [ -z "$found" ]; then
        echo "tune.sh: no cpufreq settings here, so the clock is not set"
    fi
}

reset()
{
    need_root reset
    lock
    if [ ! -f "$STATE" ]; then
        echo "tune.sh: no saved settings in $STATE" >&2
        exit 1
    fi
    if ! restore <"$STATE"; then
        echo "tune.sh: keeping $STATE, so that reset can try again" >&2
        exit 1
    fi
    remove "$STATE" || exit 1
}

[ $# -le 1 ] || usage
case ${1:-show} in
    show) show ;;
    tune) tune ;;
    reset) reset ;;
    *) usage ;;
esac
