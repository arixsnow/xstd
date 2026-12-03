#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

"""Check the docs against docs/contributing.md, and the width of their lines.

Usage: docs_lint.py [--root DIR] [FILE ...]

The Markdown files and man pages get every rule.  AUTHORS, CREDITS, and
ChangeLog get the width rule only.  DIR is the repository root by default.
Code is not checked.  Any URL in the
prose is reported.  Each problem is printed as FILE:LINE: RULE: TEXT, and the
exit status is 1 if there is any.
"""
import functools
import os
import re
import sys

BRITISH = [
    r'(?:initial|final|serial|deserial|normal|optim|recogn|organ|real|util|'
    r'minim|maxim|special|custom|summar|priorit|synchron|categor|character|'
    r'author|standard|parallel|random|sanit|token|vector|virtual|local|'
    r'global|capital|general|memor|visual|stabil|central|canonical|emphas)'
    r'is(?:e|es|ed|ing|ation|ations|er|ers)',
    r'analys(?:e|ed|ing|er|ers)',
    r'(?:behavi|col|hon|fav|flav|lab|neighb|arm|harb|rum|vap)our'
    r'(?:s|ed|ing|al|ally|ite|ites|able)?',
    r'(?:cent|fib|lit|calib|lust)re[sd]?',
    r'(?:licen|defen|offen|preten)ce[sd]?',
    r'(?:catalogue|analogue)s?',
    r'(?:cancell(?:ed|ing|able)|label{2}(?:ed|ing)|model{2}(?:ed|ing)|'
    r'signal{2}(?:ed|ing)|travel{2}(?:ed|ing)|level{2}(?:ed|ing)|'
    r'marshal{2}(?:ed|ing))',
    r'(?:towards|backwards|upwards|downwards|whilst|amongst|grey|artefacts?|'
    r'judgement|learnt|spelt|programmes?|fulfil|fulfils)',
]
TERMS = {
    r'non-zero': 'nonzero',
    r'bitmasks?': 'bit mask',
    r'file names?': 'filename',
    r'lower[ -]case': 'lowercase',
    r'upper[ -]case': 'uppercase',
    r'zeroes': 'zeros',
    r'\d+bit': 'N-bit',
    r'manpages?': 'man page',
    r'x86_64': 'x86-64 (x86_64 only inside code)',
}
FILLER = [
    'delve', 'delves', 'showcase', 'showcases', 'leverage', 'leverages',
    'leveraging', 'utilize', 'utilizes', 'utilization', 'facilitate',
    'facilitates', 'foster', 'garner', 'embark', 'elevate', 'commence',
    'streamline', 'bolster', 'pivotal', 'crucial', 'vital', 'noteworthy',
    'intricate', 'multifaceted', 'seamless', 'seamlessly', 'robust',
    'robustly', 'vibrant', 'renowned', 'transformative', 'innovative',
    'cutting-edge', 'tapestry', 'landscape', 'realm', 'beacon', 'testament',
    'cornerstone', 'synergy', 'paradigm', 'comprehensive', 'enhance',
    'enhances', 'notable', 'notably', 'interestingly', 'importantly',
    'crucially', 'journey', 'in conclusion', 'in summary', 'to sum up',
    'it is important to note', "it's important to note", 'worth noting',
    'worth mentioning', 'it is worth',
]
CRUTCHES = (r'^(?:Moreover|Furthermore|Additionally|In addition|Overall|'
            r'Ultimately),')
PROJECTS = ('systemd|musl|jemalloc|tcmalloc|mimalloc|snmalloc|zig|rust|go|'
            'chromium|scudo|openbsd|freebsd|netbsd|debian|fedora|abseil|'
            'folly|boost|fmtlib|python')
REFERENCE = re.compile(
    r'https?://|\b(?:inspired by|model(?:l)?ed (?:on|after)|precedents?|'
    r'borrowed from|taken from|we took|debian policy|'
    r'as (?:in )?(?:' + PROJECTS + r")(?:'s)?(?: \w+)? "
    r'(?:does|do|did|has|uses)|'
    r'like (?:' + PROJECTS + r")(?:'s)?)\b", re.I)
