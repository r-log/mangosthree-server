#!/usr/bin/env python3
r"""msvc_names.py [--root <repo root>] --check | --self-test: no declaration under src/ uses a name the Windows headers
define as a macro.

Why: the Linux build never sees these macros, the Windows build does, and a declaration such as `float near;` or
`int ERROR;` then expands to something that does not parse. A Linux build cannot show it, so the names are read as text.

A name is flagged when it is declared as a variable, parameter, member, function, type, namespace or enumerator in a
.h, .hpp, .inl, .inc, .c, .cc or .cpp file under src/ that can see the Windows headers. Comments, string and
character literals and preprocessor lines (directives and their continuations) are blanked first, so a mention there
does not count. A line is `<file>:<line>: <name>: <the line>`; the gate exits 0 when there is none, 1 otherwise, 2 on a
usage error, and 1 when src/ holds no source file (a gate that reads nothing passes nothing).

A file is compiled where the macros exist when it is read after a Windows header, which is one of three cases:
  * it lies under src/game/ or src/scripts/ (every target there is compiled with a precompiled header whose closure
    reaches winsock2.h through DatabaseMysql.h);
  * its own `#include` closure holds a file that includes a Windows system header;
  * some file that includes it, directly or through others, is in one of those two cases (a header is compiled inside
    its includers: a header under src/shared or src/motion that no Windows header reaches is still read after the
    precompiled header when a src/game file includes it).
The include lines are read as text: an `#ifdef` around one does not hide it, `../` and `./` are resolved against the
including file, a name that is not found there is matched as a path suffix in any directory of src/ (the include
directories are flat roots), and an include that matches several files reaches all of them. Windows system headers are
the names in WINDOWS_RX (windows, winsock2, ws2tcpip, winnt, wingdi, winuser, dbghelp, ...) and the dep/ headers
listed in DEP_WINDOWS (StormLib.h, which includes windows.h): the gate fails when a listed file does not exist. An
include that matches no file under src/ and is not a Windows header (`sys/types.h`, `mysql.h`, `zlib.h`, the recast
headers, ...) is not followed; the run counts them and prints their names, so a project header that is dropped by a
wrong path shows up as a name in that line. `mysql.h` is a client library header that this gate does not read: the
MariaDB 12.1 one does not include a Windows header itself, a MySQL one is not checked.
A declaration in a file that none of the three cases reaches is compiled with none of the macros: the test files under
src/tests that name a local `near`, `far` or `small` (a distance pair, a blow) are in this case today and are counted
as skipped, not as declarations. A file that gains such an include, or a header that gains such an includer, brings
the declarations in it into the gate.

What counts as a declaration, per occurrence of a listed name:
  * the token before it is an identifier (a type, `struct`, `class`, `enum`, `namespace`, `using`, ...) other than a
    statement keyword (return, case, else, new, delete, throw, goto, do, sizeof, typeid, operator, co_return,
    co_yield, co_await), or one of `>` `>>` `*` `&` `&&`, and the token after it is one of `; , ) = [ ( { :`;
  * the token before it is `,` and the token after it is `;` or `=` (the later names of `float a, near;`);
  * it is an enumerator: the first name of an item of an `enum { ... }` body.
A name after `.`, `->` or `::` is a use of a member or an out-of-line definition, never a declaration, and is not read.

The names, with the header that defines them (all Windows SDK):
  near far                        minwindef.h, always
  IN OUT OPTIONAL TRUE FALSE      minwindef.h / windef.h / winnt.h, always
  DELETE                          winnt.h, always
  ERROR TRANSPARENT OPAQUE ABSOLUTE RELATIVE
                                  wingdi.h, always (NOGDI is not defined)
  GetObject GetMessage SendMessage GetClassName
                                  wingdi.h / winuser.h, always (the A/W macros)
  CreateEvent Yield               winbase.h / synchapi.h, always
  small hyper interface PlaySound the windows.h tail (rpcndr.h, combaseapi.h, playsoundapi.h): defined when a file
                                  reaches an ole, rpc or multimedia header. Kept: no declaration under src/ uses them
                                  today, and the list costs nothing.

Names that compile today and so are not on the list:
  min max   cmake/MangosPlatform.cmake defines NOMINMAX for every Windows target, so windef.h does not define them.
            The gate fails if that line goes, because the two names then come back as macros.
The cmake file also defines WIN32_LEAN_AND_MEAN; `small`, `hyper`, `interface` and `PlaySound` rely on it as well, and
the gate fails if either define goes.

Not caught (false negatives): a later name of a declarator list that is not followed by `;` or `=` (`float a, near,
up;`, `int a, near{1};`, `, near[3];`; `near` is read when it is first or last), a structured binding
(`auto [near, far]`), an init-capture (`[near = 1]`), a template parameter (`template <typename OUT>`), `class interface
final`, a name that follows a comment of 80 characters or more on the same line, a name spelled by a macro, a
declaration whose earlier token is a literal or a closing bracket, and the mixed-type `std::min`/`std::max` check, which
is made by reading the files a change touches.
False positives, none today and no exemption list: a use that follows `&&`, `&`, `*` or `>` and precedes `)`, `,` or `;`
(`while (run && GetMessage(&m, 0, 0, 0))`, `if (x && TRUE)`), a raw string with a quote inside, and a block comment
opened on a `#define` line.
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
import posixpath
import re
import shutil
import sys
import tempfile

sys.dont_write_bytecode = True

NAMES = ('near', 'far', 'IN', 'OUT', 'OPTIONAL', 'TRUE', 'FALSE', 'DELETE', 'ERROR', 'TRANSPARENT', 'OPAQUE',
         'ABSOLUTE', 'RELATIVE', 'GetObject', 'GetMessage', 'SendMessage', 'GetClassName', 'CreateEvent', 'Yield',
         'small', 'hyper', 'interface', 'PlaySound')
EXTENSIONS = ('.h', '.hpp', '.inl', '.inc', '.c', '.cc', '.cpp')
PLATFORM_CMAKE = 'cmake/MangosPlatform.cmake'
PLATFORM_DEFINES = ('NOMINMAX', 'WIN32_LEAN_AND_MEAN')
PCH_DIRS = ('src/game/', 'src/scripts/')
WINDOWS_RX = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"](?:windows|winsock2?|ws2tcpip|winnt|windef|minwindef|winbase|'
                        r'wingdi|winuser|wincrypt|mswsock|tlhelp32|dbghelp|psapi|shlobj|shellapi|objbase|ole2|rpc|'
                        r'mmsystem|commctrl|commdlg|olectl|winsvc|bcrypt)\.h[>"]', re.M | re.I)
# headers under dep/ that include a Windows header: an include of one of them reaches Windows. The files are listed by
# name and the gate fails when a listed file is gone, so the list cannot go stale unnoticed. zlib's zconf.h names
# windows.h only under ZLIB_WINAPI, which no target defines, and is not listed.
DEP_WINDOWS = {'StormLib.h': 'dep/StormLib/src/StormLib.h'}
INCLUDE_RX = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"]([^">]+)[>"]', re.M)

NAME_RX = re.compile(r'\b(?:%s)\b' % '|'.join(NAMES))
BLANK_RX = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|^[ \t]*#(?:[^\n\\]|\\.|\\\n)*',
                      re.S | re.M)
PREV_RX = re.compile(r'(?:->|::|&&|>>|[A-Za-z_]\w*|\S)\s*\Z')
NEXT_RX = re.compile(r'\s*(\S)')
ENUM_RX = re.compile(r'\benum\b[^;{}()]*\{')
STATEMENT_WORDS = frozenset(('return', 'case', 'else', 'new', 'delete', 'throw', 'goto', 'do', 'sizeof', 'typeid',
                             'operator', 'co_return', 'co_yield', 'co_await'))
NEXT_AFTER_TYPE = frozenset(';,)=[({:')


def blank(text):
    """Comments, literals and preprocessor lines blanked; every newline stays, so line numbers hold."""
    def sub(m):
        s = m.group(0)
        if s[0] in '"\'':
            return s[0] + ' ' * (len(s) - 2) + s[0] if len(s) >= 2 else s
        return re.sub(r'[^\n]', ' ', s)
    return BLANK_RX.sub(sub, text)


def enum_spans(text):
    """(start, end) index spans of the bodies of the enums in text."""
    spans = []
    for m in ENUM_RX.finditer(text):
        depth = 0
        i = m.end() - 1
        n = len(text)
        while i < n:
            if text[i] == '{':
                depth += 1
            elif text[i] == '}':
                depth -= 1
                if depth == 0:
                    break
            i += 1
        spans.append((m.end(), i))
    return spans


def enumerator_starts(text, spans):
    """The indexes where an enumerator's name begins: after `{` or a depth-0 `,` of an enum body."""
    starts = set()
    for a, b in spans:
        depth = 0
        item = a
        for i in range(a, b + 1):
            c = text[i] if i < b else ','
            if c in '({[':
                depth += 1
            elif c in ')}]':
                depth -= 1
            elif c == ',' and depth == 0:
                m = re.compile(r'\s*').match(text, item, b)
                starts.add(m.end())
                item = i + 1
    return starts


