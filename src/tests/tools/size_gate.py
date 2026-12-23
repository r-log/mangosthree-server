#!/usr/bin/env python3
r"""size_gate.py [--root <repo root>] [--rows <file>] --check | --generate | --measure | --self-test: the size of the hot
headers and of the largest sources only goes down.

The rows live in src/tests/size_gate.txt, one per line, `<kind> <path> <value>`, paths from the repository root, `#`
lines and blank lines ignored. Four kinds:

  lines    the number of lines of the file: the number of newline characters in it, as `wc -l` counts them.
  inline   the inline lines of a header: for every function body in the file, the number of newline characters from its
           `{` to the `}` that closes it, summed; a body inside another body is counted once, with the outer one. A body
           is a `{` that follows a `)` with nothing but white space, `const`, `volatile`, `final`, `override`,
           `noexcept(...)`, `&`, `&&`, `try` or a trailing `-> type` between them. Comments and string and character
           literals are blanked first, so a brace in them does not count. The brace of a class, struct, enum or
           namespace, or of an initialiser list, does not follow a `)` and is not a body; the body of a lambda with a
           parameter list is.
  comment  the comment lines of the file: lines that hold a comment (`//`, `///`, `/* ... */`, any line of a block
           comment that has a character in it) and no code. A line with code and a trailing comment is code. A blank
           line inside a block comment is not counted.
  source   the lines of a source file: only a non-legacy .cpp file over 3,000 lines is listed here, and every such file
           must be. A file under src/scripts/legacy/ is never listed and never required.

--check measures every row and fails when a measure is outside its row, in either direction: above the row the file
grew (cut it, or move the code and keep the row); below the row it shrank, and the message says `lower the row to N`, so
a measure and its row move together in the commit that cuts it. The `inline` and `comment` rows are exact.

The `lines` and `source` rows have a band, so that a one-line fix in a listed file does not fail the gate and two
branches that each touch a listed file do not both have to edit the same row. The band of a row is
slack = max(SLACK_MIN, row * SLACK_PERCENT // 100) lines (20 lines, or 1% of the row rounded down when that is more:
44 for Unit.h at 4,447, 20 for a row under 2,000). A measure from row - slack to row + slack passes; above row + slack
fails with `cut it`, below row - slack fails with `lower the row to N`. A source over 3,000 lines with no `source` row
fails only above 3,000 + its slack (3,030); a listed source asks for its row to be removed only at or under 3,000 - its
slack. What the band lets through: a file may grow by up to its slack past its row, or shrink by as much, with the row
unchanged; a ratchet that is walked down in steps smaller than the slack moves the row only every slack lines; and the
slack never accumulates, because the row stays where --generate put it and the band is measured from the row. --generate
and --measure write and print the exact measure, so a cut that lowers the row sets it to the true number again.
It also fails for a source over the limit that has no `source` row, a row whose file is missing, a row that is malformed (a kind that is not one of the four, a field that is
missing or extra, a value that is not a positive whole number (an `inline` row may be 0), a `source` row for a file that is not a non-legacy
.cpp), a duplicate (kind, path), a rows file that is missing or holds no row, and a tree with no .cpp file under src/. Exit 0
when none of them holds, 1 otherwise, 2 on a usage error. The rows are printed sorted, so a run prints the same lines on
every platform.

--generate rewrites the rows file: every row it already holds (files that still exist, remeasured), the built-in hot
header rows below, and a `source` row for every source over 3,000 lines. --measure prints the rows --generate would write
and writes nothing.

Built-in hot rows (the sizes that are cut; each is required: --check fails when the file exists and its row was deleted): lines of Unit.h, Player.h, SpellMgr.h, Spell.h, StagedCasterScenario.h,
SpellScenario.h, ObjectMgr.h, SharedDefines.h and DBCStructure.h; inline of the same nine; comment of SpellScriptHooks.h
and of every header found under src/game/spells/hooks/, so a new hook header needs its row.
A built-in row whose file has moved is left out; the unit that moves a file edits the path in the rows file.

Not caught: a body whose `)` is more than 160 characters from its `{`, a digit separator (`1'000`) that opens a character
literal for the blanking, a raw string literal, a function-like macro whose body holds a brace, a header that is not
listed, and any growth that stays under the row of a file that is not listed.
"""
#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# MaNGOS is a full featured server for World of Warcraft, supporting
# the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
#
# Copyright (C) 2005-2026 MaNGOS <https://www.getmangos.eu>
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program. If not, see <https://www.gnu.org/licenses/>.
#
# World of Warcraft, and all World of Warcraft or Warcraft art, images,
# and lore are copyrighted by Blizzard Entertainment, Inc.
#

