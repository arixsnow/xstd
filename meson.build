# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

project(
    'xstd',
    'c',
    version: '0.0.0',
    license: 'BSD-3-Clause',
    license_files: 'LICENSE',
    meson_version: '>= 1.12',
    default_options: [
        'buildtype=debugoptimized',
        'c_std=gnu23',
        'default_library=both',
        'warning_level=2',
    ],
)

cc = meson.get_compiler('c')

# Every target and every configure check takes its standard from c_std.
if get_option('c_std') != 'gnu23'
    error('xstd builds as GNU C23: remove -Dc_std=' + get_option('c_std'))
endif

# tools/check_tools.sh holds every minimum version.  meson_version above must
# be a literal, and this check keeps it in step.
check_tools = find_program('tools/check_tools.sh')
minimum = {}
foreach tool : ['meson', 'gcc', 'clang', 'glibc']
    minimum += {
        tool: run_command(check_tools, '--min', tool, check: true).stdout().strip(),
    }
endforeach

if not meson.version().version_compare('>= ' + minimum['meson'])
    error('xstd needs Meson', minimum['meson'], 'or newer, not', meson.version())
endif

if host_machine.system() != 'linux'
    error('xstd supports Linux only, not ' + host_machine.system())
endif

if host_machine.cpu_family() not in ['x86_64', 'aarch64']
    error(
        'xstd supports x86-64 and aarch64 only, not ' + host_machine.cpu_family(),
    )
endif

if cc.get_id() not in ['gcc', 'clang']
    error('xstd needs GCC or Clang, not ' + cc.get_id())
endif
if not cc.version().version_compare('>= ' + minimum[cc.get_id()])
    error(
        'xstd needs GCC @0@ or newer, or Clang @1@ or newer, not'.format(
            minimum['gcc'],
            minimum['clang'],
        ),
        cc.get_id(),
        cc.version(),
    )
endif

glibc = minimum['glibc'].split('.')
if not cc.compiles(
    '''
    #include <features.h>
    #ifndef __GLIBC_PREREQ
    #error "the C library is not glibc"
    #elif !__GLIBC_PREREQ(@0@, @1@)
    #error "glibc is older than @0@.@1@"
    #endif
    '''.format(
        glibc[0],
        glibc[1],
    ),
    name: 'glibc is ' + minimum['glibc'] + ' or newer',
)
    error('xstd needs glibc', minimum['glibc'], 'or newer')
endif

warning_flags = [
    '-Wshadow',
    '-Wconversion',
    '-Wsign-conversion',
    '-Wdouble-promotion',
    '-Wformat=2',
    '-Wformat-signedness',
    '-Wundef',
    '-Wstrict-prototypes',
    '-Wold-style-definition',
    '-Wmissing-prototypes',
    '-Wmissing-variable-declarations',
    '-Wredundant-decls',
    '-Wnested-externs',
    '-Wvla',
    '-Wdeclaration-after-statement',
    '-Walloca',
    '-Wcast-qual',
    '-Wpointer-arith',
    '-Wwrite-strings',
    '-Wnull-dereference',
    '-Winit-self',
    '-Wimplicit-fallthrough',
    '-Wjump-misses-init',
    '-Wdate-time',
    '-Wmissing-include-dirs',
    # GCC only
    '-Wduplicated-cond',
    '-Wduplicated-branches',
    '-Wlogical-op',
    '-Wtrampolines',
    # Clang only
    '-Wcomma',
    '-Wassign-enum',
]
add_project_arguments(
    cc.get_supported_arguments(warning_flags),
    language: 'c',
)

subdir('include')
subdir('src')
subdir('man')
subdir('tests')
subdir('bench')

pkgconfig = import('pkgconfig')
pkgconfig.generate(
    libxstd,
    name: 'xstd',
    description: 'C library that extends glibc: allocators, formatting, strings and hashing',
)