def declared(text):
    """[(line, name)] of the listed names declared in text (comments and literals not yet blanked)."""
    if not NAME_RX.search(text):
        return []
    t = blank(text)
    spans = enum_spans(t) if 'enum' in t else []
    starts = enumerator_starts(t, spans) if spans else set()
    found = []
    for m in NAME_RX.finditer(t):
        i, name = m.start(), m.group(0)
        before = PREV_RX.search(t, max(0, i - 80), i)
        prev = before.group(0).strip() if before else ''
        after = NEXT_RX.match(t, m.end())
        nxt = after.group(1) if after else ''
        if prev in ('::', '->', '.'):
            continue
        hit = i in starts
        if not hit and prev not in STATEMENT_WORDS:
            if (re.match(r'[A-Za-z_]\w*$', prev) or prev in ('>', '>>', '*', '&', '&&')) and nxt in NEXT_AFTER_TYPE:
                hit = True
            elif prev == ',' and nxt in ';=':
                hit = True
        if hit:
            found.append((t.count('\n', 0, i) + 1, name))
    return found


def read(path):
    with open(path, 'rb') as fh:
        return fh.read().decode('utf-8', 'replace')


def sources(root):
    src = os.path.join(root, 'src')
    found = []
    for base, dirs, files in os.walk(src):
        dirs[:] = sorted(d for d in dirs if not d.startswith('.'))
        for name in sorted(files):
            if name.endswith(EXTENSIONS):
                found.append(os.path.join(base, name))
    return found