import argparse
import os
import re
import shutil
import sys
import tempfile

sys.dont_write_bytecode = True

ROWS_REL = 'src/tests/size_gate.txt'
LEGACY_PREFIX = 'src/scripts/legacy/'
SOURCE_LIMIT = 3000
SLACK_MIN = 20
SLACK_PERCENT = 1
KINDS = ('lines', 'inline', 'comment', 'source')
ROWS_HEADER = '''\
# size_gate.txt: src/tests/tools/size_gate.py. A measure only goes down, and its row goes down with it.
# kind path value: lines (newline count), inline (lines inside function bodies), comment (comment-only lines),
# source (lines of a non-legacy .cpp over 3,000 lines; every such file is listed).
# lines and source rows have a band of max(20, 1% of the row, rounded down) lines either way: a file inside the band
# passes, above it grew (cut it), below it shrank (lower the row). The band lets a one-line fix and parallel branches
# through; inline and comment rows are exact. --generate writes exact values.
# After a cut or a move: python src/tests/tools/size_gate.py --generate
'''

HOT_HEADERS = ('src/game/entities/unit/Unit.h', 'src/game/entities/player/Player.h', 'src/game/spells/data/SpellMgr.h',
               'src/game/spells/pipeline/Spell.h', 'src/game/Harness/StagedCasterScenario.h',
               'src/game/Harness/SpellScenario.h', 'src/game/data/world/ObjectMgr.h',
               'src/game/data/dbc/SharedDefines.h', 'src/game/data/dbc/DBCStructure.h')
HOT_COMMENT = ('src/game/spells/SpellScriptHooks.h',)
HOOKS_DIR = 'src/game/spells/hooks'

STRIP_RX = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
QUALIFIERS_RX = re.compile(r'(?:\s|const\b|volatile\b|final\b|override\b|noexcept(?:\([^)]*\))?|&&?|try\b|->[^{;]*)*')
BRACE_RX = re.compile(r'[{}]')
MARK = '\x01'


def read(path):
    with open(path, 'rb') as fh:
        return fh.read()


def line_count(data):
    return data.count(b'\n')


def blank(text):
    """Comments and string and character literals blanked, every newline kept."""
    def sub(m):
        s = m.group(0)
        if s[0] in '"\'':
            return s[0] + ' ' * (len(s) - 2) + s[0] if len(s) >= 2 else s
        return re.sub(r'[^\n]', ' ', s)
    return STRIP_RX.sub(sub, text)


def body_end(text, i):
    """The index just past the brace that closes the one at text[i]."""
    depth = 0
    for m in BRACE_RX.finditer(text, i):
        depth += 1 if m.group(0) == '{' else -1
        if depth == 0:
            return m.end()
    return len(text)


def inline_lines(text):
    t = blank(text)
    total = 0
    i = 0
    n = len(t)
    while i < n:
        p = t.find(')', i)
        if p < 0:
            break
        m = QUALIFIERS_RX.match(t, p + 1, min(n, p + 160))
        j = m.end()
        if j < n and t[j] == '{':
            close = body_end(t, j)
            total += t.count('\n', j, close)
            i = close
        else:
            i = p + 1
    return total


def comment_lines(text):
    def sub(m):
        s = m.group(0)
        if s[0] in '"\'':
            return s
        return re.sub(r'[^\n]', MARK, s)
    count = 0
    for line in STRIP_RX.sub(sub, text).split('\n'):
        if MARK in line and not line.replace(MARK, '').strip():
            count += 1
    return count


def measure(kind, data):
    """The value of a row's kind for the bytes of a file."""
    if kind in ('lines', 'source'):
        return line_count(data)
    text = data.decode('utf-8', 'replace')
    return inline_lines(text) if kind == 'inline' else comment_lines(text)