# The widest line of each kind of file, with a tab as 8 columns.  Markdown
# tables and code blocks are not counted.
WIDTH = {'md': 88, 'man': 75, 'text': 79}
TEXT_FILES = ('AUTHORS', 'CREDITS', 'ChangeLog')
RULES = [
    ('british', re.compile(r'\b(?:' + '|'.join(BRITISH) + r')\b', re.I),
     'American spelling'),
    ('date', re.compile(r'\b20\d\d-\d\d-\d\d\b'), 'date in prose'),
    ('private',
     re.compile(r'/(?:home|Users)/\w|[\w.+-]+@[\w-]+\.[a-z]{2,}', re.I),
     'local path or email address'),
    ('filler',
     re.compile(r'\b(?:' + '|'.join(re.escape(w) for w in FILLER) + r')\b',
                re.I),
     'filler word'),
    ('parallelism',
     re.compile(r"\b(?:not|isn't|aren't) (?:just|only|merely)\b.{0,80}\bbut\b",
                re.I),
     'negative parallelism'),
    ('history', re.compile(
        r'\b(?:amended|amendments?|clarifications?|refinements?|previously|'
        r'formerly|originally|superseded|in an earlier version|'
        r'(?:was|were|has been|have been) '
        r'(?:changed|dropped|removed|replaced|renamed|added))\b', re.I),
     'trace of a change (state the rule as it is)'),
    ('scaffolding',
     re.compile(r'\bin this (?:section|document|file|page),? '
                r'(?:we|you) will\b', re.I),
     'preview sentence'),
    ('quotes', re.compile('[\u2018\u2019\u201c\u201d]'),
     'curly quote (use straight quotes)'),
    ('unicode', re.compile('[\u00a0\u200b-\u200f\u2060\ufeff\ue000-\uf8ff]'),
     'invisible or private-use character'),
]


@functools.cache
def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


def repo_root():
    here = os.path.dirname(os.path.abspath(__file__))
    return os.path.normpath(os.path.join(here, '..', '..'))


def files(root):
    for d, dirs, names in os.walk(root):
        rel = os.path.relpath(d, root)
        dirs[:] = sorted(x for x in dirs
                         if not x.startswith(('.', 'build', 'subprojects'))
                         and x != '__pycache__')
        for n in sorted(names):
            if n.endswith('.md') or (rel == 'man' and re.search(r'\.\d$', n)):
                yield os.path.join(d, n)


def prose_lines(path):
    """(line number, text) with code and relative link targets blanked."""
    man = not path.endswith('.md')
    fence = False
    for n, ln in enumerate(read(path).split('\n'), 1):
        if man:
            if ln.startswith(('.TH', '.\\"', '.EX', '.EE')):
                continue
            ln = re.sub(r'^\.[A-Za-z]+\s*', '', ln)
            ln = re.sub(r'\\f[BIRP]|\\~|\\-', ' ', ln)
        else:
            if ln.lstrip().startswith('```'):
                fence = not fence
                continue
            if fence:
                continue
            ln = re.sub(r'`[^`]*`', ' ', ln)
            ln = re.sub(r'\]\((?!https?:)[^)]*\)', ']', ln)
            ln = re.sub(r'<a id="[^"]*"></a>', ' ', ln)
        yield n, ln


def slug(heading):
    s = re.sub(r'`|\*|_(?=\w)|(?<=\w)_', '', heading.strip().lower())
    s = re.sub(r'[^\w\- ]', '', s)
    return s.replace(' ', '-')


@functools.cache
def anchors(path):
    t = read(path)
    t = re.sub(r'```.*?```', '', t, flags=re.S)
    a = set(re.findall(r'<a id="([^"]+)"></a>', t))
    seen = {}
    for h in re.findall(r'(?m)^#{1,6}\s+(.*?)\s*#*$', t):
        s = slug(h)
        k = seen.get(s, 0)
        seen[s] = k + 1
        a.add(s if k == 0 else f'{s}-{k}')
    return a