class Reach(object):
    """Which files of src/ are compiled where a Windows header has been read: built when the first declaration is found."""

    def __init__(self, root, files):
        self.paths = {}
        self.by_name = {}
        for path in files:
            rel = os.path.relpath(path, root).replace(os.sep, '/')
            self.paths[rel] = path
            self.by_name.setdefault(rel.rsplit('/', 1)[-1], []).append(rel)
        self.windows = {}
        self.edges = {}
        self.unresolved = set()
        self.includers = {}
        for rel in sorted(self.paths):
            text = read(self.paths[rel])
            names = INCLUDE_RX.findall(text)
            self.windows[rel] = bool(WINDOWS_RX.search(text)) or any(
                n.replace('\\', '/').rsplit('/', 1)[-1] in DEP_WINDOWS for n in names)
            self.edges[rel] = []
            for name in names:
                found = self.resolve(rel, name)
                self.edges[rel].extend(found)
                for target in found:
                    self.includers.setdefault(target, set()).add(rel)
        self.memo = {}

    def resolve(self, rel, name):
        """The files of src/ that `#include "name"` in rel reaches; an include that reaches none is recorded."""
        name = posixpath.normpath(name.replace('\\', '/'))
        direct = posixpath.normpath(posixpath.dirname(rel) + '/' + name)
        if direct in self.paths:
            return [direct]
        found = [r for r in self.by_name.get(name.rsplit('/', 1)[-1], ()) if r == name or r.endswith('/' + name)]
        if (not found and name.endswith(('.h', '.hpp')) and name.rsplit('/', 1)[-1] not in DEP_WINDOWS
                and not WINDOWS_RX.match('#include <%s>' % name)):
            self.unresolved.add(name)
        return found

    def closure_sees(self, rel):
        """True when rel or a file it includes, directly or not, includes a Windows header."""
        if rel in self.memo:
            return self.memo[rel]
        seen = set()
        todo = [rel]
        found = False
        while todo and not found:
            cur = todo.pop()
            if cur in seen:
                continue
            seen.add(cur)
            if self.windows[cur]:
                found = True
            todo.extend(self.edges[cur])
        self.memo[rel] = found
        return found

    def sees(self, rel):
        """True when rel is compiled somewhere after a Windows header has been read: it lies in a precompiled-header
        directory or its own include closure reaches one, or some file that includes it, directly or not, does."""
        seen = set()
        todo = [rel]
        while todo:
            cur = todo.pop()
            if cur in seen:
                continue
            seen.add(cur)
            if cur.startswith(PCH_DIRS) or self.closure_sees(cur):
                return True
            todo.extend(sorted(self.includers.get(cur, ())))
        return False


