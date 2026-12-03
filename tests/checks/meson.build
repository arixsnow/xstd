# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

# The build-output checks, each run on libxstd and on its negative control.

if get_option('default_library') != 'both'
    message('the build-output checks need default_library=both')
    subdir_done()
endif

check_dir = meson.project_source_root() / 'tools' / 'check'
expect = files('expect.py')
xstd_shared = libxstd.get_shared_lib()
xstd_static = libxstd.get_static_lib()

# Sanitizer and coverage runtimes add libraries, constructors and handlers.
plain = get_option('b_sanitize') == 'none' and not get_option('b_coverage')
skip = plain ? [] : ['--skip', 'not a plain build']

bad = both_libraries(
    'bad',
    'bad.c',
    soversion: '9',
    c_args: ['-D_GNU_SOURCE'],
    dependencies: cc.find_library('m'),
)
subdir('layering/src')

# name: [arguments on libxstd, arguments on the control, failing points]
checks = {
    'exports': [[xstd_shared], [bad.get_shared_lib()], ['exports']],
    'soname': [
        [xstd_shared, meson.project_version()],
        [bad.get_shared_lib(), meson.project_version()],
        ['SONAME'],
    ],
    'needed': [
        [xstd_shared, skip],
        [bad.get_shared_lib(), skip],
        ['DT_NEEDED'],
    ],
    'no_runtime': [
        [xstd_shared, skip],
        [bad.get_shared_lib(), skip],
        ['init and fini arrays', 'exit and fork handlers'],
    ],
    'nodelete_tls': [
        [xstd_shared],
        [bad.get_shared_lib()],
        ['NODELETE', 'static TLS'],
    ],
    'no_dladdr': [[xstd_static], [bad.get_static_lib()], ['dladdr']],
    'layering': [
        [
            xstd_static,
            meson.project_source_root() / 'include',
            meson.project_source_root() / 'src',
        ],
        [
            layering_bad,
            meson.current_source_dir() / 'layering' / 'include',
            meson.current_source_dir() / 'layering' / 'src',
        ],
        ['symbols', 'public headers', 'sources'],
    ],
    'credits': [
        [meson.project_source_root()],
        [meson.current_source_dir() / 'credits'],
        [
            'CREDITS format',
            'listed files exist',
            'credits in files are listed',
            'listed sources are credited',
        ],
    ],
}

foreach name, c : checks
    script = check_dir / name + '.py'
    test(name, python, args: [script, c[0]], protocol: 'tap', suite: 'checks')
    fail = []
    foreach point : c[2]
        fail += ['--fail', point]
    endforeach
    test(
        name + '_control',
        python,
        args: [expect, fail, '--', script, c[1]],
        protocol: 'tap',
        suite: 'checks',
    )
endforeach

headers_fail = []
foreach h : ['needs_include.h', 'no_guard.h', 'pedantic.h', 'unused.h']
    foreach std : ['c11', 'gnu11']
        headers_fail += ['--fail', 'xstd/' + h + ' -std=' + std]
    endforeach
endforeach
test(
    'headers',
    python,
    args: [
        check_dir / 'headers.py',
        meson.project_source_root() / 'include',
        '--',
        cc.cmd_array(),
    ],
    protocol: 'tap',
    suite: 'checks',
)
test(
    'headers_control',
    python,
    args: [
        expect,
        headers_fail,
        '--',
        check_dir / 'headers.py',
        meson.current_source_dir() / 'headers',
        '--',
        cc.cmd_array(),
    ],
    protocol: 'tap',
    suite: 'checks',
)