def check_links(path, root):
    out = []
    t = read(path)
    t = re.sub(r'```.*?```', lambda m: '\n' * m.group(0).count('\n'), t,
               flags=re.S)
    for n, ln in enumerate(t.split('\n'), 1):
        for m in re.finditer(r'\]\(([^)\s]+)\)', re.sub(r'`[^`]*`', '', ln)):
            link = m.group(1)
            if re.match(r'[a-z]+:', link):
                continue
            f, _, frag = link.partition('#')
            dest = path
            if f:
                dest = os.path.normpath(os.path.join(os.path.dirname(path), f))
            if not dest.startswith(root + os.sep) and dest != root:
                out.append((n, 'link', f'{link} leaves the repository'))
            elif not os.path.exists(dest):
                out.append((n, 'link', f'{link}: no such file'))
            elif frag and dest.endswith('.md') and frag not in anchors(dest):
                out.append((n, 'link', f'{link}: no such anchor'))
    return out


def check_length(path, kind):
    out = []
    fence = False
    for n, ln in enumerate(read(path).split('\n'), 1):
        if kind == 'md':
            if ln.lstrip().startswith('```'):
                fence = not fence
                continue
            if fence or ln.lstrip().startswith('|'):
                continue
        width = len(ln.expandtabs(8))
        if width > WIDTH[kind]:
            out.append((n, 'length',
                        f'{width} columns (at most {WIDTH[kind]})'))
    return out


def lint(path, root):
    if os.path.basename(path) in TEXT_FILES:
        return check_length(path, 'text')
    out = []
    for n, ln in prose_lines(path):
        if '\u2014' in ln:
            out.append((n, 'em-dash',
                        'em dash (use a comma, a colon, or parentheses)'))
        for name, rx, what in RULES:
            for m in rx.finditer(ln):
                out.append((n, name, f'{what}: "{m.group(0)}"'))
        for m in REFERENCE.finditer(ln):
            out.append((n, 'reference',
                        f'reference to a source: "{m.group(0)}"'))
        for m in re.finditer(r'(?:^|(?<=[.:] ))' + CRUTCHES[1:],
                             ln.lstrip(' ->*0123456789.')):
            out.append((n, 'crutch', f'transition crutch: "{m.group(0)}"'))
        for rx, want in TERMS.items():
            for m in re.finditer(r'\b' + rx + r'\b', ln, re.I):
                out.append((n, 'term', f'"{m.group(0)}": use {want}'))
    if path.endswith('.md'):
        out += check_headings(path)
        out += check_links(path, root)
        out += check_length(path, 'md')
    else:
        out += check_length(path, 'man')
    return out


def check_headings(path):
    """Sentence case, and no skipped levels."""
    out = []
    last = 0
    fence = False
    for n, ln in enumerate(read(path).split('\n'), 1):
        if ln.lstrip().startswith('```'):
            fence = not fence
        m = None if fence else re.match(r'(#{1,6})\s+(.*?)\s*#*$', ln)
        if not m:
            continue
        level = len(m.group(1))
        if last and level > last + 1:
            out.append((n, 'heading', f'level {level} after level {last}'))
        last = level
        words = [w for w in re.sub(r'`[^`]*`', ' ', m.group(2)).split()[1:]
                 if re.match(r'[A-Za-z]{4,}$', w) and not w.isupper()]
        if len(words) >= 2 and all(w[0].isupper() for w in words):
            out.append((n, 'heading',
                        f'title case: "{m.group(2)}" (use sentence case)'))
    return out


def main(argv):
    args = argv[1:]
    root = repo_root()
    if args[:1] == ['--root']:
        root = os.path.abspath(args[1])
        args = args[2:]
    bad = 0
    paths = [os.path.abspath(a) for a in args]
    if not paths:
        paths = list(files(root))
        paths += [os.path.join(root, f) for f in TEXT_FILES]
    for p in paths:
        for n, rule, msg in sorted(lint(p, root)):
            print(f'{os.path.relpath(p, root)}:{n}: {rule}: {msg}')
            bad += 1
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