def check(root, out=print):
    files = sources(root)
    if not files:
        out('msvc_names: no source file under %s: a gate that reads nothing passes nothing' % os.path.join(root, 'src'))
        return 1
    bad = []
    skipped = 0
    reach = None
    for path in files:
        text = read(path)
        hits = declared(text)
        if not hits:
            continue
        rel = os.path.relpath(path, root).replace(os.sep, '/')
        if reach is None:
            reach = Reach(root, files)
        if not reach.sees(rel):
            skipped += len(hits)
            continue
        lines = text.split('\n')
        for line, name in hits:
            bad.append('%s:%d: %s: %s' % (rel, line, name, lines[line - 1].strip()))
    for dep in sorted(DEP_WINDOWS.values()):
        if not os.path.isfile(os.path.join(root, *dep.split('/'))):
            bad.append('%s: listed as a header that reaches a Windows header and does not exist: update DEP_WINDOWS' % dep)
    cmake = os.path.join(root, *PLATFORM_CMAKE.split('/'))
    missing = []
    if os.path.isfile(cmake):
        content = read(cmake)
        missing = [d for d in PLATFORM_DEFINES if not re.search(r'\b%s\b' % d, content)]
    else:
        missing = list(PLATFORM_DEFINES)
    for d in missing:
        bad.append('%s: %s is not defined; the names min, max, small, hyper, interface and PlaySound compile only '
                   'with it' % (PLATFORM_CMAKE, d))
    bad.sort()
    for line in bad:
        out(line)
    if reach is not None and reach.unresolved:
        out('msvc_names: %d includes match no file under src/ (system or third-party headers, not followed): %s' % (
            len(reach.unresolved), ', '.join(sorted(reach.unresolved))))
    out('msvc_names: %d problem%s, %d files read, %d declarations skipped (the file is compiled where no Windows '
        'header has been read)' % (len(bad), '' if len(bad) == 1 else 's', len(files), skipped))
    return 1 if bad else 0


def emit(line):
    """print that survives a console that cannot encode the line: the character is written as an escape."""
    enc = getattr(sys.stdout, 'encoding', None) or 'ascii'
    print(line.encode(enc, 'backslashreplace').decode(enc))


