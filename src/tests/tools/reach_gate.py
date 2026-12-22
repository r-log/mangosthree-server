#!/usr/bin/env python3
"""reach_gate.py [--root <repo root>] [--costs FILE] [--build DIR] --check | --generate [--raise] | --measure [HEADER ...] | --direct HEADER ... | --self-test

Header reach: the translation units (TUs, one compiled .cpp of one target) rebuilt when a header changes. A TU
rebuilds when the header is in its include closure, or in the closure of the precompiled header (PCH) its target
force-includes. The gate holds build_cost.txt, a ratchet on those numbers: a header's reach may not rise, and a
row above the measured value must be lowered, so every cut is kept.

Rows (src/tests/build_cost.txt, one per line, sorted, `kind key value`):
  tus      <count>       the TUs of the tree when the table was written (no key)
  pch      <PCH header>  the number of files in the PCH's include closure, the PCH itself included
  includes <header>      the number of #include lines in an umbrella header
  reach    <header>      the TUs that rebuild; one row for every header over 600

The limits of a reach row. growth = max(0, TUs now - the `tus` row). A reach passes between
row - slack and row + slack + growth, with slack = max(12, 2% of the row, rounded down) (SLACK_MIN, SLACK_PERCENT).
The slack stops a change of a few TUs from rewriting the file. The growth is there because a new source file can raise
a header's reach by at most one: new files alone never fail the gate, and an include added to a header that existing
files reach does. What this lets through is a leak no larger than the slack plus the growth since the table was last
written, and rewriting the table (--generate) takes the allowance back. A header with no row is held to 600 + slack
+ growth. A row of a header that is gone, or at or under 600 - slack, must be removed. pch and includes rows are exact,
and `tus` is never a failure.

--generate never raises a row on its own: a new row is min(measured, old row + growth) (a header with no row counts as
600; pch and includes rows have no growth), the new `tus` count is written, and every row where the measured value
stays above is printed. --generate --raise writes the measured values and prints each raise. So repeated --generate
cannot walk a row up through the slack; --measure prints the exact values.

The rows come from the source tree and the target table below, never from a build directory, so the numbers are
the same on every platform and configuration. Every #include is resolved as the compiler would for the TU's
target: a quoted include relative to the including file first, then through the target's include directories in
CMake's order; an angle include through the directories only. The tests are taken from the tree (a glob). An
include that resolves to nothing is an error unless it is a standard library, system, third-party or generated
header (SYSTEM_HEADERS, THIRD_PARTY, GENERATED below). A .cpp that belongs to no target of the table is an error too
(src/ folders, TOOL_TARGETS), and so is a name in the tables below that is not in the tree. Not modelled: #if and
#ifdef (every include counts, also one inside a block comment, so the count can only be too high), a file with the
same name in two include directories beyond the first match, headers outside src/.

--build DIR reads DIR/compile_commands.json (a build with the tests on) and fails when, for a target of the table,
the compiled files, the include directories inside src/ (in order) or the use of a precompiled header (and which one,
when the build's cmake_pch.hxx can be read) differ from the table; a target in the file that the table does not know,
or a source under src/ that no target of the table compiles, is a failure too. A build without precompiled headers
skips only the precompiled-header comparison and says so. Paths are mapped by the src/ part, the source root of the
file may differ from --root. It is a cross-check of the table, never a source of numbers.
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
import collections
import json
import os
import posixpath
import re
import shlex
import shutil
import sys
import tempfile
import time

sys.dont_write_bytecode = True

HOT = 600
# A reach row passes between row - slack and row + slack + growth (see the docstring).
SLACK_MIN = 12
SLACK_PERCENT = 2
COSTS = 'src/tests/build_cost.txt'
HEADER_EXT = ('.h', '.hpp', '.hxx', '.inc', '.inl')
INCLUDE_RE = re.compile(r'^\s*#\s*include\s*([<"])([^">]+)[">]', re.M)
KINDS = ('tus', 'pch', 'includes', 'reach')
TUS = ('tus', '-')

G = 'src/game'
S = 'src/shared'

# The umbrella headers whose include count is held.
UMBRELLAS = ('src/game/Harness/SpellScenario.h', 'src/game/Harness/StagedCasterScenario.h',
             'src/scripts/legacy/include/precompiled.h')

# Sources the model follows the CI build in not compiling, with the reason.
SKIPPED_SOURCES = {
    'src/tests/GracefulCloseTest.cpp': 'the socket tests, WITH_NET_TESTS, never in CI',
    'src/tests/NetworkStressTest.cpp': 'the socket tests, WITH_NET_TESTS, never in CI',
    'src/scripts/legacy/pch.cpp': 'the source CMake generates for the precompiled header of the legacy scripts',
}

# Sources the model compiles (the union of the platforms and options CI builds) that a build on one platform or
# without the option does not: a prefix or a file, with the reason. --build does not count their absence.
PLATFORM_SOURCES = {
    'src/shared/Win/': 'Windows only',
    'src/shared/net/uring/': 'the option MANGOS_USE_IO_URING',
    'src/tools/mep/ExtractorGui.cpp': 'the Windows GUI of the extractor',
}

# The sources of src/tools and src/realmd/Tests, by the executable that compiles them. A new source there is added here.
TOOL_TARGETS = {
    'mep': ('src/tools/mep/mep.cpp', 'src/tools/mep/Extractor.cpp', 'src/tools/mep/ExtractorConsole.cpp',
            'src/tools/mep/ExtractorGui.cpp', 'src/tools/mep/MintMain.cpp', 'src/tools/mep/patch/PatchMain.cpp'),
    'keymint': ('src/tools/mep/KeyMint.cpp',),
    'extractor_client': ('src/tools/mep/client/AdtParser.cpp', 'src/tools/mep/client/M2Parser.cpp',
                         'src/tools/mep/client/WdtParser.cpp', 'src/tools/mep/client/WmoParser.cpp'),
    'extractor_data': ('src/tools/mep/client/ModelLoaders.cpp', 'src/tools/mep/client/MpqTileSource.cpp',
                       'src/tools/mep/nav/NavMeshBuilder.cpp'),
    'extractor_mpq': ('src/tools/mep/client/StormLibArchive.cpp',),
    'client_patcher': ('src/tools/mep/patch/PeImage.cpp', 'src/tools/mep/patch/ClientFile.cpp',
                       'src/tools/mep/patch/Patch.cpp', 'src/tools/mep/patch/SecretFile.cpp',
                       'src/tools/mep/patch/Targets.cpp'),
    'check': ('src/tools/height-check/HeightCheck.cpp',),
    'loadtest': tuple('src/tools/loadtest/src/%s.cpp' % n for n in (
        'LoadTest', 'Framing', 'Socket', 'SyntheticClient', 'TimeSync', 'Walker', 'Control', 'AckEngine', 'Replay')),
    'realmd_client_locale_tests': ('src/realmd/Tests/ClientLocaleTests.cpp',),
    'realmd_auth_protocol_tests': ('src/realmd/Tests/AuthProtocolGuardTests.cpp',),
    'realmd_realm_snapshot_tests': ('src/realmd/Tests/RealmSnapshotTests.cpp',),
    'realmd_client_build_policy_tests': ('src/realmd/Tests/ClientBuildPolicyTests.cpp',),
    'realmd_patch_safety_tests': ('src/realmd/Tests/PatchSafetyTests.cpp',),
}

# A source that a further target compiles again, besides the target of its folder.
EXTRA_COMPILES = {
    'src/shared/DataStores/DBCFileLoader.cpp': ('extractor_data',),
    'src/shared/Console/ConsoleUI.cpp': ('mep',),
    'src/shared/Console/Terminal.cpp': ('mep',),
    'src/realmd/Auth/ClientLocale.cpp': ('realmd_client_locale_tests',),
    'src/realmd/Auth/AuthProtocolGuard.cpp': ('realmd_auth_protocol_tests',),
    'src/realmd/Auth/AuthResultPolicy.cpp': ('realmd_client_build_policy_tests',),
    'src/realmd/Realm/ClientBuildPolicy.cpp': ('realmd_client_build_policy_tests',),
    'src/realmd/Auth/PatchPolicy.cpp': ('realmd_patch_safety_tests',),
    'src/realmd/Auth/PatchArtifact.cpp': ('realmd_patch_safety_tests',),
    'src/realmd/Auth/Srp6.cpp': ('mangos_tests',),
    'src/tools/loadtest/src/Framing.cpp': ('mangos_tests',),
    'src/tools/loadtest/src/TimeSync.cpp': ('mangos_tests',),
    'src/tools/loadtest/src/Walker.cpp': ('mangos_tests',),
    'src/tools/loadtest/src/Control.cpp': ('mangos_tests',),
    'src/tools/loadtest/src/AckEngine.cpp': ('mangos_tests',),
    'src/tools/loadtest/src/Replay.cpp': ('mangos_tests',),
}

# The crypto oracle's include directory is added to the test binary on x86-64 Linux.
ORACLE_DIRS = ['src/tests/oracle/s2n-bignum/include']

# Includes that resolve to nothing in the tree and are not errors.
STD_PREFIXES = ('arpa/', 'netinet/', 'sys/')
SYSTEM_HEADERS = frozenset((
    'arm_neon.h', 'assert.h', 'bcrypt.h', 'commctrl.h', 'commdlg.h', 'cpuid.h', 'ctype.h', 'dbghelp.h', 'errno.h',
    'execinfo.h', 'fcntl.h', 'float.h', 'immintrin.h', 'intrin.h', 'inttypes.h', 'io.h', 'liburing.h', 'limits.h',
    'locale.h', 'math.h', 'mswsock.h', 'netdb.h', 'olectl.h', 'poll.h', 'process.h', 'psapi.h', 'pthread.h',
    'setjmp.h', 'shlobj.h', 'signal.h', 'stdarg.h', 'stddef.h', 'stdint.h', 'stdio.h', 'stdlib.h', 'string.h',
    'tchar.h', 'termios.h', 'time.h', 'tlhelp32.h', 'unistd.h', 'wchar.h', 'windows.h', 'winsock2.h', 'winsvc.h',
    'ws2tcpip.h'))
THIRD_PARTY = frozenset(('StormLib.h', 'mysql.h', 'zlib.h', 'utf8.h', 's2n-bignum.h', 'Recast.h'))
THIRD_PARTY_PREFIXES = ('Detour',)
GENERATED = frozenset(('BuildInfo.h', 'HarnessScenarioFiles.inc'))
GENERATED_SUFFIX = 'ScriptFiles.inc'
EXTERNAL_HINT = 'add it to SYSTEM_HEADERS, THIRD_PARTY or GENERATED in reach_gate.py if it is not ours'


def is_external(form, name):
    """True for an include that is allowed to resolve to nothing in the tree."""
    base = name.rsplit('/', 1)[-1]
    if 'dep/' in name.replace('\\', '/') and '../' in name:
        return True
    if base in GENERATED or base.endswith(GENERATED_SUFFIX):
        return True
    if base in THIRD_PARTY or base.startswith(THIRD_PARTY_PREFIXES):
        return True
    if form == '<':
        if '.' not in name and '/' not in name:
            return True
        return name in SYSTEM_HEADERS or name.startswith(STD_PREFIXES)
    return False


class Table(object):
    """dirs {target: include directories in CMake's order}, pch {target: PCH header}, tus [(cpp, target)].

    skipped is the set of sources the build does not compile; problems are what stops the table from being built."""

    def __init__(self, dirs, pch, tus, skipped=(), problems=()):
        self.dirs = dict((t, tuple(d)) for t, d in dirs.items())
        self.pch = dict(pch)
        self.tus = sorted(set(tus), key=lambda x: (x[1], x[0]))
        self.skipped = frozenset(skipped)
        self.problems = list(problems)


def _dedup(seq):
    seen, out = set(), []
    for x in seq:
        if x not in seen:
            seen.add(x)
            out.append(x)
    return out


def real_table(files):
    """The target table for the files under src/ (relative paths, '/' separators)."""
    shared = [S] + ['%s/%s' % (S, d) for d in (
        'Auth', 'Common', 'Config', 'Console', 'DataStores', 'Database', 'Linux', 'LockedQueue', 'Log',
        'Threading', 'Time', 'Utilities', 'Utilities/LinkedReference', 'Win', 'Dynamic', 'GameSystem',
        'Platform', 'Policies')]
    player_sub = ('achievements', 'combat', 'interaction', 'inventory', 'persistence', 'pets', 'pvp', 'quests',
                  'social', 'spells', 'talents', 'world')
    domain_dirs = [G, G + '/ai', G + '/combat', G + '/economy', G + '/entities', G + '/entities/motion',
                   G + '/entities/player'] + ['%s/entities/player/%s' % (G, d) for d in player_sub] + [
                   G + '/maps', G + '/pvp/battleground', G + '/pvp/outdoor', G + '/social']
    mep_dirs = ['src/tools/mep', 'src/tools/mep/client', S, G]

    inc = {}
    inc['mangos_crypto'] = _dedup([S])
    inc['terrain'] = _dedup([S])
    inc['shared'] = _dedup(shared)
    inc['shared_db'] = inc['shared']
    inc['proto'] = _dedup(['src/proto'] + inc['shared'] + inc['mangos_crypto'])
    inc['motion'] = _dedup(['src/motion'] + inc['proto'])
    inc['persistence'] = _dedup([G] + inc['shared_db'])
    inc['data'] = _dedup([G, G + '/data/dbc', G + '/data/world'] + inc['persistence'])
    inc['domain'] = _dedup(domain_dirs + inc['data'] + inc['persistence'] + inc['terrain'] + inc['shared_db']
                           + inc['motion'])
    inc['session'] = _dedup([G, G + '/session'] + inc['domain'] + inc['proto'])
    inc['scripts'] = _dedup(['src/scripts', G + '/ChatCommands', G + '/dbscripts'] + inc['session'])
    inc['scripts_legacy'] = _dedup(['src/scripts/legacy', 'src/scripts/legacy/base', 'src/scripts/legacy/include']
                                   + inc['scripts'])
    inc['world'] = _dedup([G, G + '/AuctionHouseBot', G + '/Harness', G + '/app'] + inc['scripts'] + inc['session']
                          + inc['domain'] + inc['data'] + inc['persistence'] + inc['terrain'] + inc['shared_db']
                          + inc['proto'] + inc['motion'])
    inc['mangosd'] = _dedup(['src/mangosd'] + inc['world'] + inc['proto'] + inc['scripts'] + inc['scripts_legacy'])
    inc['realmd'] = _dedup(['src/realmd'] + inc['shared_db'] + inc['mangos_crypto'])
    inc['mangos_tests'] = _dedup(['src/tests', 'src/motion/movement', 'src/realmd', 'src/tools/loadtest/src']
                                 + inc['world'] + inc['scripts'] + inc['motion'] + inc['proto'] + inc['shared_db']
                                 + inc['mangos_crypto'] + mep_dirs + inc['terrain'] + ORACLE_DIRS)
    # The executables of src/tools and the realmd tests, each with its own directories.
    inc['mep'] = _dedup([S + '/Console', S, G, 'src/tools/mep', 'src/tools/mep/client',
                         'src/proto'] + [d for d in inc['shared'] if d != S + '/Console']
                        + ['src/tools/mep/patch'])
    inc['keymint'] = _dedup(['src/tools/mep', 'src/proto'] + inc['shared'])
    inc['extractor_client'] = _dedup(['src/tools/mep', 'src/tools/mep/client', S])
    inc['extractor_data'] = _dedup([S, G, 'src/tools/mep', 'src/tools/mep/client'])
    inc['extractor_mpq'] = inc['extractor_data']
    inc['client_patcher'] = _dedup(['src/tools/mep/patch', S])
    inc['check'] = _dedup([S])
    inc['loadtest'] = _dedup(['src/tools/loadtest/src', 'src/proto'] + inc['shared'])
    inc['realmd_client_locale_tests'] = ['src/realmd']
    inc['realmd_auth_protocol_tests'] = ['src/realmd']
    for name in ('realm_snapshot', 'client_build_policy', 'patch_safety'):
        inc['realmd_%s_tests' % name] = _dedup(['src/realmd'] + inc['shared'])

    pch = {'domain': G + '/pchdomain.h', 'session': G + '/pchsession.h', 'scripts': G + '/pchscripts.h',
           'scripts_legacy': 'src/scripts/legacy/pch.h', 'world': G + '/pchworld.h'}

    fileset = set(files)
    cpps = sorted(f for f in files if f.endswith('.cpp'))
    scenarios = G + '/Harness/scenarios/'
    folders = sorted(set(f.split('/')[4] for f in cpps if f.startswith(scenarios) and f.count('/') >= 5))
    for folder in folders:
        inc['harness_' + folder] = inc['world']
        pch['harness_' + folder] = G + '/pchworld.h'

    rules = [
        (S + '/Crypto/', 'mangos_crypto'), (S + '/terrain/', 'terrain'), (S + '/Database/', 'shared_db'),
        (S + '/', 'shared'), ('src/proto/', 'proto'), ('src/motion/', 'motion'), ('src/mangosd/', 'mangosd'),
        ('src/realmd/', 'realmd'), ('src/tests/', 'mangos_tests'),
        ('src/scripts/legacy/', 'scripts_legacy'), ('src/scripts/', 'scripts'),
        (G + '/ChatCommands/', 'scripts'), (G + '/dbscripts/', 'scripts'), (G + '/persistence/', 'persistence'),
        (G + '/data/', 'data'), (G + '/spells/data/', 'data'), (G + '/session/', 'session')]
    tool_of = {}
    for target, names in TOOL_TARGETS.items():
        for n in names:
            tool_of[n] = target

    def target_of(p):
        if p in tool_of:
            return tool_of[p]
        for prefix, t in rules:
            if p.startswith(prefix):
                return t
        if p.startswith(scenarios):
            folder = p.split('/')[4]
            return 'harness_' + folder if folder in folders else 'world'
        if p.startswith((G + '/Harness/', G + '/app/', G + '/AuctionHouseBot/')):
            return 'world'
        if p.startswith(G + '/'):
            return 'domain'
        return None

    problems = []
    tus = []
    unplaced = {}
    for c in cpps:
        if c in SKIPPED_SOURCES:
            continue
        t = target_of(c)
        if t is None:
            unplaced.setdefault(posixpath.dirname(c), []).append(c)
            continue
        tus.append((c, t))
        for extra in EXTRA_COMPILES.get(c, ()):
            tus.append((c, extra))
    for folder in sorted(unplaced):
        names = unplaced[folder]
        if folder.startswith('src/tools') or folder.startswith('src/realmd/Tests'):
            problems.append('%s: %d .cpp file(s) belong to no executable of the table (first: %s); add them to '
                            'TOOL_TARGETS in reach_gate.py' % (folder, len(names), names[0]))
        else:
            problems.append('%s: %d .cpp file(s) in a source folder no target of the table covers (first: %s); add '
                            'a rule for the folder to real_table() in reach_gate.py' % (folder, len(names), names[0]))
    named = list(SKIPPED_SOURCES) + list(EXTRA_COMPILES) + [n for ns in TOOL_TARGETS.values() for n in ns]
    for n in sorted(set(named)):
        if n not in fileset:
            problems.append('reach_gate.py names %s, which is not in the tree; remove or rename it there' % n)
    for prefix in sorted(PLATFORM_SOURCES):
        if not any(f.startswith(prefix) for f in files):
            problems.append('reach_gate.py names %s in PLATFORM_SOURCES, which is not in the tree; remove or rename it '
                            'there' % prefix)
    return Table(inc, pch, tus, SKIPPED_SOURCES, problems)


class Graph(object):
    """The include graph of src/ for a table: closures as bit sets, one include-directory list at a time."""

    def __init__(self, root, table):
        self.root = root
        self.table = table
        self.files = []
        src = os.path.join(root, 'src')
        for dirpath, dirnames, names in os.walk(src):
            dirnames.sort()
            for name in sorted(names):
                full = os.path.join(dirpath, name)
                self.files.append(os.path.relpath(full, root).replace(os.sep, '/'))
        self.files.sort()
        self.id = dict((f, i) for i, f in enumerate(self.files))
        self.read = 0
        self._inc = {}
        self._res = {}
        self.errors = []
        self._reported = set()
        self.includers = {}
        self.closure = {}
        self.reach = {}
        self.pch_closure = {}
        self.compute()

    def includes_of(self, rel):
        got = self._inc.get(rel)
        if got is None:
            try:
                with open(os.path.join(self.root, *rel.split('/')), encoding='utf-8', errors='replace',
                          newline='') as fh:
                    text = fh.read()
                self.read += 1
            except OSError:
                text = ''
            got = [(m.group(1), m.group(2), text.count('\n', 0, m.start(2)) + 1)
                   for m in INCLUDE_RE.finditer(text)]
            self._inc[rel] = got
        return got

    def successors(self, dirs, target, node):
        key = (dirs, node)
        got = self._res.get(key)
        if got is not None:
            return got
        rel = self.files[node]
        here = posixpath.dirname(rel)
        out = []
        for form, name, line in self.includes_of(rel):
            found = None
            if form == '"':
                cand = posixpath.normpath(posixpath.join(here, name))
                if cand in self.id:
                    found = cand
            if found is None:
                for d in dirs:
                    cand = posixpath.normpath(d + '/' + name)
                    if cand in self.id:
                        found = cand
                        break
            if found is None:
                if not is_external(form, name) and (rel, line) not in self._reported:
                    self._reported.add((rel, line))
                    self.errors.append('%s:%d: #include %s%s%s resolves to nothing through the include directories '
                                       'of %s; %s' % (rel, line, form, name, '>' if form == '<' else '"', target,
                                                      EXTERNAL_HINT))
            elif found != rel:
                out.append(self.id[found])
        got = tuple(out)
        self._res[key] = got
        return got

    def condense(self, dirs, target, roots):
        """{node: bit set of the nodes reachable by one or more includes} for the nodes reachable from roots."""
        succ = lambda v: self.successors(dirs, target, v)
        index, low, onstack, stack, comp_of, cmask = {}, {}, set(), [], {}, []
        counter = 0
        for r in roots:
            if r in index:
                continue
            index[r] = low[r] = counter
            counter += 1
            stack.append(r)
            onstack.add(r)
            work = [(r, 0)]
            while work:
                v, i = work[-1]
                s = succ(v)
                if i < len(s):
                    work[-1] = (v, i + 1)
                    w = s[i]
                    if w not in index:
                        index[w] = low[w] = counter
                        counter += 1
                        stack.append(w)
                        onstack.add(w)
                        work.append((w, 0))
                    elif w in onstack and index[w] < low[v]:
                        low[v] = index[w]
                    continue
                work.pop()
                if work:
                    u = work[-1][0]
                    if low[v] < low[u]:
                        low[u] = low[v]
                if low[v] == index[v]:
                    members = []
                    cid = len(cmask)
                    while True:
                        w = stack.pop()
                        onstack.discard(w)
                        comp_of[w] = cid
                        members.append(w)
                        if w == v:
                            break
                    m = 0
                    if len(members) > 1:
                        for w in members:
                            m |= 1 << w
                    for w in members:
                        for x in succ(w):
                            if comp_of[x] != cid:
                                m |= (1 << x) | cmask[comp_of[x]]
                    cmask.append(m)
        return dict((v, cmask[c]) for v, c in comp_of.items())

    def compute(self):
        table = self.table
        by_dirs = {}
        for cpp, target in table.tus:
            by_dirs.setdefault(table.dirs[target], []).append((cpp, target))
        for target, header in table.pch.items():
            by_dirs.setdefault(table.dirs[target], [])
        includers = {}
        counts = {}
        tu_count = 0
        for dirs in sorted(by_dirs):
            members = by_dirs[dirs]
            targets = sorted(set(t for _, t in members) | set(t for t, h in table.pch.items()
                                                              if table.dirs[t] == dirs))
            label = targets[0]
            pch_nodes = {}
            for t in targets:
                h = table.pch.get(t)
                if h is not None and h in self.id:
                    pch_nodes[t] = self.id[h]
            roots = [self.id[c] for c, _ in members if c in self.id] + sorted(pch_nodes.values())
            masks = self.condense(dirs, label, roots)
            pch_mask = {}
            for t, h in pch_nodes.items():
                pch_mask[t] = masks[h] | (1 << h)
                self.pch_closure[(t, table.pch[t])] = bin(pch_mask[t]).count('1')
            for cpp, target in members:
                if cpp not in self.id:
                    continue
                tu_count += 1
                mask = masks[self.id[cpp]] | pch_mask.get(target, 0)
                bits = bin(mask)[:1:-1]
                i = bits.find('1')
                while i >= 0:
                    counts[i] = counts.get(i, 0) + 1
                    i = bits.find('1', i + 1)
            for v in masks:
                for x in self.successors(dirs, label, v):
                    includers.setdefault(x, set()).add(v)
        self.tu_count = tu_count
        self.reach = dict((self.files[i], n) for i, n in counts.items() if self.files[i].endswith(HEADER_EXT))
        self.includers = dict((self.files[x], sorted(self.files[v] for v in vs)) for x, vs in includers.items())

    def headers(self):
        return sorted(f for f in self.files if f.endswith(HEADER_EXT))




def table_problems(root, table):
    """The directories and PCH headers the table names that are not in the tree, and what stopped the table."""
    out = list(table.problems)
    dirs = sorted(set(d for ds in table.dirs.values() for d in ds))
    for d in dirs:
        if not os.path.isdir(os.path.join(root, *d.split('/'))):
            out.append('target table: include directory %s is not in the tree' % d)
    for t in sorted(table.pch):
        if not os.path.isfile(os.path.join(root, *table.pch[t].split('/'))):
            out.append('target table: the PCH header %s of %s is not in the tree' % (table.pch[t], t))
    return out


def rows_of(graph, umbrellas, hot=HOT):
    """{(kind, key): value} for the tree."""
    rows = {TUS: graph.tu_count}
    for (target, header), n in graph.pch_closure.items():
        rows[('pch', header)] = n
    for header in umbrellas:
        if header in graph.id:
            rows[('includes', header)] = len(graph.includes_of(header))
    for header, n in graph.reach.items():
        if n > hot:
            rows[('reach', header)] = n
    return rows


def body(rows):
    lines = []
    for kind in KINDS:
        if kind == 'tus':
            if TUS in rows:
                lines.append('tus %d' % rows[TUS])
            continue
        for k in sorted(key for kd, key in rows if kd == kind):
            lines.append('%s %s %d' % (kind, k, rows[(kind, k)]))
    return ''.join(l + '\n' for l in lines)


def render(rows):
    return ('# Header reach, held by src/tests/tools/reach_gate.py (ctest build_cost); the rules are in its docstring and\n'
            '# in design/architecture.md section 10.\n'
            '#   tus <count>: the translation units (TUs) in the tree when this file was written\n'
            '#   reach <header>: TUs rebuilt when the header changes (precompiled headers on); every header over 600\n'
            '#   pch <header>: files in the closure of a precompiled header\n'
            '#   includes <header>: #include lines of an umbrella header\n'
            '# A reach passes between row - slack and row + slack + growth: slack = max(12, 2% of the row), growth = TUs\n'
            '# now minus `tus`. New source files alone never fail the gate; an include added to a header does. The\n'
            '# allowance is a leak of at most that much since this file was written, and --generate takes it back.\n'
            '# pch and includes rows are exact. --generate lowers rows (and sets `tus`) and never raises one;\n'
            '# --generate --raise writes the measured values.\n'
            + body(rows))


def parse_rows(text):
    """({(kind, key): value}, [problems]) of a costs file."""
    rows, problems = {}, []
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith('#'):
            continue
        parts = line.split()
        if parts[0] == 'tus' and len(parts) == 2 and parts[1].isdigit():
            key, value = TUS, parts[1]
        elif len(parts) == 3 and parts[0] in KINDS[1:] and parts[2].isdigit():
            key, value = (parts[0], parts[1]), parts[2]
        else:
            problems.append('row %d is malformed: %r (expected: tus <number> | pch|includes|reach <header> <number>)'
                            % (n, line))
            continue
        if key in rows:
            problems.append('row %d repeats %s' % (n, line.split()[0] if key == TUS else '%s %s' % key))
            continue
        rows[key] = int(value)
    return rows, problems


def slack(row):
    """How far a reach may sit below its row, or above it before the growth: SLACK_MIN, or SLACK_PERCENT of the row."""
    return max(SLACK_MIN, row * SLACK_PERCENT // 100)


def compare(measured, held, hot=HOT, present=None, reach=None, growth=0):
    """The problems between measured rows and the held ones.

    present(header) says whether a header exists; reach is {header: reach} for every header (default: the measured
    reach rows); growth is the TUs added since the rows were written. A reach row passes between row - slack and
    row + slack + growth. pch and includes rows are exact; the tus row is never compared."""
    if reach is None:
        reach = dict((k, v) for (kd, k), v in measured.items() if kd == 'reach')
    out = []
    for kind, key in sorted(held):
        if kind == 'tus':
            continue
        value = held[(kind, key)]
        if kind == 'reach':
            got = reach.get(key, 0)
            band = slack(value)
            if present is not None and not present(key):
                out.append('%s: row %s %d, but the header is gone; remove the row' % (key, kind, value))
            elif got <= hot - band:
                out.append('%s: reach is %d, at most %d, the row says %d; remove the row (a header joins the table '
                           'over %d)' % (key, got, hot - band, value, hot))
            elif got > value + band + growth:
                out.append(_above(key, got, value, band, growth))
            elif got < value - band:
                out.append('%s: reach is %d, below its row %d by more than the slack %d; lower the row to %d '
                           '(reach_gate.py --generate)' % (key, got, value, band, got))
            continue
        got = measured.get((kind, key))
        if got is None:
            out.append('%s: row %s %d, but it is no longer measured (the file or target is gone); remove the row'
                       % (key, kind, value))
            continue
        label = {'pch': 'closure', 'includes': 'include count'}[kind]
        if got > value:
            out.append('%s: %s is %d, above its row %d; a hot header only goes down' % (key, label, got, value))
        elif got < value:
            out.append('%s: %s is %d, below its row %d; lower the row to %d' % (key, label, got, value, got))
    for kind, key in sorted(measured):
        if kind == 'tus' or (kind, key) in held:
            continue
        got = measured[(kind, key)]
        if kind == 'reach':
            band = slack(hot)
            if got > hot + band + growth:
                out.append(_above(key, got, hot, band, growth, listed=False))
        else:
            out.append('%s: %s has no row; add "%s %s %d"' % (key, kind, kind, key, got))
    return out


def _above(key, got, row, band, growth, listed=True):
    what = 'its row %d' % row if listed else 'the %d of a header with no row' % row
    return ('%s: reach is %d, above %s + slack %d + growth %d = %d. The usual cause is an include added to a header '
            'this one is reached through. Find it: `reach_gate.py --direct %s` lists who includes it, `--measure` on '
            'those shows which grew; a header that really belongs over %d takes a row from `--generate --raise`.'
            % (key, got, what, band, growth, row + band + growth, key, HOT))


def next_rows(measured, old, growth, hot=HOT, raise_=False):
    """(rows to write, notes): --generate never raises a row on its own.

    old is {(kind, key): value} of the file being replaced, or None when there is none. A new reach row is
    min(measured, old row + growth), a header with no row counting as `hot`; pch and includes rows are
    min(measured, old row) with no growth. raise_ writes the measured values."""
    rows, notes = {}, []
    for (kind, key), m in sorted(measured.items()):
        if kind == 'tus':
            rows[(kind, key)] = m
            continue
        prev = None if old is None else old.get((kind, key))
        if raise_ or old is None:
            rows[(kind, key)] = m
            if raise_ and prev is not None and m > prev:
                notes.append('raised %s %s from %d to %d' % (kind, key, prev, m))
            elif raise_ and prev is None and old is not None and kind != 'reach':
                notes.append('added %s %s %d' % (kind, key, m))
            elif raise_ and prev is None and old is not None:
                notes.append('raised %s %s from no row to %d' % (kind, key, m))
            continue
        if prev is None:
            prev = hot if kind == 'reach' else m
        cap = prev + (growth if kind == 'reach' else 0)
        value = min(m, cap)
        if m > value:
            notes.append('%s %s: measured %d stays above the row %d (a row only rises by the %d new TUs; '
                         '--generate --raise writes %d)' % (kind, key, m, value, growth if kind == 'reach' else 0, m))
        if kind == 'reach' and value <= hot:
            continue
        rows[(kind, key)] = value
    return rows, notes


def analyse(root, table=None, umbrellas=UMBRELLAS, hot=HOT):
    """(graph, rows, problems) of a tree; problems are those that stop a measurement."""
    root = os.path.abspath(root)
    if not os.path.isdir(os.path.join(root, 'src')):
        return None, {}, ['no src/ under %s: a gate that scans nothing passes nothing' % root]
    if table is None:
        files = []
        for dirpath, dirnames, names in os.walk(os.path.join(root, 'src')):
            for name in names:
                files.append(os.path.relpath(os.path.join(dirpath, name), root).replace(os.sep, '/'))
        table = real_table(files)
    problems = table_problems(root, table)
    if not table.tus:
        problems.append('no translation unit under %s/src: a gate that scans nothing passes nothing' % root)
        return None, {}, problems
    graph = Graph(root, table)
    problems += sorted(graph.errors)
    if graph.tu_count == 0 or graph.read == 0:
        problems.append('read no file under %s/src: a gate that scans nothing passes nothing' % root)
    return graph, rows_of(graph, umbrellas, hot), problems


def _split_command(entry):
    if 'arguments' in entry:
        return [str(a) for a in entry['arguments']]
    cmd = entry.get('command', '')
    if re.search(r'[A-Za-z]:\\', cmd):
        return [t.replace('"', '') for t in re.findall(r'(?:[^\s"]|"[^"]*")+', cmd)]
    return shlex.split(cmd)


def _norm(p):
    q = p.replace('\\', '/')
    return posixpath.normpath(q) if q else q


def _absolute(q):
    return q.startswith('/') or re.match(r'[A-Za-z]:/', q) is not None


INCLUDE_FLAGS = ('-isystem', '-external:I', '-I', '/I')


def cross_check(table, build_dir):
    """(problems, notes) between the table and DIR/compile_commands.json.

    Compares, per target of the table, the compiled files, the include directories inside src/ in order, and whether
    the target force-includes a precompiled header (and which one, when the build's cmake_pch.hxx can be read)."""
    path = os.path.join(build_dir, 'compile_commands.json')
    if not os.path.isfile(path):
        return ['%s does not exist; configure the build with -DCMAKE_EXPORT_COMPILE_COMMANDS=ON' % path], []
    try:
        with open(path, encoding='utf-8') as fh:
            entries = json.load(fh)
    except ValueError:
        return ['%s is not a JSON file' % path], []
    if not isinstance(entries, list) or not [e for e in entries if isinstance(e, dict) and 'file' in e]:
        return ['%s holds no compile command: an empty or foreign file' % path], []
    entries = [e for e in entries if isinstance(e, dict) and 'file' in e]

    def absolute(e, p):
        q = _norm(p)
        return q if _absolute(q) else _norm(_norm(e.get('directory', build_dir)) + '/' + q)

    roots = collections.Counter()
    for e in entries:
        f = absolute(e, e['file'])
        i = f.find('/src/')
        if i >= 0:
            roots[f[:i]] += 1
    if not roots:
        return ['%s has no source under a src/ folder: a foreign file' % path], []
    source_root = sorted(roots.items(), key=lambda kv: (-kv[1], kv[0]))[0][0]

    def inside(e, p):
        q = absolute(e, p)
        if q == source_root + '/src':
            return 'src'
        if q.startswith(source_root + '/src/'):
            return q[len(source_root) + 1:]
        return None

    problems, unknown = [], {}
    files, seqs, pchs = {}, {}, {}
    used = 0
    for e in entries:
        rel = inside(e, e['file'])
        if rel is None or not rel.endswith('.cpp') or rel in table.skipped:
            continue
        args = _split_command(e)
        out = e.get('output', '')
        pch = None
        dirs = []
        i = 0
        while i < len(args):
            a = args[i]
            if a in ('-o', '/Fo') and i + 1 < len(args):
                out = args[i + 1]
            elif a.startswith('/Fo') and len(a) > 3:
                out = a[3:]
            elif a in ('-include', '/FI') and i + 1 < len(args):
                if posixpath.basename(_norm(args[i + 1])).startswith('cmake_pch'):
                    pch = absolute(e, args[i + 1])
                i += 1
            else:
                val = None
                for flag in INCLUDE_FLAGS:
                    if a == flag and i + 1 < len(args):
                        val = args[i + 1]
                        i += 1
                        break
                    if a.startswith(flag) and len(a) > len(flag):
                        val = a[len(flag):]
                        break
                if val is not None:
                    d = inside(e, val)
                    if d is not None:
                        dirs.append(d)
            i += 1
        m = re.search(r'([A-Za-z0-9_]+)\.dir[\\/]', out.replace('\\', '/') + '/')
        name = m.group(1) if m else ''
        if name not in table.dirs:
            unknown.setdefault(name or '?', rel)
            continue
        used += 1
        files.setdefault(name, set()).add(rel)
        seqs.setdefault(name, set()).add(tuple(_dedup(dirs)))
        if pch is not None:
            pchs.setdefault(name, (pch, _norm(e.get('directory', build_dir))))
    if used == 0 and not unknown:
        return ['%s has no .cpp compile command under src/ for a target of the table: a foreign file' % path], []
    for name in sorted(unknown):
        problems.append('compile_commands.json: target %s (first source %s) is not in the table; add its include '
                        'directories and its sources to real_table() and TOOL_TARGETS in reach_gate.py'
                        % (name, unknown[name]))

    want = {}
    for cpp, target in table.tus:
        want.setdefault(target, set()).add(cpp)
    placed = set()
    for t in want:
        placed |= want[t]
    for target in sorted(want):
        if target not in files:
            problems.append('%s: the build has no compile command for this target (is it configured with the tests '
                            'on?)' % target)
            continue
        for f in sorted(f for f in want[target] - files[target] if not f.startswith(tuple(PLATFORM_SOURCES))):
            problems.append('%s: the table compiles %s, the build does not' % (target, f))
        for f in sorted(files[target] - want[target]):
            problems.append('%s: the build compiles %s, the table does not; it belongs to no source rule of the '
                            'table (add it to real_table() or TOOL_TARGETS in reach_gate.py)' % (target, f))
        table_dirs = list(table.dirs[target])
        for seq in sorted(seqs[target]):
            if list(seq) == table_dirs:
                continue
            for d in sorted(set(table_dirs) - set(seq)):
                problems.append('%s: the table has include directory %s, the build does not' % (target, d))
            for d in sorted(set(seq) - set(table_dirs)):
                problems.append('%s: the build has include directory %s, the table does not' % (target, d))
            if set(seq) == set(table_dirs):
                k = [j for j in range(len(seq)) if seq[j] != table_dirs[j]][0]
                problems.append('%s: the include directories differ in order from position %d: the table has %s, '
                                'the build has %s' % (target, k + 1, table_dirs[k], seq[k]))
    problems = _dedup(problems)

    notes = []
    if not pchs:
        notes.append('precompiled headers not compared: no target of this build uses one')
    else:
        read = 0
        for target in sorted(want):
            if target not in files:
                continue
            in_table = table.pch.get(target)
            if target in pchs and in_table is None:
                problems.append('%s: the build force-includes a precompiled header, the table has none for it (add it '
                                'to pch in real_table())' % target)
            elif target not in pchs and in_table is not None:
                problems.append('%s: the table uses the precompiled header %s, the build compiles without one'
                                % (target, in_table))
            elif target in pchs:
                hxx, base = pchs[target]
                rel = hxx[len(base) + 1:] if hxx.startswith(base + '/') else None
                local = os.path.join(build_dir, *rel.split('/')) if rel else None
                if local and os.path.isfile(local):
                    with open(local, encoding='utf-8', errors='replace') as fh:
                        m = INCLUDE_RE.search(fh.read())
                    if m:
                        q = _norm(m.group(2))
                        q = q if q.startswith('src/') else (
                            q[len(source_root) + 1:] if q.startswith(source_root + '/') else q)
                        read += 1
                        if q != in_table:
                            problems.append('%s: the build includes %s as its precompiled header, the table has %s'
                                            % (target, q, in_table))
        notes.append('precompiled headers compared for %d targets (which header read for %d)'
                     % (len(pchs), read))
    notes.insert(0, '%d compile commands of %d targets under src/: files, include directories in order'
                 % (used, len(files)))
    return problems, notes


def resolve_headers(graph, names):
    out, problems = [], []
    for name in names:
        n = name.replace('\\', '/')
        if n in graph.id:
            out.append(n)
            continue
        hits = [f for f in graph.files if f.endswith('/' + n)]
        if len(hits) == 1:
            out.append(hits[0])
        elif hits:
            problems.append('%s is ambiguous: %s' % (name, ', '.join(hits)))
        else:
            problems.append('%s is not under src/' % name)
    return out, problems


def check(root, costs=None, build=None, out=print, table=None, umbrellas=UMBRELLAS, hot=HOT):
    start = time.time()
    root = os.path.abspath(root)
    costs = costs or os.path.join(root, *COSTS.split('/'))
    graph, rows, problems = analyse(root, table, umbrellas, hot)
    growth = 0
    if os.path.isfile(costs):
        with open(costs, encoding='utf-8', newline='') as fh:
            held, bad = parse_rows(fh.read())
        problems += bad
        if TUS not in held:
            problems.append('%s has no tus row; run --generate --raise' % costs)
        elif graph is not None:
            growth = max(0, graph.tu_count - held[TUS])
    else:
        held = {}
        problems.append('%s does not exist; run --generate' % costs)
    notes = []
    if graph is not None:
        problems += compare(rows, held, hot, present=lambda h: h in graph.id, reach=graph.reach, growth=growth)
        if build is not None:
            more, notes = cross_check(graph.table, build)
            problems += more
    for p in problems:
        out('BuildCost: ' + p)
    if problems:
        return 1
    out('BuildCost OK: %d headers over %d, %d PCH closures, %d umbrellas, %d TUs (growth %d, slack %d at 2,000), '
        '%d files read, %.1fs%s'
        % (sum(1 for k in rows if k[0] == 'reach'), hot, sum(1 for k in rows if k[0] == 'pch'),
           sum(1 for k in rows if k[0] == 'includes'), graph.tu_count, growth, slack(2000), graph.read,
           time.time() - start, '; build ' + build + ' compared: ' + '; '.join(notes) if build is not None else ''))
    return 0


def generate(root, costs=None, out=print, raise_=False, table=None, umbrellas=UMBRELLAS, hot=HOT):
    start = time.time()
    root = os.path.abspath(root)
    costs = costs or os.path.join(root, *COSTS.split('/'))
    graph, rows, problems = analyse(root, table, umbrellas, hot)
    for p in problems:
        out('BuildCost: ' + p)
    if problems:
        return 1
    old, growth = None, 0
    if os.path.isfile(costs):
        with open(costs, encoding='utf-8', newline='') as fh:
            old, bad = parse_rows(fh.read())
        for b in bad:
            out('BuildCost: ' + b)
        if bad:
            return 1
        growth = max(0, graph.tu_count - old.get(TUS, graph.tu_count))
    new, notes = next_rows(rows, old, growth, hot, raise_)
    for n in notes:
        out('BuildCost: ' + n)
    with open(costs, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write(render(new))
    above = sum(1 for n in notes if 'stays above' in n)
    out('BuildCost: wrote %d rows to %s in %.1fs (growth %d TUs)%s'
        % (len(new), costs, time.time() - start, growth,
           '; %d row(s) stay below the measured value (--generate --raise writes it)' % above if above else ''))
    return 0


def self_test():
    failures = []

    def tree(files):
        root = tempfile.mkdtemp(prefix='reach_gate_')
        for rel, text in files.items():
            path = os.path.join(root, *rel.split('/'))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'w', encoding='utf-8', newline='') as fh:
                fh.write(text)
        return root

    def mini(files, tus, dirs=None, pch=None):
        t = Table(dirs or {'app': ('src/app', 'src/lib'), 'lib': ('src/lib',)}, pch or {}, tus)
        root = tree(files)
        try:
            graph = Graph(root, t)
            return dict(graph.reach), dict(graph.pch_closure), list(graph.errors), graph
        finally:
            shutil.rmtree(root, ignore_errors=True)

    def eq(label, got, want):
        if got != want:
            failures.append('%s: got %r, expected %r' % (label, got, want))

    def has(label, lines, needle):
        if not any(needle in l for l in lines):
            failures.append('%s: no line holds %r in %r' % (label, needle, lines))

    class Slack(object):
        """No slack inside the block, for fixtures that count single TUs."""
        def __enter__(self):
            self.saved = globals()['SLACK_MIN'], globals()['SLACK_PERCENT']
            globals()['SLACK_MIN'] = globals()['SLACK_PERCENT'] = 0

        def __exit__(self, *exc):
            globals()['SLACK_MIN'], globals()['SLACK_PERCENT'] = self.saved

    # ---- the include graph
    base = {'src/lib/a.h': '#pragma once\n', 'src/lib/b.h': '#include "a.h"\n',
            'src/app/x.cpp': '#include "b.h"\n', 'src/app/y.cpp': '#include <a.h>\n',
            'src/lib/z.cpp': '#include "a.h"\n'}
    tus = [('src/app/x.cpp', 'app'), ('src/app/y.cpp', 'app'), ('src/lib/z.cpp', 'lib')]
    reach, pchs, errors, _ = mini(base, tus)
    eq('reach of a leaf through a chain', reach.get('src/lib/a.h'), 3)
    eq('reach of the middle header', reach.get('src/lib/b.h'), 1)
    eq('no errors on a clean tree', errors, [])

    reach, _, errors, _ = mini(dict(base, **{'src/lib/a.h': '#include "b.h"\n'}), tus)
    eq('an include cycle keeps both headers reached', (reach.get('src/lib/a.h'), reach.get('src/lib/b.h')), (3, 3))

    files = dict(base, **{'src/lib/p.h': '#include "a.h"\n#include "c.h"\n', 'src/lib/c.h': '\n'})
    reach, pchs, errors, _ = mini(files, tus, pch={'app': 'src/lib/p.h'})
    eq('a PCH reaches every TU of its target', (reach.get('src/lib/c.h'), reach.get('src/lib/p.h')), (2, 2))
    eq('a PCH closure counts the PCH itself', pchs, {('app', 'src/lib/p.h'): 3})
    eq('a header the PCH includes reaches the other target only through its own includes', reach.get('src/lib/a.h'), 3)

    # a quoted include looks in the includer's directory first even when it is last in the search path; an angle
    # include skips that directory
    files = {'src/app/h.h': '', 'src/lib/h.h': '', 'src/app/own.cpp': '#include "h.h"\n',
             'src/lib/other.cpp': '#include "h.h"\n', 'src/app/ang.cpp': '#include <h.h>\n'}
    reach, _, _, _ = mini(files, [('src/app/own.cpp', 'app'), ('src/lib/other.cpp', 'lib'),
                                  ('src/app/ang.cpp', 'app')],
                          dirs={'app': ('src/lib', 'src/app'), 'lib': ('src/lib',)})
    eq('quoted include prefers the includer directory, an angle include takes the first directory',
       (reach.get('src/app/h.h'), reach.get('src/lib/h.h')), (1, 2))

    _, _, errors, _ = mini({'src/app/x.cpp': '#include "gone.h"\n'}, [('src/app/x.cpp', 'app')])
    eq('an unresolved quoted include is an error', len(errors), 1)
    has('the error says where to extend the lists', errors, 'SYSTEM_HEADERS')
    _, _, errors, _ = mini({'src/app/x.cpp': '#include <vector>\n#include <sys/socket.h>\n#include <mysql.h>\n'
                                             '#include "BuildInfo.h"\n#include "MageScriptFiles.inc"\n'
                                             '#include "zlib.h"\n#include <windows.h>\n#include <signal.h>\n'
                                             '#include <assert.h>\n#include <time.h>\n#include <stdint.h>\n'
                                             '#include <stddef.h>\n#include <limits.h>\n#include <ctype.h>\n'
                                             '#include <float.h>\n#include <pthread.h>\n#include <execinfo.h>\n'
                                             '#include <arm_neon.h>\n'},
                           [('src/app/x.cpp', 'app')])
    eq('standard, system, third-party and generated includes are not errors', errors, [])
    _, _, errors, _ = mini({'src/app/x.cpp': '#include <gone.h>\n#include <boost/asio.hpp>\n'},
                           [('src/app/x.cpp', 'app')])
    eq('an unknown angle header is an error', len(errors), 2)

    _, _, _, graph = mini(base, tus)
    eq('direct includers', graph.includers.get('src/lib/a.h'), ['src/app/y.cpp', 'src/lib/b.h', 'src/lib/z.cpp'])

    # ---- the target table from a file list
    named = set(SKIPPED_SOURCES) | set(EXTRA_COMPILES) | set(n for ns in TOOL_TARGETS.values() for n in ns)
    known = sorted(named | set([p + 'x.cpp' for p in PLATFORM_SOURCES if p.endswith('/')])
                   | set(p for p in PLATFORM_SOURCES if p.endswith('.cpp'))
                   | set(['src/game/Entity.cpp', 'src/tests/AaaTest.cpp', 'src/tests/spells/mage/BbbTest.cpp',
                          'src/realmd/Auth/Srp6.cpp', 'src/shared/Common/c.cpp']))
    t = real_table(known)
    eq('a consistent file list has no table problem', t.problems, [])
    placed = dict((c, [] ) for c, _ in t.tus)
    for c, target in t.tus:
        placed[c].append(target)
    eq('a test anywhere under src/tests is a test source',
       (placed['src/tests/AaaTest.cpp'], placed['src/tests/spells/mage/BbbTest.cpp']),
       (['mangos_tests'], ['mangos_tests']))
    eq('the net tests and the PCH source are not compiled',
       [c for c in SKIPPED_SOURCES if c in placed], [])
    eq('Srp6 compiles in realmd and in the test binary', sorted(placed['src/realmd/Auth/Srp6.cpp']),
       ['mangos_tests', 'realmd'])
    eq('a source of the platform tables is in the model', placed.get('src/shared/Win/x.cpp'), ['shared'])
    eq('a loadtest source is in loadtest and in the test binary', sorted(placed['src/tools/loadtest/src/Walker.cpp']),
       ['loadtest', 'mangos_tests'])
    t2 = real_table(known + ['src/newlib/a%d.cpp' % i for i in range(60)])
    eq('60 sources in a new folder are one problem', len(t2.problems), 1)
    has('the problem names the folder and where to add it', t2.problems, 'src/newlib: 60 .cpp')
    has('the problem names real_table', t2.problems, 'real_table()')
    t3 = real_table(known + ['src/tools/new/x.cpp'])
    has('a new tool source names TOOL_TARGETS', t3.problems, 'TOOL_TARGETS')
    t4 = real_table([k for k in known if k != 'src/tools/mep/mep.cpp'])
    has('a named file that is gone is a problem', t4.problems, 'names src/tools/mep/mep.cpp, which is not in the tree')
    t5 = real_table([k for k in known if not k.startswith('src/shared/Win/')])
    has('a platform prefix with no file is a problem', t5.problems, 'src/shared/Win/ in PLATFORM_SOURCES')
    t6 = real_table(known + ['src/game/Harness/scenarios/zz/A.cpp'])
    eq('a new scenario folder is a target with the world PCH',
       (t6.pch.get('harness_zz'), ('src/game/Harness/scenarios/zz/A.cpp', 'harness_zz') in t6.tus),
       ('src/game/pchworld.h', True))

    # ---- the limits of a reach row
    eq('slack of a small row', slack(100), 12)
    eq('slack at the switch', (slack(600), slack(649), slack(650)), (12, 12, 13))
    eq('slack of a large row', slack(2013), 40)
    held = {('reach', 'a.h'): 2000, ('reach', 'b.h'): 2000, ('reach', 'c.h'): 2000, ('reach', 'd.h'): 2000,
            ('reach', 'e.h'): 2000, ('pch', 'p.h'): 5, ('includes', 'u.h'): 3, ('reach', 'old.h'): 700,
            ('reach', 'low.h'): 610, ('reach', 'edge.h'): 610, TUS: 5000}
    reach = {'a.h': 2040, 'b.h': 2041, 'c.h': 1960, 'd.h': 1959, 'e.h': 2000, 'low.h': 588, 'edge.h': 598,
             'new.h': 650, 'near.h': 612, 'far.h': 613}
    measured = dict((('reach', k), v) for k, v in reach.items() if v > 600)
    measured.update({('pch', 'p.h'): 5, ('includes', 'u.h'): 3, TUS: 5000})
    got = compare(measured, held, present=lambda h: h != 'old.h', reach=reach)
    text = ' | '.join(got)
    for needle in ('b.h: reach is 2041, above its row 2000 + slack 40 + growth 0 = 2040',
                   'd.h: reach is 1959, below its row 2000 by more than the slack 40; lower the row to 1959',
                   'low.h: reach is 588, at most 588, the row says 610; remove the row',
                   'far.h: reach is 613, above the 600 of a header with no row + slack 12 + growth 0 = 612',
                   'old.h: row reach 700, but the header is gone'):
        if needle not in text:
            failures.append('compare: missing %r in %s' % (needle, text))
    eq('compare: the edges pass, one past either edge fails, and so do the gone, low and unlisted rows', len(got), 6)
    for quiet in ('a.h', 'c.h', 'e.h', 'edge.h', 'near.h', 'tus'):
        if any(g.startswith(quiet + ':') for g in got):
            failures.append('compare: %s sits inside its limits and must pass: %s' % (quiet, text))
    has('the growth message says the usual cause and how to find it', got, 'an include added to a header')
    has('the growth message names --direct', got, 'reach_gate.py --direct b.h')
    eq('compare is silent when equal', compare(measured, dict(measured)), [])

    # growth: a new source file raises a reach by at most one, so the upper limit rises by the TUs added
    reach = {'a.h': 2065, 'b.h': 2066, 'near.h': 637, 'far.h': 638, 'c.h': 1960, 'd.h': 1959}
    held = dict((('reach', k + '.h'), 2000) for k in 'abcd')
    measured = dict((('reach', k), v) for k, v in reach.items() if v > 600)
    got = compare(measured, held, reach=reach, growth=25)
    eq('growth moves the upper edge only: 2065 passes, 2066 fails', [g.split(':')[0] for g in got],
       ['b.h', 'd.h', 'far.h'])
    has('the growth is printed in the message', got, 'growth 25 = 2065')
    eq('a row never falls by growth', len(compare({('reach', 'x.h'): 1960}, {('reach', 'x.h'): 2000},
                                                  reach={'x.h': 1959}, growth=500)), 1)
    eq('an include count that moves fails', len(compare({('includes', 'u.h'): 4}, {('includes', 'u.h'): 3},
                                                        growth=50)), 1)
    eq('an include count that drops fails', len(compare({('includes', 'u.h'): 2}, {('includes', 'u.h'): 3})), 1)
    eq('a PCH closure that moves by one fails, growth or not',
       len(compare({('pch', 'p.h'): 6}, {('pch', 'p.h'): 5}, growth=50)), 1)
    eq('a PCH closure that drops by one fails', len(compare({('pch', 'p.h'): 4}, {('pch', 'p.h'): 5})), 1)
    eq('a PCH row that is missing fails', len(compare({('pch', 'p.h'): 5}, {})), 1)
    eq('an includes row that is missing fails', len(compare({('includes', 'u.h'): 5}, {})), 1)
    eq('a held pch row that is no longer measured fails', len(compare({}, {('pch', 'p.h'): 5})), 1)

    # ---- rows file
    rows, problems = parse_rows('# c\nreach a.h 10\nreach a.h 11\nbogus a.h 1\nreach b.h x\nreach b.h\n\npch p.h 3\n'
                                'tus 7\ntus 8\ntus x\n')
    eq('parse keeps the first of a duplicate', rows, {('reach', 'a.h'): 10, ('pch', 'p.h'): 3, TUS: 7})
    eq('parse names the duplicates and the malformed rows', len(problems), 6)
    eq('render and parse round trip', parse_rows(render(rows)), (rows, []))
    eq('render is sorted and stable', render({('reach', 'b.h'): 2, ('reach', 'a.h'): 1, TUS: 3}),
       render({('reach', 'a.h'): 1, ('reach', 'b.h'): 2, TUS: 3}))
    eq('the tus row comes first', body({('reach', 'a.h'): 1, TUS: 3}), 'tus 3\nreach a.h 1\n')

    # ---- --generate never raises a row on its own
    old = {('reach', 'U.h'): 2013, ('pch', 'p.h'): 5, ('includes', 'u.h'): 3, TUS: 2000}
    new, notes = next_rows({('reach', 'U.h'): 2043, ('pch', 'p.h'): 5, ('includes', 'u.h'): 3, TUS: 2000}, old, 0)
    eq('without growth a measured rise is not written', new[('reach', 'U.h')], 2013)
    has('the rise that stays is printed', notes, 'measured 2043 stays above the row 2013')
    new, notes = next_rows({('reach', 'U.h'): 2051, TUS: 2038}, old, 38)
    eq('a row rises by the growth and no more', new[('reach', 'U.h')], 2051)
    new, notes = next_rows({('reach', 'U.h'): 2081, TUS: 2038}, old, 38)
    eq('growth caps the rise', new[('reach', 'U.h')], 2051)
    new, notes = next_rows({('reach', 'U.h'): 1900, TUS: 2000}, old, 0)
    eq('a lower measure is written exactly', new[('reach', 'U.h')], 1900)
    new, notes = next_rows({('reach', 'U.h'): 2200, ('pch', 'p.h'): 9, ('includes', 'u.h'): 8, TUS: 2000}, old, 0,
                           raise_=True)
    eq('--raise writes the measured values', (new[('reach', 'U.h')], new[('pch', 'p.h')], new[('includes', 'u.h')]),
       (2200, 9, 8))
    eq('--raise prints each raise', len([n for n in notes if n.startswith('raised')]), 3)
    new, notes = next_rows({('pch', 'p.h'): 9, ('includes', 'u.h'): 8, TUS: 2000}, old, 50)
    eq('pch and includes rows never rise, growth or not', (new[('pch', 'p.h')], new[('includes', 'u.h')]), (5, 3))
    new, notes = next_rows({('reach', 'N.h'): 700, TUS: 2010}, old, 0)
    eq('a header with no row counts as 600: no row is written', ('reach', 'N.h') in new, False)
    new, notes = next_rows({('reach', 'N.h'): 700, TUS: 2010}, old, 30)
    eq('a header with no row rises from 600 by the growth', new.get(('reach', 'N.h')), 630)
    new, notes = next_rows({('reach', 'N.h'): 700, TUS: 2010}, None, 0)
    eq('with no file every measured row is written', new.get(('reach', 'N.h')), 700)
    # the three rounds of the review: each adds an include to a header that raises U.h by 30, then generates
    held = {('reach', 'U.h'): 2013, TUS: 2000}
    rounds = []
    for i, m in enumerate((2043, 2073, 2103)):
        meas = {('reach', 'U.h'): m, TUS: 2000}
        rounds.append(len(compare(meas, held, reach={'U.h': m}, growth=0)))
        held, _ = next_rows(meas, held, 0)
    eq('three rounds of +30: the first passes in the slack, the others fail, and the row never walks',
       (rounds, held[('reach', 'U.h')]), ([0, 1, 1], 2013))
    # three rounds of 38 new TUs that include U.h: the row follows the growth and nothing else
    held = {('reach', 'U.h'): 2013, TUS: 2000}
    for i in range(3):
        tus_now = 2000 + 38 * (i + 1)
        m = held[('reach', 'U.h')] + 38
        meas = {('reach', 'U.h'): m, TUS: tus_now}
        eq('new TUs alone pass (round %d)' % (i + 1),
           compare(meas, held, reach={'U.h': m}, growth=tus_now - held[TUS]), [])
        held, _ = next_rows(meas, held, tus_now - held[TUS])
    eq('the row followed the 114 new TUs', (held[('reach', 'U.h')], held[TUS]), (2013 + 114, 2114))

    # ---- check() and generate() end to end on a mini tree, one case per source of problems
    mini_files = {'src/app/x.cpp': '#include "u.h"\n', 'src/lib/u.h': '#include "a.h"\n', 'src/lib/a.h': '',
                  'src/lib/p.h': '#include "a.h"\n'}
    mini_table = Table({'app': ('src/app', 'src/lib')}, {'app': 'src/lib/p.h'}, [('src/app/x.cpp', 'app')])
    good_rows = ('tus 1\npch src/lib/p.h 2\nincludes src/lib/u.h 1\nreach src/lib/a.h 1\nreach src/lib/p.h 1\n'
                 'reach src/lib/u.h 1\n')

    def run(rows_text, files=None, table=None, build=None):
        root = tree(dict(files or mini_files, **({} if rows_text is None else {'src/tests/build_cost.txt': rows_text})))
        lines = []
        try:
            with Slack():
                rc = check(root, build=build, out=lines.append, table=table or mini_table,
                           umbrellas=('src/lib/u.h',), hot=0)
            return rc, lines
        finally:
            shutil.rmtree(root, ignore_errors=True)

    rc, lines = run(good_rows)
    eq('mini check passes', (rc, len(lines)), (0, 1))
    has('the OK line says what it counted', lines, '1 TUs (growth 0')
    eq('check fails on a row below the measure', run(good_rows.replace('a.h 1', 'a.h 0'))[0], 1)
    eq('check fails on a row above the measure', run(good_rows.replace('a.h 1', 'a.h 2'))[0], 1)
    eq('check fails on a missing row', run(good_rows.replace('reach src/lib/a.h 1\n', ''))[0], 1)
    eq('check fails on a gone header', run(good_rows + 'reach src/lib/gone.h 5\n')[0], 1)
    eq('check fails on an unlisted pch row', run(good_rows.replace('pch src/lib/p.h 2\n', ''))[0], 1)
    eq('check fails on an unlisted includes row', run(good_rows.replace('includes src/lib/u.h 1\n', ''))[0], 1)
    rc, lines = run(good_rows + 'reach src/lib/a.h 3\n')
    eq('check fails on a repeated row and says so', (rc, any('repeats' in l for l in lines)), (1, True))
    rc, lines = run(good_rows + 'reach src/lib/a.h\n')
    eq('check fails on a malformed row and says so', (rc, any('malformed' in l for l in lines)), (1, True))
    rc, lines = run(None)
    eq('check fails when the rows file is missing', (rc, any('does not exist' in l for l in lines)), (1, True))
    rc, lines = run(good_rows.replace('tus 1\n', ''))
    eq('check fails when the tus row is missing', (rc, any('no tus row' in l for l in lines)), (1, True))
    # growth: a tree with one more TU than the file says may carry one more reach
    grown = dict(mini_files, **{'src/app/y.cpp': '#include "u.h"\n'})
    grown_table = Table({'app': ('src/app', 'src/lib')}, {'app': 'src/lib/p.h'},
                        [('src/app/x.cpp', 'app'), ('src/app/y.cpp', 'app')])
    grown_rows = good_rows
    eq('one new TU passes without a row change', run(grown_rows, grown, grown_table)[0], 0)
    eq('an include added to a header fails even when TUs were added',
       run(grown_rows.replace('tus 1', 'tus 2'), dict(grown, **{'src/lib/q.h': '', 'src/lib/p.h': '#include "a.h"\n#include "q.h"\n',
                                                              'src/lib/a.h': '#include "q.h"\n'}), grown_table)[0], 1)
    bad_dirs = Table({'app': ('src/app', 'src/lib', 'src/gone')}, {}, [('src/app/x.cpp', 'app')])
    rc, lines = run(good_rows, table=bad_dirs)
    eq('check fails on a table directory that is not in the tree',
       (rc, any('src/gone is not in the tree' in l for l in lines)), (1, True))
    rc, lines = run(good_rows, dict(mini_files, **{'src/app/x.cpp': '#include "nowhere.h"\n'}))
    eq('check fails on an include that resolves to nothing', (rc, any('nowhere.h' in l for l in lines)), (1, True))
    rc, lines = run(None, {'src/other/readme.txt': 'x\n'})
    eq('an empty tree fails', rc, 1)
    rc, lines = run(good_rows, table=Table({'app': ('src/app', 'src/lib')}, {}, []))
    eq('a table with no source fails', (rc, any('no translation unit' in l for l in lines)), (1, True))

    # generate
    root = tree(dict(mini_files, **{'src/tests/build_cost.txt': good_rows.replace('a.h 1', 'a.h 5')}))
    lines = []
    try:
        with Slack():
            rc = generate(root, out=lines.append, table=mini_table, umbrellas=('src/lib/u.h',), hot=-1)
            with open(os.path.join(root, 'src', 'tests', 'build_cost.txt'), encoding='utf-8') as fh:
                written, _ = parse_rows(fh.read())
            eq('generate lowers a row and sets tus', (rc, written[('reach', 'src/lib/a.h')], written[TUS]), (0, 1, 1))
            with open(os.path.join(root, 'src', 'tests', 'build_cost.txt'), 'w', encoding='utf-8') as fh:
                fh.write(good_rows.replace('a.h 1', 'a.h 0'))
            lines = []
            generate(root, out=lines.append, table=mini_table, umbrellas=('src/lib/u.h',), hot=-1)
            with open(os.path.join(root, 'src', 'tests', 'build_cost.txt'), encoding='utf-8') as fh:
                written, _ = parse_rows(fh.read())
            eq('generate does not raise a row and says so',
               (written[('reach', 'src/lib/a.h')], any('stays above' in l for l in lines)), (0, True))
            lines = []
            generate(root, out=lines.append, raise_=True, table=mini_table, umbrellas=('src/lib/u.h',), hot=-1)
            with open(os.path.join(root, 'src', 'tests', 'build_cost.txt'), encoding='utf-8') as fh:
                written, _ = parse_rows(fh.read())
            eq('generate --raise writes the measure and says so',
               (written[('reach', 'src/lib/a.h')], any(l.startswith('BuildCost: raised') for l in lines)), (1, True))
    finally:
        shutil.rmtree(root, ignore_errors=True)

    # ---- the cross-check against a compile_commands.json
    cc_table = Table({'app': ('src/app', 'src/lib'), 'lib': ('src/lib',), 'shared': ('src/shared',)},
                     {'app': 'src/lib/p.h'},
                     [('src/app/x.cpp', 'app'), ('src/lib/z.cpp', 'lib'), ('src/shared/Win/w.cpp', 'shared'),
                      ('src/shared/s.cpp', 'shared')])
    src_root = '/opt/x'

    def entry(rel, target, dirs, pch=False, windows=False):
        out = 'CMakeFiles/%s.dir/%s.o' % (target, os.path.basename(rel))
        hxx = '/opt/b/out/src/CMakeFiles/%s.dir/cmake_pch.hxx' % target
        if windows:
            cmd = 'cl /I"C:\\x\\%s" -o %s -c C:\\x\\%s' % ('" /I"C:\\x\\'.join(d.replace('/', '\\') for d in dirs), out,
                                                         rel.replace('/', '\\'))
            return {'directory': 'C:\\b', 'file': 'C:\\x\\' + rel.replace('/', '\\'), 'command': cmd}
        args = ['c++'] + ['-I%s/%s' % (src_root, d) for d in dirs] + (['-include', hxx] if pch else []) + \
               ['-o', out, '-c', '%s/%s' % (src_root, rel)]
        return {'directory': '/opt/b/out', 'file': '%s/%s' % (src_root, rel), 'arguments': args, 'output': '/opt/b/out/' + out}

    app_dirs, lib_dirs, sh_dirs = ['src/app', 'src/lib'], ['src/lib'], ['src/shared']
    good = [entry('src/app/x.cpp', 'app', app_dirs, True), entry('src/lib/z.cpp', 'lib', lib_dirs),
            entry('src/shared/s.cpp', 'shared', sh_dirs)]

    def cc(entries, hxx_text=None):
        d = tempfile.mkdtemp(prefix='reach_gate_build_')
        with open(os.path.join(d, 'compile_commands.json'), 'w', encoding='utf-8') as fh:
            json.dump(entries, fh)
        if hxx_text is not None:
            p = os.path.join(d, 'src', 'CMakeFiles', 'app.dir')
            os.makedirs(p)
            with open(os.path.join(p, 'cmake_pch.hxx'), 'w', encoding='utf-8') as fh:
                fh.write(hxx_text)
        return d

    def cross(entries, table=cc_table, hxx_text=None):
        d = cc(entries, hxx_text)
        try:
            return cross_check(table, d)
        finally:
            shutil.rmtree(d, ignore_errors=True)

    probs, notes = cross(good)
    eq('cross-check passes when the build matches (the Windows source is not missed)', probs, [])
    has('the notes say what was compared', notes, '3 compile commands of 3 targets')
    probs, notes = cross(good, hxx_text='#pragma once\n#include "/opt/x/src/lib/p.h"\n')
    eq('cross-check reads the precompiled header when it can', (probs, notes[-1]),
       ([], 'precompiled headers compared for 1 targets (which header read for 1)'))
    probs, _ = cross(good, hxx_text='#include "/opt/x/src/lib/other.h"\n')
    has('a different precompiled header is named', probs, 'includes src/lib/other.h as its precompiled header')
    probs, notes = cross([entry('src/app/x.cpp', 'app', app_dirs), good[1], good[2]])
    eq('a build with no precompiled header skips that comparison and says so', probs, [])
    has('the skip is stated', notes, 'precompiled headers not compared')
    probs, _ = cross([entry('src/app/x.cpp', 'app', app_dirs), good[1], good[2],
                      entry('src/lib/z2.cpp', 'lib', lib_dirs, True)] and
                     [entry('src/app/x.cpp', 'app', app_dirs), good[1], entry('src/shared/s.cpp', 'shared', sh_dirs, True)])
    has('a target the table gives a precompiled header but the build does not',
        probs, 'app: the table uses the precompiled header src/lib/p.h, the build compiles without one')
    has('a target the build gives a precompiled header but the table does not', probs,
        'shared: the build force-includes a precompiled header, the table has none')
    probs, _ = cross([entry('src/app/x.cpp', 'app', ['src/lib', 'src/app'], True), good[1], good[2]])
    has('the same directories in another order are named', probs, 'differ in order from position 1')
    probs, _ = cross([entry('src/app/x.cpp', 'app', ['src/app'], True), good[1], good[2]])
    eq('a missing include directory is named', probs, ['app: the table has include directory src/lib, the build does not'])
    probs, _ = cross([entry('src/app/x.cpp', 'app', app_dirs + ['src/proto'], True), good[1], good[2]])
    eq('an extra include directory is named', probs, ['app: the build has include directory src/proto, the table does not'])
    probs, _ = cross([entry('src/app/x.cpp', 'app', app_dirs + ['src'], True), good[1], good[2]])
    eq('an include directory that is src itself is named', probs,
       ['app: the build has include directory src, the table does not'])
    probs, _ = cross(good + [entry('src/newlib/n.cpp', 'newlib', ['src/newlib'])])
    has('a target the table does not know is named with where to add it', probs, 'target newlib')
    has('and says where to add it', probs, 'TOOL_TARGETS')
    probs, _ = cross(good + [entry('src/app/extra.cpp', 'app', app_dirs, True)])
    has('a source the table does not compile is named', probs, 'app: the build compiles src/app/extra.cpp')
    probs, _ = cross(good[:2])
    has('a target the build lacks is named', probs, 'shared: the build has no compile command')
    probs, _ = cross([good[0], good[1], good[2], entry('src/scripts/legacy/pch.cpp', 'app', app_dirs)],
                     table=Table(cc_table.dirs, cc_table.pch, cc_table.tus, skipped=('src/scripts/legacy/pch.cpp',)))
    eq('a skipped source of the build is not a difference', probs, [])
    probs, notes = cross([entry('src/app/x.cpp', 'app', app_dirs, True)] + good[1:2], table=Table(
        {'app': ('src/app', 'src/lib'), 'lib': ('src/lib',)}, {'app': 'src/lib/p.h'},
        [('src/app/x.cpp', 'app'), ('src/lib/z.cpp', 'lib'), ('src/shared/Win/w.cpp', 'lib')]))
    eq('a platform source missing from the build is not a difference', probs, [])
    probs, _ = cross([])
    has('an empty file fails', probs, 'holds no compile command')
    probs, _ = cross([entry('dep/other/a.cpp', 'dep', ['x'])]
                     and [{'directory': '/b', 'file': '/elsewhere/a.cpp', 'command': 'c++ -c /elsewhere/a.cpp'}])
    has('a foreign file fails', probs, 'foreign file')
    probs, _ = cross_check(cc_table, os.path.join(tempfile.gettempdir(), 'reach_gate_no_such_build'))
    has('a missing file fails and says so', probs, 'does not exist')
    probs, _ = cross([entry('src/app/x.cpp', 'app', app_dirs, True, windows=True), good[1], good[2]])
    eq('quoted Windows include paths are read, the source root may differ',
       [p for p in probs if 'app:' in p and 'include director' in p], [])
    args = _split_command({'command': 'cl /I"C:\\x y\\src\\lib" /I"C:\\x y\\src\\app" -c a.cpp'})
    eq('a quoted Windows -I path with a space is one token', args[1:3], ['/IC:\\x y\\src\\lib', '/IC:\\x y\\src\\app'])

    # check() with --build: the cross-check result decides the exit code
    d = cc([entry('src/app/x.cpp', 'app', ['src/app', 'src/lib'], True)])
    try:
        rc, lines = run(good_rows, build=d)
        eq('check with a matching build passes and says it compared', (rc, any('compared: 1 compile commands' in l for l in lines)),
           (0, True))
    finally:
        shutil.rmtree(d, ignore_errors=True)
    d = cc([entry('src/app/x.cpp', 'app', ['src/app'], True)])
    try:
        rc, lines = run(good_rows, build=d)
        eq('check with a build that differs fails', (rc, any('include directory src/lib' in l for l in lines)), (1, True))
    finally:
        shutil.rmtree(d, ignore_errors=True)

    for f in failures:
        print('self-test: ' + f)
    print('self-test: %s (%d failure(s))' % ('PASS' if not failures else 'FAIL', len(failures)))
    return 1 if failures else 0


def main(argv):
    ap = argparse.ArgumentParser(description='build_cost: the reach of every hot header, held by a ratchet.')
    here = os.path.dirname(os.path.abspath(__file__))
    ap.add_argument('--root', default=os.path.abspath(os.path.join(here, '..', '..', '..')))
    ap.add_argument('--costs', default=None, help='the rows file (default: %s under --root)' % COSTS)
    ap.add_argument('--build', default=None, help='a build directory whose compile_commands.json cross-checks '
                                                 'the target table (with --check)')
    ap.add_argument('--raise', dest='raise_', action='store_true',
                    help='with --generate: write the measured values, raising rows (each raise is printed)')
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument('--check', action='store_true')
    g.add_argument('--generate', action='store_true')
    g.add_argument('--measure', nargs='*', metavar='HEADER')
    g.add_argument('--direct', nargs='+', metavar='HEADER')
    g.add_argument('--self-test', action='store_true')
    args = ap.parse_args(argv[1:])
    if args.self_test:
        return self_test()
    if args.build and not args.check:
        ap.error('--build goes with --check')
    if args.raise_ and not args.generate:
        ap.error('--raise goes with --generate')
    root = os.path.abspath(args.root)
    if args.check:
        return check(root, args.costs, args.build)
    if args.generate:
        return generate(root, args.costs, raise_=args.raise_)
    graph, rows, problems = analyse(root)
    for p in problems:
        print('BuildCost: ' + p)
    if problems:
        return 1
    if args.measure is not None:
        if not args.measure:
            sys.stdout.write(body(rows))
            return 0
        names, bad = resolve_headers(graph, args.measure)
        for b in bad:
            print('BuildCost: ' + b)
        for h in names:
            print('reach %s %d' % (h, graph.reach.get(h, 0)))
        return 1 if bad else 0
    names, bad = resolve_headers(graph, args.direct)
    for b in bad:
        print('BuildCost: ' + b)
    for h in names:
        who = graph.includers.get(h, [])
        print('%s: %d direct includers' % (h, len(who)))
        for f in who:
            print('  ' + f)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