def is_source_path(rel):
    return rel.endswith('.cpp') and rel.startswith('src/') and not rel.startswith(LEGACY_PREFIX)


def big_sources(root):
    """{rel: lines} of the non-legacy .cpp files under src/ over the limit, and how many .cpp files were read."""
    big = {}
    seen = 0
    for base, dirs, files in os.walk(os.path.join(root, 'src')):
        dirs[:] = sorted(d for d in dirs if not d.startswith('.'))
        for name in sorted(files):
            if not name.endswith('.cpp'):
                continue
            seen += 1
            path = os.path.join(base, name)
            rel = os.path.relpath(path, root).replace(os.sep, '/')
            if not is_source_path(rel):
                continue
            n = line_count(read(path))
            if n > SOURCE_LIMIT:
                big[rel] = n
    return big, seen


def slack(row):
    """The band of a `lines` or `source` row: lines either side of the row that still pass."""
    return max(SLACK_MIN, row * SLACK_PERCENT // 100)


def banded(kind):
    return kind in ('lines', 'source')


def required(root):
    """{(kind, rel)} of the built-in hot rows; the hook headers are read from the tree."""
    keys = set()
    for rel in HOT_HEADERS:
        keys.add(('lines', rel))
        keys.add(('inline', rel))
    for rel in HOT_COMMENT:
        keys.add(('comment', rel))
    hooks = os.path.join(root, *HOOKS_DIR.split('/'))
    if os.path.isdir(hooks):
        keys.update(('comment', '%s/%s' % (HOOKS_DIR, name)) for name in os.listdir(hooks) if name.endswith('.h'))
    return keys


def parse_rows(path):
    """([(line number, kind, rel, value)], [problem]) of the rows file."""
    rows = []
    problems = []
    seen = set()
    with open(path, 'rb') as fh:
        text = fh.read().decode('utf-8', 'replace')
    for no, raw in enumerate(text.split('\n'), 1):
        line = raw.strip()
        if not line or line.startswith('#'):
            continue
        parts = line.split()
        where = '%s:%d' % (ROWS_REL, no)
        if len(parts) != 3:
            problems.append('%s: malformed row, expected `<kind> <path> <value>`: %s' % (where, line))
            continue
        kind, rel, value = parts
        if kind not in KINDS:
            problems.append('%s: unknown kind %s (one of %s)' % (where, kind, ', '.join(KINDS)))
            continue
        if not value.isdigit() or (int(value) == 0 and kind != 'inline'):
            problems.append('%s: the value of %s %s is not a positive whole number: %s' % (where, kind, rel, value))
            continue
        if rel.startswith('/') or '\\' in rel or '..' in rel.split('/'):
            problems.append('%s: the path must be relative to the repository root, with forward slashes: %s' % (
                where, rel))
            continue
        if kind == 'source' and not is_source_path(rel):
            problems.append('%s: a source row names a non-legacy .cpp file under src/, not %s' % (where, rel))
            continue
        if (kind, rel) in seen:
            problems.append('%s: duplicate row %s %s' % (where, kind, rel))
            continue
        seen.add((kind, rel))
        rows.append((no, kind, rel, int(value)))
    return rows, problems


def check(root, rows_path, out=print):
    if not os.path.isfile(rows_path):
        out('size_gate: no rows file at %s' % rows_path)
        return 1
    rows, bad = parse_rows(rows_path)
    if not rows and not bad:
        bad.append('%s: no rows: a gate that reads nothing passes nothing' % ROWS_REL)
    big, seen = big_sources(root)
    if not seen:
        bad.append('size_gate: no .cpp file under %s: a gate that reads nothing passes nothing' % os.path.join(root, 'src'))
    listed = set(rel for _, kind, rel, _ in rows if kind == 'source')
    have = set((kind, rel) for _, kind, rel, _ in rows)
    for kind, rel in sorted(required(root)):
        if (kind, rel) not in have and os.path.isfile(os.path.join(root, *rel.split('/'))):
            bad.append('%s: no `%s` row: a hot row cannot be deleted; add `%s %s <value>`' % (rel, kind, kind, rel))
    for rel in sorted(big):
        if rel not in listed and big[rel] > SOURCE_LIMIT + slack(SOURCE_LIMIT):
            bad.append('%s: %d lines, over %d and not listed: add `source %s %d`, or cut the file' % (
                rel, big[rel], SOURCE_LIMIT, rel, big[rel]))
    cache = {}
    for _, kind, rel, want in sorted(rows, key=lambda r: (r[2], r[1])):
        path = os.path.join(root, *rel.split('/'))
        if not os.path.isfile(path):
            bad.append('%s: %s row of a file that does not exist: delete or move the row' % (rel, kind))
            continue
        if rel not in cache:
            cache[rel] = read(path)
        got = measure(kind, cache[rel])
        band = slack(want) if banded(kind) else 0
        if kind == 'source' and got <= SOURCE_LIMIT - band:
            bad.append('%s: source %d, at or under %d: delete the row' % (rel, got, SOURCE_LIMIT - band))
        elif got > want + band:
            bad.append('%s: %s %d, over the row %d (+%d, band %d): cut it' % (rel, kind, got, want, got - want, band))
        elif got < want - band:
            bad.append('%s: %s %d, under the row %d (band %d): lower the row to %d' % (rel, kind, got, want, band, got))
    bad.sort()
    for line in bad:
        out(line)
    out('size_gate: %d rows, %d sources over %d lines, %d problem%s' % (
        len(rows), len(big), SOURCE_LIMIT, len(bad), '' if len(bad) == 1 else 's'))
    return 1 if bad else 0


def wanted(root, rows_path):
    """{(kind, rel): value} that --generate writes."""
    keys = set()
    if os.path.isfile(rows_path):
        rows, _ = parse_rows(rows_path)
        keys.update((kind, rel) for _, kind, rel, _ in rows if kind != 'source')
    keys.update(required(root))
    big, _ = big_sources(root)
    out = {}
    for rel, n in big.items():
        out[('source', rel)] = n
    for kind, rel in keys:
        path = os.path.join(root, *rel.split('/'))
        if os.path.isfile(path):
            out[(kind, rel)] = measure(kind, read(path))
    return out


def render(values):
    order = dict((k, i) for i, k in enumerate(KINDS))
    lines = ['%s %s %d' % (kind, rel, values[(kind, rel)]) for kind, rel in
             sorted(values, key=lambda k: (order[k[0]], k[1]))]
    return ROWS_HEADER + '\n'.join(lines) + '\n'


def self_test():
    failures = []

    def expect(label, got, want):
        if got != want:
            failures.append('%s: %r, expected %r' % (label, got, want))

    expect('lines', line_count(b'a\nb\nc'), 2)
    expect('lines with a final newline', line_count(b'a\nb\n'), 2)
    expect('lines, CRLF', line_count(b'a\r\nb\r\n'), 2)
    expect('inline, none', inline_lines('class A\n{\n    int x;\n    void f();\n};\n'), 0)
    expect('inline, one line body', inline_lines('int f() { return 1; }\n'), 0)
    expect('inline, three lines', inline_lines('int f()\n{\n    return 1;\n}\n'), 2)
    expect('inline, const method', inline_lines('int f() const\n{\n    return 1;\n}\n'), 2)
    expect('inline, noexcept override', inline_lines('int f() noexcept override\n{\n    return 1;\n}\n'), 2)
    expect('inline, nested body counts once', inline_lines('void f()\n{\n    auto g = []()\n    {\n    };\n}\n'), 4)
    expect('inline, two bodies', inline_lines('int f()\n{\n    return 1;\n}\nint g()\n{\n    return 2;\n}\n'), 4)
    expect('inline, a class body is not one', inline_lines('struct S\n{\n    int a;\n    int b;\n};\n'), 0)
    expect('inline, a brace in a comment', inline_lines('int f()\n{\n    // }\n    return 1;\n}\n'), 3)
    expect('inline, a brace in a string', inline_lines('int f()\n{\n    return "}";\n}\n'), 2)
    expect('inline, a body in a comment', inline_lines('// int f()\n// {\n// }\n'), 0)
    expect('inline, trailing return type', inline_lines('auto f() -> int\n{\n    return 1;\n}\n'), 2)
    expect('inline, a control statement body counts only inside a function',
           inline_lines('void f()\n{\n    if (a)\n    {\n        b();\n    }\n}\n'), 5)
    expect('comment, none', comment_lines('int a;\nint b;\n'), 0)
    expect('comment, line comments', comment_lines('// a\n/// b\nint a;\n'), 2)
    expect('comment, a block', comment_lines('/* a\n * b\n */\nint a;\n'), 3)
    expect('comment, one line block', comment_lines('/* a */\nint a;\n'), 1)
    expect('comment, code with a trailing comment', comment_lines('int a; // x\n'), 0)
    expect('comment, code before a block', comment_lines('int a; /* x */\n'), 0)
    expect('comment, block then code', comment_lines('/* x */ int a;\n'), 0)
    expect('comment, a slash pair in a string', comment_lines('const char* s = "// no";\n'), 0)
    expect('comment, indented', comment_lines('    // a\n\t// b\n'), 2)
    expect('comment, a blank line in a block is not counted', comment_lines('/* a\n\n b */\n'), 2)

    def tree(files):
        root = tempfile.mkdtemp(prefix='size_gate_')
        for rel, text in files.items():
            path = os.path.join(root, *rel.split('/'))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'wb') as fh:
                fh.write(text.encode('utf-8'))
        return root

    def run(files, rows):
        """(rc, lines) of --check over a fixture tree with the given rows text."""
        lines = []
        root = tree(dict(files, **{ROWS_REL: rows}))
        try:
            rc = check(root, os.path.join(root, *ROWS_REL.split('/')), out=lines.append)
        finally:
            shutil.rmtree(root, ignore_errors=True)
        return rc, lines

    def expect_check(label, files, rows, want, text=None):
        rc, lines = run(files, rows)
        joined = ' | '.join(lines)
        if rc != want:
            failures.append('check %s: rc %d, expected %d (%s)' % (label, rc, want, joined))
        elif text is not None and text not in joined:
            failures.append('check %s: output lacks %r (%s)' % (label, text, joined))

    big = 'x\n' * (SOURCE_LIMIT + 1)
    small = 'x\n' * SOURCE_LIMIT
    header = 'class A\n{\n    int f()\n    {\n        return 1;\n    }\n};\n'
    files = {'src/game/A.h': header, 'src/game/Big.cpp': big, 'src/game/Small.cpp': small,
             'src/scripts/legacy/Huge.cpp': big}
    rows = 'lines src/game/A.h 7\ninline src/game/A.h 2\nsource src/game/Big.cpp %d\n' % (SOURCE_LIMIT + 1)
    expect_check('the exact rows pass', files, rows, 0)
    expect_check('comments and blanks in the rows file pass', files, '# a\n\n' + rows + '\n', 0)
    expect_check('inline and comment rows are exact', files, rows, 0)
    expect('slack of a small row', slack(7), SLACK_MIN)
    expect('slack at the percentage', slack(4447), 44)
    expect('slack rounds down', slack(2999), 29)

    def lines_of(n):
        return {'src/game/L.h': 'x\n' * n}

    def banded_rows(kind, n):
        return rows + '%s %s %d\n' % (kind, 'src/game/L.h', n)

    for row in (1000, 5000):
        band = slack(row)
        for delta, ok, text in ((band, True, None), (band + 1, False, 'cut it'), (-band, True, None),
                                (-band - 1, False, 'lower the row to %d' % (row - band - 1))):
            expect_check('lines row %d at %+d' % (row, delta), dict(files, **lines_of(row + delta)),
                         banded_rows('lines', row), 0 if ok else 1, text)
    expect_check('a one line fix passes', dict(files, **lines_of(4448)), banded_rows('lines', 4447), 0)
    expect_check('exact values pass', dict(files, **lines_of(4447)), banded_rows('lines', 4447), 0)
    expect_check('inline over its row fails', files, rows.replace('inline src/game/A.h 2', 'inline src/game/A.h 1'), 1,
                 'cut it')
    expect_check('inline under its row fails', files, rows.replace('inline src/game/A.h 2', 'inline src/game/A.h 4'), 1,
                 'lower the row to 2')
    expect_check('a comment row passes', dict(files, **{'src/game/C.h': '// a\n// b\nint a;\n'}),
                 rows + 'comment src/game/C.h 2\n', 0)
    expect_check('a comment row over fails', dict(files, **{'src/game/C.h': '// a\n// b\nint a;\n'}),
                 rows + 'comment src/game/C.h 1\n', 1, 'cut it')
    for row in (3500, 4000):
        band = slack(row)
        for delta, ok, text in ((band, True, None), (band + 1, False, 'cut it'), (-band, True, None),
                                (-band - 1, False, 'lower the row to %d' % (row - band - 1))):
            expect_check('source row %d at %+d' % (row, delta), dict(files, **{'src/game/Big.cpp': 'x\n' * (row + delta)}),
                         rows.replace('Big.cpp %d' % (SOURCE_LIMIT + 1), 'Big.cpp %d' % row), 0 if ok else 1, text)
    limit_band = slack(SOURCE_LIMIT)
    only = 'lines src/game/A.h 7\ninline src/game/A.h 2\n'
    expect_check('an unlisted source at the limit plus its slack passes',
                 dict(files, **{'src/game/Big.cpp': 'x\n' * (SOURCE_LIMIT + limit_band)}), only, 0)
    expect_check('an unlisted source past the limit plus its slack fails',
                 dict(files, **{'src/game/Big.cpp': 'x\n' * (SOURCE_LIMIT + limit_band + 1)}), only, 1, 'not listed')
    expect_check('an unlisted source just over the limit passes', files, only, 0)
    near = 'source src/game/Big.cpp 3002\n'
    near_rows = 'lines src/game/A.h 7\ninline src/game/A.h 2\n' + near
    expect_check('a listed source at the bottom of its band passes',
                 dict(files, **{'src/game/Big.cpp': 'x\n' * (3002 - slack(3002))}), near_rows, 0)
    expect_check('a listed source at the limit minus its slack asks for the row to go',
                 dict(files, **{'src/game/Big.cpp': 'x\n' * (SOURCE_LIMIT - slack(3002))}), near_rows, 1, 'delete the row')
    expect_check('a listed source under the limit minus its slack asks for the row to go',
                 dict(files, **{'src/game/Big.cpp': 'x\n' * 100}), near_rows, 1, 'delete the row')
    expect_check('a listed source just under its band lowers the row',
                 dict(files, **{'src/game/Big.cpp': 'x\n' * (3002 - slack(3002) - 1)}), near_rows, 1, 'lower the row to')
    hot = dict(files, **{'src/game/entities/unit/Unit.h': header})
    hot_rows = rows + 'lines src/game/entities/unit/Unit.h 7\ninline src/game/entities/unit/Unit.h 2\n'
    expect_check('every hot row present passes', hot, hot_rows, 0)
    expect_check('a deleted hot lines row fails', hot, rows + 'inline src/game/entities/unit/Unit.h 2\n', 1,
                 'a hot row cannot be deleted')
    expect_check('a deleted hot inline row fails', hot, rows + 'lines src/game/entities/unit/Unit.h 7\n', 1,
                 'a hot row cannot be deleted')
    expect_check('a hot header that is gone needs no row', files, rows, 0)
    expect_check('a deleted hot comment row fails',
                 dict(files, **{'src/game/spells/SpellScriptHooks.h': '// a\n'}), rows, 1, 'a hot row cannot be deleted')
    hook = dict(files, **{'src/game/spells/hooks/NewHook.h': '// a\nint a;\n'})
    expect_check('a new hook header without a row fails', hook, rows, 1, 'src/game/spells/hooks/NewHook.h: no `comment`')
    expect_check('a hook header with its row passes', hook, rows + 'comment src/game/spells/hooks/NewHook.h 1\n', 0)
    expect_check('a missing file fails', files, rows + 'lines src/game/Gone.h 5\n', 1, 'does not exist')
    expect_check('a duplicate row fails', files, rows + 'lines src/game/A.h 7\n', 1, 'duplicate')
    expect_check('the same file under two kinds is not a duplicate', files, rows, 0)
    expect_check('an unknown kind fails', files, rows + 'size src/game/A.h 7\n', 1, 'unknown kind')
    expect_check('a missing field fails', files, rows + 'lines src/game/A.h\n', 1, 'malformed')
    expect_check('an extra field fails', files, rows + 'lines src/game/A.h 7 8\n', 1, 'malformed')
    expect_check('a value that is not a number fails', files, rows + 'comment src/game/A.h many\n', 1,
                 'positive whole number')
    bare = {'src/game/D.h': 'class D\n{\n    void f();\n};\n'}
    expect_check('a zero inline row passes', dict(files, **bare), rows + 'inline src/game/D.h 0\n', 0)
    expect_check('an inline body over a zero row fails', dict(files, **{'src/game/D.h': header}),
                 rows + 'inline src/game/D.h 0\n', 1, 'cut it')
    expect_check('a zero value fails', files, rows + 'comment src/game/A.h 0\n', 1, 'positive whole number')
    expect_check('a negative value fails', files, rows + 'comment src/game/A.h -3\n', 1, 'positive whole number')
    expect_check('a source row for a header fails', files, rows + 'source src/game/A.h 7\n', 1, 'non-legacy .cpp')
    expect_check('a source row for a legacy file fails', files, rows + 'source src/scripts/legacy/Huge.cpp 3001\n', 1,
                 'non-legacy .cpp')
    expect_check('an absolute path fails', files, rows + 'lines /src/game/A.h 7\n', 1, 'relative')
    expect_check('a path above the root fails', files, rows + 'lines ../A.h 7\n', 1, 'relative')
    expect_check('an empty rows file fails', files, '# nothing\n', 1, 'no rows')
    expect_check('a tree with no source fails', {'src/game/A.h': header}, 'lines src/game/A.h 7\n', 1, 'no .cpp')
    expect_check('a legacy source over the limit needs no row', files, rows, 0)

    root = tree(files)
    try:
        rows_path = os.path.join(root, *ROWS_REL.split('/'))
        os.makedirs(os.path.dirname(rows_path), exist_ok=True)
        values = wanted(root, rows_path)
        expect('generate lists the sources over the limit', values.get(('source', 'src/game/Big.cpp')),
               SOURCE_LIMIT + 1)
        expect('generate leaves out a legacy source', ('source', 'src/scripts/legacy/Huge.cpp') in values, False)
        expect('generate leaves out a missing hot header', [k for k in values if k[0] != 'source'], [])
        with open(rows_path, 'wb') as fh:
            stale = dict(values)
            stale[('lines', 'src/game/A.h')] = 1
            stale[('inline', 'src/game/A.h')] = 1
            fh.write(render(stale).encode('utf-8'))
        values = wanted(root, rows_path)
        expect('generate keeps and remeasures a listed row', values.get(('lines', 'src/game/A.h')), 7)
        expect('generate remeasures inline', values.get(('inline', 'src/game/A.h')), 2)
        with open(rows_path, 'wb') as fh:
            fh.write(render(values).encode('utf-8'))
        lines = []
        expect('a generated file passes', check(root, rows_path, out=lines.append), 0)
        again = render(wanted(root, rows_path))
        expect('generate is stable', again, read(rows_path).decode('utf-8'))
    finally:
        shutil.rmtree(root, ignore_errors=True)

    for f in failures:
        print('self-test: ' + f)
    if failures:
        return 1
    print('size_gate self-test: ok')
    return 0


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__[:__doc__.index('The rows live')].strip(),
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', default=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                                    '..', '..', '..')))
    ap.add_argument('--rows', help='the rows file (default: <root>/%s)' % ROWS_REL)
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument('--check', action='store_true')
    g.add_argument('--generate', action='store_true')
    g.add_argument('--measure', action='store_true')
    g.add_argument('--self-test', action='store_true')
    args = ap.parse_args(argv[1:])
    if args.self_test:
        return self_test()
    root = os.path.abspath(args.root)
    rows_path = args.rows or os.path.join(root, *ROWS_REL.split('/'))
    if args.check:
        return check(root, rows_path)
    if not big_sources(root)[1]:
        print('size_gate: no .cpp file under %s: a gate that reads nothing passes nothing' % os.path.join(root, 'src'))
        return 1
    text = render(wanted(root, rows_path))
    if args.measure:
        sys.stdout.write(text)
        return 0
    os.makedirs(os.path.dirname(rows_path), exist_ok=True)
    with open(rows_path, 'wb') as fh:
        fh.write(text.encode('utf-8'))
    print('size_gate: wrote %s' % rows_path)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