def self_test():
    failures = []

    def expect(label, text, want):
        got = declared(text)
        if got != want:
            failures.append('%s: %r, expected %r' % (label, got, want))

    expect('variable', 'int near;\n', [(1, 'near')])
    expect('member initialised', 'struct S\n{\n    float far = 1.0f;\n};\n', [(3, 'far')])
    expect('parameter', 'void f(int a, float ERROR)\n{\n}\n', [(1, 'ERROR')])
    expect('pointer parameter', 'void f(Foo* IN, Bar& OUT);\n', [(1, 'IN'), (1, 'OUT')])
    expect('function', 'void Yield();\n', [(1, 'Yield')])
    expect('function with a body', 'bool GetMessage()\n{\n    return true;\n}\n', [(1, 'GetMessage')])
    expect('template member', 'std::vector<int> small;\n', [(1, 'small')])
    expect('nested template member', 'std::map<int, std::vector<int>> hyper;\n', [(1, 'hyper')])
    expect('type', 'struct interface\n{\n};\n', [(1, 'interface')])
    expect('later name of a list', 'float a, near;\n', [(1, 'near')])
    expect('later name with a value', 'int a = 1, far = 2;\n', [(1, 'far')])
    expect('enumerator first', 'enum Mode\n{\n    DELETE,\n    KEEP\n};\n', [(3, 'DELETE')])
    expect('enumerator with a value', 'enum class Kind : uint8\n{\n    NONE = 0,\n    OPAQUE = 1,\n    TRUE = 2\n};\n',
           [(4, 'OPAQUE'), (5, 'TRUE')])
    expect('enumerator last', 'enum { A, B, RELATIVE };\n', [(1, 'RELATIVE')])
    expect('enumerator after a call value', 'enum { A = f(1, 2), ABSOLUTE };\n', [(1, 'ABSOLUTE')])
    expect('a qualified use', 'int x = Mode::DELETE;\n', [])
    expect('a member use', 'int x = a.near + b->far;\n', [])
    expect('an out-of-line definition', 'void Foo::SendMessage()\n{\n}\n', [])
    expect('a use as a value', 'int x = IN + 1;\nreturn ERROR;\n', [])
    expect('a case label', 'switch (x)\n{\n    case DELETE:\n        break;\n}\n', [])
    expect('a call', 'f(a, near);\ng(far, b);\n', [])
    expect('line comment', '// int near;\nint x;\n', [])
    expect('block comment', '/* int near;\n   float far; */\nint x;\n', [])
    expect('string', 'const char* s = "int near;";\n', [])
    expect('preprocessor line', '#define near 1\n#define FOO(a) \\\n    int far;\n', [])
    expect('longer names', 'int nearby; int far_away; int m_near; int Near; int INDEX; int OUTPUT;\n', [])
    expect('line numbers', 'int a;\n\nint b;\nint near;\n', [(4, 'near')])
    expect('no listed name', 'int a = 1;\n', [])
    expect('min and max compile (NOMINMAX)', 'int min;\nint max;\n', [])

    def tree(files):
        root = tempfile.mkdtemp(prefix='msvc_names_')
        for rel, text in files.items():
            path = os.path.join(root, *rel.split('/'))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'w', encoding='utf-8', newline='') as fh:
                fh.write(text)
        return root

    def expect_check(label, files, want, text=None):
        lines = []
        root = tree(files)
        try:
            got = check(root, out=lines.append)
        finally:
            shutil.rmtree(root, ignore_errors=True)
        if got != want:
            failures.append('check %s: rc %d, expected %d (%s)' % (label, got, want, ' | '.join(lines)))
        elif text is not None and text not in ' | '.join(lines):
            failures.append('check %s: output lacks %r (%s)' % (label, text, ' | '.join(lines)))

    cmake = {PLATFORM_CMAKE: 'add_compile_definitions(\n    NOMINMAX\n    WIN32_LEAN_AND_MEAN\n)\n',
             'dep/StormLib/src/StormLib.h': '#include <windows.h>\n'}
    expect_check('a clean tree passes', dict(cmake, **{'src/game/A.cpp': 'int near_plane;\n'}), 0)
    expect_check('a planted declaration fails', dict(cmake, **{'src/game/A.cpp': 'int near;\n'}), 1)
    expect_check('a planted enumerator fails', dict(cmake, **{'src/scripts/A.h': 'enum E { A, ERROR };\n'}), 1)
    expect_check('a test file that sees no Windows header is skipped',
                 dict(cmake, **{'src/tests/A.cpp': '#include "B.h"\nint near;\n', 'src/tests/B.h': 'int x;\n'}), 0)
    expect_check('a test file that reaches winsock2.h through two headers fails',
                 dict(cmake, **{'src/tests/A.cpp': '#include "util/B.h"\nint near;\n',
                                'src/tests/util/B.h': '#include "C.h"\n',
                                'src/tests/util/C.h': '#ifdef WIN32\n#include <winsock2.h>\n#endif\n'}), 1)
    expect_check('a test file that includes windows.h itself fails',
                 dict(cmake, **{'src/tests/A.cpp': '#include <windows.h>\nint far;\n'}), 1)
    expect_check('a cycle of includes ends',
                 dict(cmake, **{'src/tests/A.h': '#include "B.h"\nint near;\n', 'src/tests/B.h': '#include "A.h"\n'}), 0)
    expect_check('a header included by a file that sees Windows fails',
                 dict(cmake, **{'src/motion/M.h': 'float near;\n', 'src/game/A.cpp': '#include "motion/M.h"\n'}), 1)
    expect_check('a header included through two headers by a file that sees Windows fails',
                 dict(cmake, **{'src/shared/S.h': 'float far;\n', 'src/shared/T.h': '#include "S.h"\n',
                                'src/game/A.cpp': '#include "T.h"\n'}), 1)
    expect_check('a header included only by files that see nothing is skipped',
                 dict(cmake, **{'src/motion/M.h': 'float near;\n', 'src/tests/A.cpp': '#include "motion/M.h"\n'}), 0)
    expect_check('a header whose includer reaches Windows through its own closure fails',
                 dict(cmake, **{'src/motion/M.h': 'float near;\n',
                                'src/tests/A.cpp': '#include "motion/M.h"\n#include "W.h"\n',
                                'src/tests/W.h': '#include <windows.h>\n'}), 1)
    expect_check('a parent-directory include is resolved',
                 dict(cmake, **{'src/tests/A.cpp': '#include "../game/Q.h"\nint x;\n', 'src/game/Q.h': 'float near;\n'}), 1)
    expect_check('a parent-directory include reaches Windows',
                 dict(cmake, **{'src/tests/A.cpp': '#include "../shared/W.h"\nint near;\n',
                                'src/shared/W.h': '#include <winsock2.h>\n'}), 1)
    expect_check('an include by path suffix is resolved',
                 dict(cmake, **{'src/tests/A.cpp': '#include "Database/Field.h"\nint near;\n',
                                'src/shared/Database/Field.h': '#include <winsock2.h>\n'}), 1)
    expect_check('an include by a wrong suffix is not resolved',
                 dict(cmake, **{'src/tests/A.cpp': '#include "Other/Field.h"\nint near;\n',
                                'src/shared/Database/Field.h': '#include <winsock2.h>\n'}), 0)
    expect_check('a dep header that reaches Windows is a Windows header',
                 dict(cmake, **{'src/tests/A.cpp': '#include <StormLib.h>\nint near;\n'}), 1)
    expect_check('a dep header by a path is a Windows header',
                 dict(cmake, **{'src/tests/A.cpp': '#include <StormLib/StormLib.h>\nint far;\n'}), 1)
    expect_check('a listed dep header that is gone fails',
                 {PLATFORM_CMAKE: cmake[PLATFORM_CMAKE], 'src/game/A.cpp': 'int x;\n'}, 1, 'DEP_WINDOWS')
    lines = []
    root = tree(dict(cmake, **{'src/game/A.cpp': '#include <nothing_here.h>\nint x;\nint near;\n'}))
    try:
        check(root, out=lines.append)
    finally:
        shutil.rmtree(root, ignore_errors=True)
    if not any('nothing_here.h' in line for line in lines):
        failures.append('an unresolved include is not printed: %r' % lines)

    class Sink(object):
        """a console that cannot encode a non-ASCII character"""
        encoding = 'ascii'

        def __init__(self):
            self.text = []

        def write(self, text):
            self.text.append(text.encode('ascii').decode('ascii'))

        def flush(self):
            pass

    saved = sys.stdout
    sink = Sink()
    sys.stdout = sink
    try:
        emit('int near; // caf' + chr(233))
    except UnicodeEncodeError:
        failures.append('emit raised UnicodeEncodeError')
    finally:
        sys.stdout = saved
    if ''.join(sink.text) != 'int near; // caf' + chr(92) + 'xe9' + chr(10):
        failures.append('a non-ASCII character is not printed as an escape: %r' % ''.join(sink.text))

    # every name of the list is read, from a literal copy of the list
    listed = ('near far IN OUT OPTIONAL TRUE FALSE DELETE ERROR TRANSPARENT OPAQUE ABSOLUTE RELATIVE GetObject '
              'GetMessage SendMessage GetClassName CreateEvent Yield small hyper interface PlaySound').split()
    if sorted(NAMES) != sorted(listed):
        failures.append('the list holds %r, expected %r' % (sorted(NAMES), sorted(listed)))
    for name in listed:
        expect('name %s as a variable' % name, 'int %s;\n' % name, [(1, name)])
        expect('name %s as a parameter' % name, 'void f(float %s) {}\n' % name, [(1, name)])
        expect('name %s as an enumerator' % name, 'enum E { A, %s };\n' % name, [(1, name)])
        expect('name %s as a function' % name, 'void %s();\n' % name, [(1, name)])
        expect('name %s as a member use' % name, 'x = a.%s;\n' % name, [])
    for name in ('min', 'max', 'nearby', 'INDEX', 'Near'):
        expect('name %s is not on the list' % name, 'int %s;\n' % name, [])
    expect_check('an empty scan fails', dict(cmake, **{'src/game/A.txt': 'int near;\n'}), 1)
    expect_check('a lost NOMINMAX fails', {PLATFORM_CMAKE: 'WIN32_LEAN_AND_MEAN\n', 'src/game/A.cpp': 'int x;\n'}, 1)
    expect_check('a lost WIN32_LEAN_AND_MEAN fails', {PLATFORM_CMAKE: 'NOMINMAX\n', 'src/game/A.cpp': 'int x;\n'}, 1)
    expect_check('no platform file fails', {'src/game/A.cpp': 'int x;\n'}, 1)

    for f in failures:
        print('self-test: ' + f)
    if failures:
        return 1
    print('msvc_names self-test: ok')
    return 0


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__[:__doc__.index('Why:')].strip(),
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', default=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                                    '..', '..', '..')))
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument('--check', action='store_true')
    g.add_argument('--self-test', action='store_true')
    args = ap.parse_args(argv[1:])
    if args.self_test:
        return self_test()
    return check(os.path.abspath(args.root), out=emit)


if __name__ == '__main__':
    sys.exit(main(sys.argv))
