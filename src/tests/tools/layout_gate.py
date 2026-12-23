#!/usr/bin/env python3
"""layout_gate.py [--root <repo root>] [--allow <list>] --check [--bare] [--test-layout] | --generate | --self-test

CheckLayout: the include direction of design/architecture.md, sections 1 and 4.

Files: every .h, .hpp, .cpp, .inl and .inc under src/ takes its layer from RULES, section 1's
directory table; the first matching row wins. A file no row matches fails. tools/, genrev/ and
game/pchdef.* are excluded: neither checked nor a target. realmd may include only foundation and
persistence; tests may include anything.

Edges: each `#include "..."` line is an edge from the includer to the header, one of:

  allowed   the includer's layer may include the header's (MAY, section 1's "may include"), or
            both are in one layer.
  against   an upward or forbidden edge.
  seam      an edge into a gated seam (entities/player, spells/aura) from outside it: from another
            domain peer, or from the seam's own peer (SEAM_SAME_PEER).
  sideways  any other edge between two domain peers; an edge out of a seam is sideways. Sideways
            edges are counted in the summary, by layer pair; they are not gated and not listed.

Headers: a spelling resolves relative to the includer's directory first; otherwise it must be a
path suffix, at a directory boundary and ignoring letter case, of exactly one file under src/.
Two or more candidates fail as ambiguous and are all named. A spelling found only under dep/
(third party) or as a "<spelling>.in" template under src/ (generated; spells/classes/ClassScriptFiles.inc.in
makes <Class>ScriptFiles.inc for each class folder) is skipped; a spelling found
nowhere fails. The targets' include paths are not read, so a spelling the compiler resolves
elsewhere (a dep/, generated or system header of the same name; a directory off the target's
include path; a relative match that differs only in case) is taken as the src/ file named above.

Not counted: `#include <...>` and an include produced by a macro. Counted: an include inside a
comment or an #if 0 block.

The allow-list, src/tests/layout_allow.txt, holds one line per against or seam edge,
"<includer file> -> <header>" however many times the file includes it, paths from the repository
root, in one sort order.
The file starts with a header block of "#" lines and one blank line; --generate replaces the block
with the tool's header and names each line it replaced. A block with no blank line after it fails,
and --generate writes nothing while such a block holds a line that is not the tool's. After the
header, a "#" line with text, directly above an entry, is that entry's reason: one line, kept by
--generate with its entry and dropped with it. A moved line's reason goes to the new line only
when the move is one to one: the only stale and the only new line of its layer pair and header;
with more lines moved under one layer pair and header, --generate drops their reasons and names
each one to be given back by hand. A "#" line after the header that is not directly above an
entry, or holds no text, fails, and --generate writes nothing while the list holds such a line.
A reason is optional here; that a line needs one is decided by the review of the list's diff.

--check fails on:
  - a key the tree has and the list does not;
  - an against or seam edge whose includer file changed: per (kind, layer pair, header) the
    includer files in the tree may not outnumber the listed lines, so a new edge that matches a
    listed line of its layer pair gone from the tree is reported as "moved: replace the old line ...
    with ..."; beyond that count, or into another layer pair, it is new;
  - a listed line whose key is gone from the tree, is allowed, or is a sideways edge;
  - a malformed or duplicate line, an unclassified file, an unknown or ambiguous header, a seam
    that matches no file, and a scan that reads no file or no include.
It passes with a per-layer-pair summary in numbers. --generate rewrites the list from the tree and
prints what it added and removed. --self-test runs the fixtures.

Bare includes: an include is bare when it names a header under src/ that is found neither relative to the
includer's own directory nor as a path from an include root. The rule: a header in the includer's own
directory may be named bare; every other include is the path from its library's root, so that one root per
target is enough for the compiler. The roots are src/game, src/shared, src/proto, src/motion, src/scripts,
src/tests, src/realmd, src/mangosd, src/tools/mep and src/tools/loadtest/src (the include directories of the
tools' CMake files). `#include "Player.h"` from another folder is bare, `"entities/player/Player.h"` from
src/game is not. Counted too: the includes of the precompiled headers (src/game/pch*.h) and the angle-bracket
includes that name a project header (`#include <DBCStores.h>`); an angle include of a system, dep/ or generated
header is not, and neither is one named like a system header (SYSTEM_HEADERS). An angle include is never read
relative to the includer. The lines are counted per area (core,
classes, harness, tests, legacy, scripts, other: the folder of the includer) and in total, in comments and
#if 0 blocks too, like every other include here. BARE_CEILING is the one constant: --check fails when the
count is above it, and when it is below it ("lower BARE_CEILING to N"), so the number only goes down and
the ceiling follows. It is 0: every include is path-qualified from its target's root (include_paths.py wrote
them), and one that is not fails here and does not compile. --bare with --check also prints the per-area table.

--test-layout, with --check, and off unless given: every src/tests/**/*Test.cpp must sit in the folder that
mirrors its subject (a test of src/<dir>/<Name>.h lives at src/tests/<dir>/<Name>Test.cpp): the folder
src/<its folder under src/tests> must exist and hold a file named <Name> or a header the test includes.
Tests under src/tests/spells/ (the class tests) and the helper folders are left out. A test with no single
subject stays where it is as a row of test_layout_allow.txt, read from next to the allow-list: one row per
test ("<test file>", path from the repository root), its reason the "#" line directly above it, rows sorted.
A row whose test does not exist or already passes, a row with no reason, and unsorted rows fail ("delete the
row"). It prints its count and the tests that fail it, and fails when there is one. No test runs it yet.

--renamed <map>, with --check or --generate: the map holds one "<old path> -> <new path>" line per
renamed file, paths from the repository root ("#" lines and blank lines aside), as
`git diff -M100% --diff-filter=R --name-status` lists them. The list is then read at the tree's
paths: each edge is also read with its includer and header at their old paths, and a tree key
whose edge so read makes a listed line is carried from that line, which it replaces. Every
carried line is printed, and a map line that carries no list line is named. An edge passes when its file, at its old path, would have passed, so a moved file
with a new include fails as new. A key keeps the reason of the lines it is carried from; a key
carried from lines with different reasons (no reason counts as one) fails. A malformed or repeated
map line, an old path still in the tree and a new path the tree does not have fail, and --generate
then writes nothing; otherwise --generate writes the list at the new paths with the reasons carried.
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
import os
import re
import sys
import tempfile

# Section 1's directory table, paths relative to src/: the first matching row wins, None excludes.
RULES = [
    (r'^(tools|genrev)/|^game/pch', None), (r'^tests/', 'tests'), (r'^realmd/', 'realmd'), (r'^mangosd/', 'app'),
    (r'^shared/Database/|^game/persistence/', 'persistence'),
    (r'^shared/', 'foundation'), (r'^proto/', 'proto'), (r'^motion/', 'motion'),
    (r'^scripts/|^game/(ChatCommands|dbscripts)/', 'scripts'),
    (r'^game/(Harness|AuctionHouseBot|app)/', 'app'),
    (r'^game/session/', 'session'),
    (r'^game/data/|^game/spells/data/', 'data'),
    (r'^game/spells/', 'spells'),
    (r'^game/combat/', 'combat'),
    (r'^game/maps/', 'maps'),
    (r'^game/ai/', 'ai'),
    (r'^game/social/', 'social'),
    (r'^game/pvp/', 'pvp'),
    (r'^game/economy/', 'economy'),
    (r'^game/entities/', 'entities')]
DOMAIN = {'entities', 'spells', 'combat', 'maps', 'ai', 'social', 'pvp', 'economy'}
ORDER = ['app', 'scripts', 'session', 'domain', 'data', 'motion', 'proto', 'persistence', 'foundation']
MAY = {l: set(ORDER[i + 1:]) for i, l in enumerate(ORDER)}
MAY['domain'] -= {'proto'}; MAY['data'] -= {'motion', 'proto'}
MAY['motion'] -= {'persistence'}; MAY['proto'] -= {'persistence'}
MAY['realmd'] = {'foundation', 'persistence'}

SEAMS = [
    ('entities/player', r'^game/entities/player/'),
    ('spells/aura', r'^game/spells/auras/'),
]
# True: an include into a seam from the seam's own peer, outside the seam, is a seam edge too.
SEAM_SAME_PEER = True

EXTENSIONS = ('.h', '.hpp', '.cpp', '.inl', '.inc')

# The include roots, relative to src/ (docstring, "Bare includes").
BARE_ROOTS = ('game', 'shared', 'proto', 'motion', 'scripts', 'tests', 'realmd', 'mangosd',
              'tools/mep', 'tools/loadtest/src')
# A project header named like one of these is not counted when it is included with angle brackets (the compiler
# takes the system one first); none exists in the tree today.
SYSTEM_HEADERS = frozenset(h + '.h' for h in (
    'assert ctype errno float limits locale math setjmp signal stdarg stddef stdio stdlib string time wchar '
    'wctype inttypes stdint fcntl unistd dirent pthread semaphore signal sched').split())
ANGLE_RX = re.compile(r'\s*#\s*include\s*<([^>]+)>')
BARE_AREAS = ('core', 'classes', 'harness', 'tests', 'legacy', 'scripts', 'other')
# The count of bare include lines the tree may hold; --check fails above it and below it. None is held.
BARE_CEILING = 0
# --test-layout leaves these out: the class tests (tests/spells/) and the helper and data folders.
TEST_LAYOUT_SKIP = ('spells/', 'support/', 'goldens/', 'oracle/', 'tools/')
INCLUDE_RX = re.compile(r'\s*#\s*include\s*"([^"]+)"')
ALLOW_REL = 'src/tests/layout_allow.txt'
TEST_ALLOW_NAME = 'test_layout_allow.txt'
TEST_ALLOW_HEADER = '''\
# The test-layout allow-list: src/tests/tools/layout_gate.py --check --test-layout.
# One row per test that stays put because it has no single subject: "<test file>", path from the repository root.
# The reason is the "#" line directly above the row. Rows are sorted. A row whose test is gone, or sits in the folder
# that mirrors its subject, is deleted.
'''
ALLOW_HEADER = '''\
# CheckLayout's allow-list: src/tests/tools/layout_gate.py, design/architecture.md sections 1 and 4.
# Against-the-rule and seam edges: "<includer file> -> <header>", paths from the repository root.
# Sideways edges between domain peers are counted by the gate, not listed.
# The gate fails on an edge that is not listed and on a line whose edge is gone or allowed.
# A new edge is fixed, not listed. A line whose includer file changed is replaced by the new one.
# A file that reached a header only through a header a PR cuts may include it directly, listed in that PR
# with the reason "reached through <header> before #<PR>".
# After removing or moving edges: python src/tests/tools/layout_gate.py --generate
# A "#" line directly above an entry is its reason; --generate keeps it with the entry.
'''
GATED = ('against', 'seam')


class GateError(Exception):
    pass


def layer(p):
    return next((l for rx, l in RULES if re.search(rx, p)), 'UNMAPPED')


def tier(l):
    return 'domain' if l in DOMAIN else l


def seam(p):
    return next((name for name, rx in SEAMS if re.search(rx, p)), None)


def list_files(top):
    """Every C/C++ file under top, as sorted '/'-paths relative to top."""
    out = []
    for d, dirs, fs in os.walk(top):
        dirs.sort()
        for f in fs:
            if f.endswith(EXTENSIONS):
                out.append(os.path.relpath(os.path.join(d, f), top).replace(os.sep, '/'))
    return sorted(out)


def list_templates(top):
    out = []
    for d, dirs, fs in os.walk(top):
        for f in fs:
            if f.endswith('.in'):
                out.append(os.path.relpath(os.path.join(d, f[:-3]), top).replace(os.sep, '/'))
            if f == 'ClassScriptFiles.inc.in':
                # one <Class>ScriptFiles.inc per class folder beside the template (src/game/CMakeLists.txt)
                for sub in dirs:
                    out.append(os.path.relpath(os.path.join(d, sub[:1].upper() + sub[1:] + 'ScriptFiles.inc'),
                                               top).replace(os.sep, '/'))
    return out


class Index:
    """Spelling lookup over a list of '/'-paths: basename, lower case -> paths."""
    def __init__(self, paths):
        self.by_name = collections.defaultdict(list)
        for p in paths:
            self.by_name[p.rsplit('/', 1)[-1].lower()].append(p)

    def candidates(self, spelling):
        s = spelling.lower()
        while s.startswith('./') or s.startswith('../'):
            s = s[2:] if s.startswith('./') else s[3:]
        return [p for p in self.by_name.get(s.rsplit('/', 1)[-1], []) if ('/' + p.lower()).endswith('/' + s)]


def normpath(p):
    parts = []
    for x in p.split('/'):
        if x in ('', '.'):
            continue
        if x == '..':
            if not parts:
                return None
            parts.pop()
        else:
            parts.append(x)
    return '/'.join(parts)


def resolve(includer, spelling, src_index, src_lower, dep_index, templates):
    """('tree' | 'dep' | 'generated', path); GateError when not found or ambiguous."""
    rel = normpath(includer.rsplit('/', 1)[0] + '/' + spelling if '/' in includer else spelling)
    if rel is not None and rel.lower() in src_lower:
        return 'tree', src_lower[rel.lower()]
    c = src_index.candidates(spelling)
    if len(c) > 1:
        raise GateError('%s: #include "%s" is ambiguous, %d files under src/ end with it (%s); include it by '
                        'a longer path or relative to the includer'
                        % ('src/' + includer, spelling, len(c), ', '.join('src/' + x for x in sorted(c))))
    if c:
        return 'tree', c[0]
    d = dep_index.candidates(spelling)
    if d:
        return 'dep', d[0]
    g = Index(templates).candidates(spelling)
    if g:
        return 'generated', g[0]
    raise GateError('%s: #include "%s" names a header the tree does not have (not under src/, dep/ '
                    'or a .in template)' % ('src/' + includer, spelling))


def classify(a_path, b_path):
    """None (allowed) or (kind, key): kind in against/seam/sideways."""
    a, b = layer(a_path), layer(b_path)
    if a == 'tests':
        return None
    ta, tb = tier(a), tier(b)
    if ta == tb == 'domain':
        s = seam(b_path)
        if s and seam(a_path) != s and (a != b or SEAM_SAME_PEER):
            return 'seam', (a, s)
        if a != b:
            return 'sideways', (a, b)
    if ta == tb or tb in MAY.get(ta, set()):
        return None
    return 'against', (ta, tb)


def area(p):
    """The area of a path relative to src/: core, classes, harness, tests, legacy, scripts or other."""
    if p.startswith('game/Harness/'):
        return 'harness'
    if p.startswith('game/spells/classes/'):
        return 'classes'
    if p.startswith('tests/'):
        return 'tests'
    if p.startswith('scripts/legacy/'):
        return 'legacy'
    if p.startswith(('scripts/', 'scripts/commands/', 'scripts/dbscripts/')):
        return 'scripts'
    if p.startswith('game/'):
        return 'core'
    return 'other'


def is_bare(includer, spelling, src_lower, roots):
    """True when the spelling resolves to no file next to the includer and to none from an include root."""
    here = includer.rsplit('/', 1)[0] + '/' if '/' in includer else ''
    rel = normpath(here + spelling)
    if rel is not None and rel.lower() in src_lower:
        return False
    return not any(normpath(r + '/' + spelling) is not None and normpath(r + '/' + spelling).lower() in src_lower
                   for r in roots)


def scan(root):
    """Every file's layer and every quoted include's edge under root/src."""
    src = os.path.join(root, 'src')
    if not os.path.isdir(src):
        raise GateError('no src/ directory under %s: pass --root <the absolute repo root>' % root)
    files = list_files(src)
    if not files:
        raise GateError('found no C/C++ file under %s -- a gate that scans nothing passes nothing' % src)
    errors = []
    layers = collections.Counter()
    for f in files:
        l = layer(f)
        if l == 'UNMAPPED':
            errors.append('src/%s: no RULES row classifies this file; give its directory a layer '
                          '(design/architecture.md section 1)' % f)
        layers[l] += 1
    for name, rx in SEAMS:
        if not any(re.search(rx, f) for f in files):
            errors.append('the gated seam %s matches no file (moved?)' % name)
    dep = os.path.join(root, 'dep')
    dep_files = ['dep/' + x for x in list_files(dep)] if os.path.isdir(dep) else []
    src_lower = {x.lower(): x for x in files}
    src_index, dep_index, templates = Index(files), Index(dep_files), list_templates(src)
    lines = collections.Counter()
    edges = {}
    resolved = collections.Counter()
    bare = collections.Counter()
    roots = list(BARE_ROOTS)
    for f in files:
        if layer(f) in (None, 'UNMAPPED'):
            continue
        with open(os.path.join(src, f), encoding='utf-8', errors='replace') as fh:
            for ln in fh:
                m = INCLUDE_RX.match(ln)
                if not m:
                    continue
                try:
                    how, t = resolve(f, m.group(1).replace('\\', '/'), src_index, src_lower, dep_index, templates)
                except GateError as e:
                    errors.append(str(e))
                    continue
                resolved[how] += 1
                if how != 'tree':
                    continue
                if is_bare(f, m.group(1).replace('\\', '/'), src_lower, roots):
                    bare[area(f)] += 1
                if layer(t) is None:
                    if layer(f) != 'tests':
                        errors.append('src/%s: #include "%s" reaches src/%s, which RULES excludes (tools/, genrev/, '
                                      'the PCH)' % (f, m.group(1), t))
                    else:
                        lines['skipped'] += 1
                    continue
                verdict = classify(f, t)
                if verdict is None:
                    lines['allowed'] += 1
                    continue
                lines[verdict] += 1
                edges[('src/' + f, 'src/' + t)] = verdict
    # The bare count also reads what the edges do not: the quoted includes of the precompiled headers (a layer
    # of no row) and every angle-bracket include of a project header, which only an include root resolves.
    for f in files:
        if layer(f) == 'UNMAPPED' or (layer(f) is None and not f.startswith('game/pch')):
            continue
        with open(os.path.join(src, f), encoding='utf-8', errors='replace') as fh:
            for ln in fh:
                m = ANGLE_RX.match(ln)
                if m:
                    sp = m.group(1).replace('\\', '/')
                    if (sp.lower() not in SYSTEM_HEADERS and src_index.candidates(sp)
                            and not any(normpath(r + '/' + sp) is not None and normpath(r + '/' + sp).lower() in src_lower
                                        for r in roots)):
                        bare[area(f)] += 1
                    continue
                m = INCLUDE_RX.match(ln)
                if m and layer(f) is None:
                    sp = m.group(1).replace('\\', '/')
                    try:
                        how, _ = resolve(f, sp, src_index, src_lower, dep_index, templates)
                    except GateError:
                        continue
                    if how == 'tree' and is_bare(f, sp, src_lower, roots):
                        bare[area(f)] += 1
    if sum(resolved.values()) == 0:
        errors.append('found no #include "..." line under %s -- a gate that scans nothing passes nothing' % src)
    return {'files': files, 'layers': layers, 'errors': errors, 'lines': lines, 'edges': edges, 'resolved': resolved,
            'bare': bare}


def read_allow(path):
    """The list's entries; its malformed or duplicate lines, a header block with no blank line after
    it and misplaced or empty reason lines as errors; {entry: reason line} for the entries with a
    reason; the "#" lines --generate would not keep (neither a header line it replaces nor a
    reason); and the header block's lines that are not the tool's (--generate replaces them)."""
    entries, errors, seen, reasons, lost, replaced = set(), [], set(), {}, [], []
    if not os.path.isfile(path):
        return entries, ['the allow-list %s does not exist; run --generate' % path], reasons, lost, replaced
    with open(path, encoding='utf-8') as fh:
        lines = [ln.strip() for ln in fh]
    own = ALLOW_HEADER.rstrip('\n').split('\n')
    header = 0
    while header < len(lines) and lines[header].startswith('#'):
        header += 1
    foreign = [(n, l) for n, l in enumerate(lines[:header], 1) if l not in own]
    if header == 0 or header == len(lines) or lines[header]:
        errors.append('%s: the list does not start with a header block and one blank line (--generate writes them)'
                      % path)
        for n, l in foreign:
            errors.append('%s:%d: a "#" line in a header block with no blank line after it: %s -- add the blank '
                          'line after the header, then the line becomes a reason or an error' % (path, n, l))
            lost.append(l)
    else:
        replaced = [l for _, l in foreign]
    reason = None
    for n, s in enumerate(lines[header:], header + 1):
        if reason is not None and not (s and not s.startswith('#')):
            errors.append('%s:%d: a reason line not directly above an entry: %s' % (path, n - 1, reason))
            lost.append(reason)
            reason = None
        if s.startswith('#'):
            reason = s
            if not s[1:].strip():
                errors.append('%s:%d: a reason line with no text: %s' % (path, n, s))
                lost.append(s)
                reason = None
            continue
        if not s:
            continue
        parts = s.split(' -> ')
        if len(parts) != 2 or not all(p.strip() for p in parts):
            errors.append('%s:%d: not "<includer> -> <header>": %s' % (path, n, s))
            reason = None
            continue
        e = (parts[0].strip(), parts[1].strip())
        if e in seen:
            errors.append('%s:%d: listed twice: %s' % (path, n, s))
        seen.add(e)
        entries.add(e)
        if reason is not None:
            reasons[e] = reason
        reason = None
    if reason is not None:
        errors.append('%s:%d: a reason line not directly above an entry: %s' % (path, len(lines), reason))
        lost.append(reason)
    return entries, errors, reasons, lost, replaced


def gated(edges):
    """The edges the list holds: against the rule and into a gated seam."""
    return {e: v for e, v in edges.items() if v[0] in GATED}


def keys_of(edges):
    """{list key: (kind, [(includer, header)])} for a scan's gated edges; a key is its edge."""
    return {e: (v[0], [e]) for e, v in sorted(gated(edges).items())}


def format_allow(entries, reasons=None):
    reasons = reasons or {}
    return ALLOW_HEADER + '\n' + ''.join(
        ('%s\n' % reasons[e] if e in reasons else '') + '%s -> %s\n' % e for e in sorted(entries))


def summary(result, out):
    lines, edges = result['lines'], result['edges']
    per_kind = collections.defaultdict(set)
    for e, (kind, key) in edges.items():
        per_kind[(kind, key)].add(e)
    lay = result['layers']
    out('layout: %d files classified: %s' % (len(result['files']), ', '.join(
        '%s %d' % (l if l else 'excluded', n) for l, n in sorted(lay.items(), key=lambda x: (-x[1], str(x[0]))))))
    r = result['resolved']
    listed = sum(v for k, v in lines.items() if isinstance(k, tuple))
    out('layout: %d quoted includes resolved: %d in the tree (%d allowed, %d against/seam/sideways, '
        '%d skipped: tests -> tools/), %d third-party under dep/, %d generated'
        % (sum(r.values()), r['tree'], lines['allowed'], listed, lines['skipped'], r['dep'], r['generated']))
    titles = {'against': 'against the rule (by tier)', 'seam': 'against the rule: into a gated seam',
              'sideways': 'sideways inside the domain tier (by layer), reported, not gated'}
    for kind in GATED + ('sideways',):
        keys = sorted((x[1] for x in lines if isinstance(x, tuple) and x[0] == kind),
                      key=lambda k: (-lines[(kind, k)], k))
        tl = sum(lines[(kind, k)] for k in keys)
        te = sum(len(per_kind[(kind, k)]) for k in keys)
        if kind in GATED:
            out('layout: %s: %d lines, %d (includer file, header) edges listed' % (titles[kind], tl, te))
        else:
            out('layout: %s: %d lines, %d edges' % (titles[kind], tl, te))
        for k in keys:
            out('layout:   %-11s -> %-15s %5d lines %5d edges' % (k[0], k[1], lines[(kind, k)], len(per_kind[(kind, k)])))


def line_verdict(entry):
    """The (kind, layer pair) a per-file list line names; None if allowed or not per file."""
    a, b = entry
    if not (a.startswith('src/') and b.startswith('src/') and a.endswith(EXTENSIONS)):
        return None
    if layer(a[4:]) in (None, 'UNMAPPED') or layer(b[4:]) in (None, 'UNMAPPED'):
        return None
    return classify(a[4:], b[4:])


def line_kind(entry):
    v = line_verdict(entry)
    return v[0] if v else None


def compare(edges, entries):
    """The tree's keys against the list: (keys, new, moved, stale, (tree counts, list counts), sole),
    sole the old lines of the moves that are the only stale and the only new line of their layer
    pair and header."""
    keys = keys_of(edges)
    new = sorted(k for k in keys if k not in entries)
    stale = sorted(e for e in entries if e not in keys)
    tree_n, list_n = collections.Counter(), collections.Counter()
    for k in keys:
        tree_n[(edges[k], k[1])] += 1
    for e in entries:
        v = line_verdict(e)
        if v and v[0] in GATED:
            list_n[(v, e[1])] += 1
    # A new key pairs with a stale line of its kind, layer pair and header; the rest is new or stale.
    new_by, stale_by = collections.defaultdict(list), collections.defaultdict(list)
    for k in new:
        new_by[(edges[k], k[1])].append(k)
    for e in stale:
        v = line_verdict(e)
        if v and v[0] in GATED:
            stale_by[(v, e[1])].append(e)
    moved, sole = [], set()
    for hk in sorted(new_by):
        moved += list(zip(stale_by.get(hk, []), new_by[hk]))
        if len(new_by[hk]) == 1 and len(stale_by.get(hk, [])) == 1:
            sole.add(stale_by[hk][0])
    moved_new, moved_old = {m[1] for m in moved}, {m[0] for m in moved}
    new = [k for k in new if k not in moved_new]
    stale = [e for e in stale if e not in moved_old]
    return keys, new, moved, stale, (tree_n, list_n), sole


def read_renames(path, files):
    """{old path: new path} from the map's "<old path> -> <new path>" lines, paths from the
    repository root; errors for a map that cannot be read, a malformed or repeated line, an old path
    still in the tree and a new path the tree does not have."""
    renames, errors = {}, []
    tree = {'src/' + f for f in files}
    try:
        with open(path, encoding='utf-8') as fh:
            lines = [ln.strip() for ln in fh]
    except OSError as e:
        return renames, ['the rename map %s cannot be read: %s' % (path, e)]
    for n, s in enumerate(lines, 1):
        if not s or s.startswith('#'):
            continue
        parts = [p.strip() for p in s.split(' -> ')]
        if len(parts) != 2 or not all(parts):
            errors.append('%s:%d: not "<old path> -> <new path>": %s' % (path, n, s))
        elif parts[0] in renames or parts[1] in renames.values():
            errors.append('%s:%d: a path renamed twice: %s' % (path, n, s))
        elif parts[0] in tree:
            errors.append('%s:%d: the old path %s is still in the tree' % (path, n, parts[0]))
        elif parts[1] not in tree:
            errors.append('%s:%d: the new path %s is not in the tree' % (path, n, parts[1]))
        else:
            renames[parts[0]] = parts[1]
    return renames, errors


def carry(edges, entries, reasons, renames):
    """The list read in the tree's paths. A tree key is carried from each listed line that one of
    its edges, its includer and header read at their old paths, makes; a line is replaced by the
    keys it is carried to. Each key keeps the reason of the lines it comes from; a key coming from
    lines with different reasons is an error. Returns (entries, reasons, {old line: [keys]} for
    the lines carried to another key, the renames no carried line uses, errors)."""
    back = {new: old for old, new in renames.items()}
    keys = keys_of(edges)
    carried, used = collections.defaultdict(set), set()
    for k, (kind, es) in keys.items():
        for e in es:
            was = (back.get(e[0], e[0]), back.get(e[1], e[1]))
            if was in entries:
                carried[was].add(k)
                if was != k:
                    used.update(p for p in was if p in renames)
    out = set(entries) - set(carried)
    sources = collections.defaultdict(set)
    for e in out:
        sources[e].add(e)
    for was, now in carried.items():
        for k in now:
            sources[k].add(was)
    why, errors = {}, []
    for k, olds in sorted(sources.items()):
        told = sorted({reasons.get(w) for w in olds}, key=lambda r: r or '')
        if len(told) > 1:
            errors.append('%s -> %s is carried from lines with different reasons: %s' % (k + (' | '.join(
                '%s -> %s %s' % (w + (reasons.get(w) or '(no reason)',)) for w in sorted(olds)),)))
        elif told[0] is not None:
            why[k] = told[0]
    fan = {was: sorted(now) for was, now in carried.items() if now != {was}}
    return set(sources), why, fan, sorted(set(renames) - used), errors


def report_carry(renames, fan, unused, out):
    out('CheckLayout: %d renamed file(s): %d list line(s) carried to new paths' % (len(renames), len(fan)))
    for was, now in sorted(fan.items()):
        out('  carried: %s -> %s  =>  %s' % (was[0], was[1], ' | '.join('%s -> %s' % k for k in now)))
    for old in unused:
        out('  renamed, no list line carried: %s -> %s' % (old, renames[old]))


def bare_report(result, ceiling, table, out):
    """The bare-include count against the ceiling (None: not gated): its output lines and whether it passes."""
    bare = result['bare']
    total = sum(bare.values())
    if table:
        out('layout: bare includes by area (resolved neither next to the includer nor from an include root):')
        for a in BARE_AREAS:
            out('layout:   %-8s %6d' % (a, bare[a]))
        out('layout:   %-8s %6d' % ('total', total))
    if ceiling is None:
        return True
    if total > ceiling:
        out('CheckLayout: ERROR: %d bare include(s), above the ceiling of %d: an include that resolves neither '
            'next to its includer nor as a path from an include root (%s) is not allowed to grow in number; '
            'name the header by its path from its library root' % (total, ceiling, ', '.join(
                'src/' + r for r in BARE_ROOTS)))
        return False
    if total < ceiling:
        out('CheckLayout: ERROR: %d bare include(s), below the ceiling of %d: lower BARE_CEILING in '
            'src/tests/tools/layout_gate.py to %d' % (total, ceiling, total))
        return False
    out('layout: bare includes: %d, at the ceiling of %d (core %d, classes %d, harness %d, tests %d, legacy %d, '
        'scripts %d, other %d)' % ((total, ceiling) + tuple(bare[a] for a in BARE_AREAS)))
    return True


def read_test_allow(path):
    """The test-layout allow-list: ([row, ...] in file order, [error, ...], {row: reason line}). A header block of
    "#" lines and one blank line come first, then rows, each with its reason as the "#" line directly above it."""
    rows, errors, reasons = [], [], {}
    if not os.path.isfile(path):
        return rows, ['the test-layout allow-list %s does not exist' % path], reasons
    with open(path, encoding='utf-8') as fh:
        lines = [ln.strip() for ln in fh]
    header = 0
    while header < len(lines) and lines[header].startswith('#'):
        header += 1
    if header == 0 or header == len(lines) or lines[header]:
        errors.append('%s: the list does not start with a header block and one blank line' % path)
        return rows, errors, reasons
    reason = None
    for n, s in enumerate(lines[header:], header + 1):
        if s.startswith('#'):
            if reason is not None:
                errors.append('%s:%d: a reason line not directly above a row: %s' % (path, n - 1, reason))
            reason = s if s[1:].strip() else None
            if reason is None:
                errors.append('%s:%d: a reason line with no text' % (path, n))
            continue
        if not s:
            if reason is not None:
                errors.append('%s:%d: a reason line not directly above a row: %s' % (path, n - 1, reason))
                reason = None
            continue
        if not (s.startswith('src/tests/') and s.endswith('Test.cpp')) or ' ' in s:
            errors.append('%s:%d: not a src/tests/**/*Test.cpp path: %s' % (path, n, s))
            reason = None
            continue
        if s in reasons or s in rows:
            errors.append('%s:%d: listed twice: %s' % (path, n, s))
        if reason is None:
            errors.append('%s:%d: the row has no reason line directly above it: %s' % (path, n, s))
        else:
            reasons[s] = reason
        rows.append(s)
        reason = None
    if reason is not None:
        errors.append('%s:%d: a reason line not directly above a row: %s' % (path, len(lines), reason))
    for prev, row in zip(rows, rows[1:]):
        if row < prev:
            errors.append('%s: the rows are not sorted: %s comes after %s' % (path, row, prev))
            break
    return rows, errors, reasons


def test_layout(root, out=print, allow_path=None):
    """--test-layout: every src/tests/**/*Test.cpp sits in the folder that mirrors its subject, or is a row of the
    test-layout allow-list (`allow_path`). The number of problems, printed: the tests that do not and are not
    listed, the rows that fail, the list's own errors; 0 when none."""
    src = os.path.join(root, 'src')
    files = list_files(src)
    low = {x.lower(): x for x in files}
    index = Index(files)
    dirs = collections.defaultdict(set)
    for f in files:
        if '/' in f:
            dirs[f.rsplit('/', 1)[0].lower()].add(f.rsplit('/', 1)[1].rsplit('.', 1)[0].lower())
    rows, problems, reasons = read_test_allow(allow_path) if allow_path else ([], [], {})
    listed = set(rows)
    misplaced, checked, covered, needed = [], 0, 0, set()
    for f in files:
        if not (f.startswith('tests/') and f.endswith('Test.cpp')) or f[len('tests/'):].startswith(TEST_LAYOUT_SKIP):
            continue
        checked += 1
        folder = f[len('tests/'):].rsplit('/', 1)[0].lower() if f.count('/') > 1 else ''
        subject = f.rsplit('/', 1)[1][:-len('Test.cpp')].lower()
        ok = bool(folder) and folder in dirs and subject in dirs[folder]
        if folder and folder in dirs and not ok:
            with open(os.path.join(src, f), encoding='utf-8', errors='replace') as fh:
                for ln in fh:
                    m = INCLUDE_RX.match(ln)
                    if m:
                        c = index.candidates(m.group(1).replace('\\', '/'))
                        if len(c) == 1 and c[0].rsplit('/', 1)[0].lower() == folder:
                            ok = True
                            break
        if not ok:
            if 'src/' + f in listed:
                needed.add('src/' + f)
                covered += 1
            else:
                misplaced.append('src/' + f)
    stale = [r for r in rows if r not in needed]
    out('layout: test layout: %d of %d test file(s) not in the folder that mirrors their subject%s'
        % (len(misplaced), checked, ' (%d more on the allow-list)' % covered if covered else ''))
    for f in misplaced:
        out('  %s' % f)
    for p in problems:
        out('layout: test layout: %s' % p)
    for r in stale:
        out('layout: test layout: %s is on the allow-list but %s: delete the row'
            % (r, 'does not exist' if r[len('src/'):] not in low.values() else
               'sits in the folder that mirrors its subject, or is left out'))
    return len(misplaced) + len(problems) + len(stale)


def check(root, allow_path, out=print, renamed=None, ceiling=BARE_CEILING, table=False, tests=False):
    """The gate: 0 when the tree's violations are exactly the list's and the bare-include count is the
    ceiling (None: not gated), 1 otherwise; `tests`: the test-layout check too."""
    try:
        result = scan(root)
    except GateError as e:
        out('CheckLayout: FAIL: %s' % e)
        return 1
    entries, list_errors, reasons, _, _ = read_allow(allow_path)
    errors = result['errors'] + list_errors
    edges = result['edges']
    if renamed:
        renames, rename_errors = read_renames(renamed, result['files'])
        errors += rename_errors
        entries, reasons, fan, unused, carry_errors = carry(edges, entries, reasons, renames)
        errors += carry_errors
        report_carry(renames, fan, unused, out)
    keys, new, moved, stale, (tree_n, list_n), sole = compare(gated(edges), entries)
    allow_rel = os.path.relpath(allow_path, root).replace(os.sep, '/')
    if not errors:
        summary(result, out)
    for e in errors:
        out('CheckLayout: ERROR: %s' % e)
    headings = {
        'against': 'new include edge(s) against section 1 of design/architecture.md (an upward or forbidden '
                   'include) that the allow-list does not hold, keyed per includer file and header -- fix them, '
                   'do not list them:',
        'seam': 'new include edge(s) into a gated seam (entities/player, spells/aura; section 1: "only two '
                'seams are gated") that the allow-list does not hold, keyed per includer file and header -- '
                'fix them, do not list them:'}
    for kind in GATED:
        mine = [k for k in new if keys[k][0] == kind]
        if mine:
            out('CheckLayout: %d %s' % (len(mine), headings[kind]))
        for k in mine:
            key = edges[k][1]
            out('  %s -> %s   [%s: %s -> %s] the header has %d %s includer file(s) in the tree, %d listed'
                % (k[0], k[1], kind, key[0], key[1], tree_n[(edges[k], k[1])], '%s -> %s' % key,
                   list_n[(edges[k], k[1])]))
    if moved:
        out('CheckLayout: %d against-the-rule or seam line(s) changed includer file inside one layer pair, the '
            'header\'s count did not grow -- moved: replace the old line with the new one in %s:'
            % (len(moved), allow_rel))
        for old, k in moved:
            kind, key = edges[k]
            note = ''
            if old in reasons:
                note = ('   (its reason moves with it: %s)' if old in sole else
                        '   (its reason, which --generate drops: more than one line moved under this layer pair and '
                        'header, so give each new line its reason by hand: %s)') % reasons[old]
            out('  moved: replace the old line %s -> %s with %s -> %s   [%s: %s -> %s]%s'
                % (old[0], old[1], k[0], k[1], kind, key[0], key[1], note))
    if stale:
        out('CheckLayout: %d allow-list line(s) name an edge that is gone from the tree or is allowed now -- '
            'delete them (%s):' % (len(stale), allow_rel))
        for e in stale:
            note = ''
            if line_kind(e) == 'sideways' or ' [' in e[0]:
                note = '   [sideways edges are reported, not listed]'
            if e in reasons:
                note += '   (its reason goes with it: %s)' % reasons[e]
            out('  %s -> %s%s' % (e[0], e[1], note))
    bare_ok = True if errors else bare_report(result, ceiling, table, out)
    tests_bad = tests and not errors and test_layout(
        root, out, os.path.join(os.path.dirname(os.path.abspath(allow_path)), TEST_ALLOW_NAME)) > 0
    if errors or new or moved or stale or not bare_ok or tests_bad:
        out('CheckLayout: FAIL')
        return 1
    per = collections.Counter(kind for kind, _ in keys.values())
    sideways = sum(1 for kind, _ in result['edges'].values() if kind == 'sideways')
    out('CheckLayout: OK: %d list lines (%d against + %d seam per includer file and header), all %d on the '
        'allow-list; %d sideways edge(s) between domain peers reported, not gated'
        % (len(keys), per['against'], per['seam'], len(entries), sideways))
    return 0


def generate(root, allow_path, out=print, renamed=None):
    try:
        result = scan(root)
    except GateError as e:
        out('CheckLayout: FAIL: %s' % e)
        return 1
    if result['errors']:
        for e in result['errors']:
            out('CheckLayout: ERROR: %s' % e)
        out('CheckLayout: the list is not written while the tree has errors')
        return 1
    old, errors, reasons, lost, replaced = read_allow(allow_path)
    if renamed:
        renames, rename_errors = read_renames(renamed, result['files'])
        if not rename_errors:
            old, reasons, fan, unused, rename_errors = carry(result['edges'], old, reasons, renames)
            report_carry(renames, fan, unused, out)
        if rename_errors:
            for e in rename_errors:
                out('CheckLayout: ERROR: %s' % e)
            out('CheckLayout: the list is not written while the rename map has errors')
            return 1
    if lost:
        for e in errors:
            out('CheckLayout: ERROR: %s' % e)
        out('CheckLayout: the list is not written: it would lose these "#" lines: %s (make each one a reason '
            'directly above its entry, or delete it)' % ' | '.join(lost))
        return 1
    entries = set(keys_of(result['edges']))
    carried, dropped = [], []
    _, _, moves, _, _, sole = compare(result['edges'], old)
    for was, now in moves:
        if was in reasons and now not in reasons:
            if was in sole:
                reasons[now] = reasons[was]
                carried.append((was, now))
            else:
                dropped.append(was)
    with open(allow_path, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write(format_allow(entries, reasons))
    added, removed = sorted(entries - old), sorted(old - entries)
    for e in added:
        out('  + %s -> %s' % e)
    for e in removed:
        out('  - %s -> %s%s' % (e[0], e[1], '   (and its reason: %s)' % reasons[e] if e in reasons else ''))
    for was, now in carried:
        out('  reason moved from %s -> %s to %s -> %s: %s' % (was + now + (reasons[now],)))
    for was in dropped:
        out('  reason NOT carried from %s -> %s (more than one line moved under its layer pair and header; give '
            'each new line its reason by hand): %s' % (was + (reasons[was],)))
    for line in replaced:
        out('  header line replaced by the tool\'s header: %s' % line)
    summary(result, out)
    out('CheckLayout: wrote %d lines to %s (+%d, -%d)' % (len(entries), allow_path, len(added), len(removed)))
    return 0


SELF_TREE = {
    'src/shared/Common.h': '#include <vector>\n#include "Define.h"\n',
    'src/shared/Define.h': '#include <cstdint>\n',
    'src/shared/Common.cpp': '#include "Common.h"\n#include "BuildInfo.h"\n',
    'src/shared/BuildInfo.h.in': '',
    'src/proto/WorldPacket.h': '#include "Common.h"\n',
    'src/game/entities/Unit.h': '#include "Common.h"\n',
    'src/game/entities/Unit.cpp': '#include "Unit.h"\n#include "zlib.h"\n',
    'src/game/entities/player/Player.h': '#include "Unit.h"\n',
    'src/game/entities/player/Player.cpp': '#include "Player.h"\n#include "entities/Unit.h"\n',
    'src/game/data/Store.cpp': '#include "Unit.h"\n',
    'src/game/spells/auras/SpellAuras.h': '#include "Common.h"\n',
    'src/game/spells/pipeline/Spell.cpp': '#include "Unit.h"\n#include "WorldPacket.h"\n',
    'src/game/maps/Map.cpp': '#include "Map.h"\n#include "Unit.h"\n#include "Player.h"\n#include "Map.h"\n',
    'src/game/maps/Map.h': '#include "Common.h"\n',
    'src/game/pchdef.h': '#include "Unit.h"\n',
    'src/tests/UnitTest.cpp': '#include "Unit.h"\n#include "Player.h"\n#include "WorldPacket.h"\n#include "ToolDefs.h"\n',
    'src/tools/Extractor.cpp': '#include "NoSuchHeader.h"\n',
    'src/tools/ToolDefs.h': '',
    'dep/zlib/zlib.h': '',
}
SELF_ALLOW = [('src/game/data/Store.cpp', 'src/game/entities/Unit.h'),
              ('src/game/maps/Map.cpp', 'src/game/entities/player/Player.h'),
              ('src/game/spells/pipeline/Spell.cpp', 'src/proto/WorldPacket.h')]


def self_test():
    global SEAM_SAME_PEER
    failures, rows = [], []
    gate = globals()['check']

    def check(*args, **kw):
        kw.setdefault('ceiling', None)   # the fixtures are not the repository: the bare ceiling is off unless a row sets it
        return gate(*args, **kw)

    def expect(cond, what):
        if not cond:
            failures.append(what)

    def build(tmp, tree, allow, test_allow=''):
        for rel, text in tree.items():
            p = os.path.join(tmp, *rel.split('/'))
            os.makedirs(os.path.dirname(p), exist_ok=True)
            with open(p, 'w', encoding='utf-8') as fh:
                fh.write(text)
        ap = os.path.join(tmp, *ALLOW_REL.split('/'))
        os.makedirs(os.path.dirname(ap), exist_ok=True)
        with open(ap, 'w', encoding='utf-8') as fh:
            fh.write(allow if isinstance(allow, str) else format_allow(allow))
        if test_allow is not None:
            with open(os.path.join(os.path.dirname(ap), TEST_ALLOW_NAME), 'w', encoding='utf-8') as fh:
                fh.write(TEST_ALLOW_HEADER + '\n' + test_allow)
        return ap

    def run(label, tree, allow, want, needles=(), absent=(), test_allow='', **opts):
        needles = [needles] if isinstance(needles, str) else list(needles)
        absent = [absent] if isinstance(absent, str) else list(absent)
        with tempfile.TemporaryDirectory() as tmp:
            ap = build(tmp, tree, allow, test_allow)
            got = []
            rc = check(tmp, ap, out=got.append, **opts)
            text = '\n'.join(got)
            missing = [n for n in needles if n not in text]
            present = [n for n in absent if n in text]
            ok = rc == want and not missing and not present
            rows.append(label)
            print('self-test: %-66s %s (exit %d)' % (label, 'PASS' if ok else 'FAIL', rc))
            expect(ok, '%s: exit %d, expected %d%s%s\n%s' % (label, rc, want, ''.join(
                ', missing "%s"' % n for n in missing), ''.join(', unexpected "%s"' % n for n in present), text))
            return text

    def with_file(rel, text):
        t = dict(SELF_TREE)
        t[rel] = text
        return t

    run('the clean fixture passes (tools/ is not scanned)', SELF_TREE, SELF_ALLOW, 0,
        ['CheckLayout: OK: 3 list lines (2 against + 1 seam per includer file and header), all 3 on the '
         'allow-list; 2 sideways edge(s) between domain peers reported, not gated',
         'domain      -> proto               1 lines     1 edges',
         'data        -> domain              1 lines     1 edges',
         'maps        -> entities/player     1 lines     1 edges',
         'maps        -> entities            1 lines     1 edges',
         'sideways inside the domain tier (by layer), reported, not gated: 2 lines, 2 edges',
         '(15 allowed, 5 against/seam/sideways, 1 skipped: tests -> tools/), 1 third-party under dep/, 1 generated'])
    run('a planted upward include fails (foundation -> entities)',
        with_file('src/shared/Common.cpp', '#include "Common.h"\n#include "entities/Unit.h"\n'), SELF_ALLOW, 1,
        ['1 new include edge(s) against section 1', 'an upward or forbidden include',
         'src/shared/Common.cpp -> src/game/entities/Unit.h   [against: foundation -> domain]'])
    run('a new sideways include passes and is counted (spells -> maps)',
        with_file('src/game/spells/pipeline/Spell.cpp', '#include "Unit.h"\n#include "WorldPacket.h"\n#include "Map.h"\n'),
        SELF_ALLOW, 0, ['spells      -> maps                1 lines     1 edges',
                        '3 sideways edge(s) between domain peers reported, not gated'], 'new include edge(s)')
    run('a new include into a gated seam fails as against',
        with_file('src/game/spells/pipeline/Spell.cpp', '#include "WorldPacket.h"\n#include "Player.h"\n'),
        SELF_ALLOW, 1, ['1 new include edge(s) into a gated seam', '[seam: spells -> entities/player]'])
    run('a removed edge with a stale list entry fails',
        with_file('src/game/spells/pipeline/Spell.cpp', '#include "Unit.h"\n'), SELF_ALLOW, 1,
        'allow-list line(s) name an edge that is gone')
    run('an allowed edge added is fine (session, same peer)',
        dict(SELF_TREE, **{'src/game/session/WorldSession.cpp': '#include "Player.h"\n#include "WorldPacket.h"\n',
                           'src/game/entities/Creature.cpp': '#include "Unit.h"\n#include "entities/Unit.h"\n'}),
        SELF_ALLOW, 0, 'CheckLayout: OK')
    run('an unclassified file fails', with_file('src/weird/Thing.cpp', '#include "Common.h"\n'), SELF_ALLOW, 1,
        'src/weird/Thing.cpp: no RULES row classifies this file')
    run('a system include is ignored (<entities/Unit.h> too)',
        with_file('src/shared/Define.h', '#include <cstdint>\n#include <entities/Unit.h>\n#include <map>\n'),
        SELF_ALLOW, 0, 'CheckLayout: OK')
    run('a quoted header the tree does not have fails',
        with_file('src/game/maps/Map.h', '#include "Common.h"\n#include "Gone.h"\n'), SELF_ALLOW, 1,
        '#include "Gone.h" names a header the tree does not have')
    run('an ambiguous spelling fails', dict(SELF_TREE, **{'src/game/maps/Grid.h': '', 'src/game/entities/Grid.h': '',
                                                          'src/shared/Use.cpp': '#include "Grid.h"\n'}),
        SELF_ALLOW, 1, 'is ambiguous')
    run('relative first picks the includer\'s own World.h',
        dict(SELF_TREE, **{'src/game/maps/World.h': '', 'src/game/app/World.h': '',
                           'src/game/maps/Group.cpp': '#include "World.h"\n'}),
        SELF_ALLOW, 0, 'CheckLayout: OK')
    run('a spelling matches at a directory boundary only',
        dict(SELF_TREE, **{'src/game/GameObject/X.h': '',
                           'src/game/maps/Map.h': '#include "Common.h"\n#include "Object/X.h"\n'}),
        SELF_ALLOW, 1, 'src/game/maps/Map.h: #include "Object/X.h" names a header the tree does not have')
    run('candidates differing only in case are ambiguous',
        dict(SELF_TREE, **{'src/game/maps/Foo.h': '', 'src/game/entities/foo.h': '',
                           'src/shared/Use.cpp': '#include "Foo.h"\n'}),
        SELF_ALLOW, 1, 'src/shared/Use.cpp: #include "Foo.h" is ambiguous, 2 files under src/ end with it '
                       '(src/game/entities/foo.h, src/game/maps/Foo.h)')
    run('two candidates, one in the includer\'s top dir, fail',
        dict(SELF_TREE, **{'src/proto/NewCodec.h': '', 'src/motion/movement/NewCodec.h': '',
                           'src/game/maps/Map.h': '#include "Common.h"\n#include "NewCodec.h"\n'}),
        SELF_ALLOW, 1, 'src/game/maps/Map.h: #include "NewCodec.h" is ambiguous, 2 files under src/ end with it '
                       '(src/motion/movement/NewCodec.h, src/proto/NewCodec.h)')
    run('a malformed list line fails', SELF_TREE, format_allow(SELF_ALLOW) + 'src/x.cpp src/y.h\n', 1,
        'not "<includer> -> <header>"')
    run('a line listed twice fails', SELF_TREE, format_allow(SELF_ALLOW) + '%s -> %s\n' % SELF_ALLOW[0], 1,
        'listed twice')
    run('a list entry for an edge that is allowed now fails',
        SELF_TREE, SELF_ALLOW + [('src/game/entities/player/Player.cpp', 'src/game/entities/player/Player.h')], 1,
        'src/game/entities/player/Player.cpp -> src/game/entities/player/Player.h')
    run('a same-peer include into a seam follows SEAM_SAME_PEER',
        with_file('src/game/entities/Bag.cpp', '#include "Player.h"\n'), SELF_ALLOW, 1 if SEAM_SAME_PEER else 0,
        '  src/game/entities/Bag.cpp -> src/game/entities/player/Player.h   [seam: entities -> entities/player]'
        if SEAM_SAME_PEER else 'CheckLayout: OK: 3 list lines')
    run('duplicate violating lines collapse to one edge',
        with_file('src/game/maps/Map.cpp', '#include "Map.h"\n#include "Unit.h"\n#include "Player.h"\n#include "Player.h"\n'),
        SELF_ALLOW, 0, ['CheckLayout: OK: 3 list lines', 'all 3 on the allow-list',
                        'maps        -> entities/player     2 lines     1 edges'])

    run('rule 1: a new sideways file in a new directory passes and is counted',
        with_file('src/game/spells/handlers/AuraDummyWarrior.cpp', '#include "Unit.h"\n'), SELF_ALLOW, 0,
        ['CheckLayout: OK: 3 list lines', 'spells      -> entities            2 lines     2 edges'])
    run('rule 1: a sideways line listed per directory is stale and fails',
        SELF_TREE, SELF_ALLOW + [('src/game/maps [maps]', 'src/game/entities/Unit.h')], 1,
        ['1 allow-list line(s) name an edge that is gone',
         '  src/game/maps [maps] -> src/game/entities/Unit.h   [sideways edges are reported, not listed]'])
    run('rule 1: a sideways line listed per file is stale and fails',
        SELF_TREE, SELF_ALLOW + [('src/game/maps/Map.cpp', 'src/game/entities/Unit.h')], 1,
        '  src/game/maps/Map.cpp -> src/game/entities/Unit.h   [sideways edges are reported, not listed]')

    run('rule 2: a second file including a forbidden header fails',
        with_file('src/game/spells/pipeline/SpellEffects.cpp', '#include "WorldPacket.h"\n'), SELF_ALLOW, 1,
        ['1 new include edge(s) against section 1',
         '  src/game/spells/pipeline/SpellEffects.cpp -> src/proto/WorldPacket.h'
         '   [against: domain -> proto] the header has 2 domain -> proto includer file(s) in the tree, 1 '
         'listed'], 'moved:')
    run('rule 2: a second file including a seam header fails',
        with_file('src/game/maps/MapGrid.cpp', '#include "Player.h"\n'), SELF_ALLOW, 1,
        ['1 new include edge(s) into a gated seam', '  src/game/maps/MapGrid.cpp -> src/game/entities/player/Player.h'
         '   [seam: maps -> entities/player] the header has 2 maps -> entities/player includer file(s) in the '
         'tree, 1 listed'], 'moved:')

    old_wp = ('src/game/spells/pipeline/Spell.cpp', 'src/proto/WorldPacket.h')
    new_wp = ('src/game/maps/Map.cpp', 'src/proto/WorldPacket.h')
    moved_tree = dict(SELF_TREE, **{
        'src/game/spells/pipeline/Spell.cpp': '#include "Unit.h"\n',
        'src/game/maps/Map.cpp':
            '#include "Map.h"\n#include "Unit.h"\n#include "Player.h"\n#include "WorldPacket.h"\n'})
    moved_allow = [e for e in SELF_ALLOW if e != old_wp] + [new_wp]
    moved_text = ('  moved: replace the old line src/game/spells/pipeline/Spell.cpp -> src/proto/WorldPacket.h with '
                  'src/game/maps/Map.cpp -> src/proto/WorldPacket.h   [against: domain -> proto]')
    run('rule 3: a moved against line, replaced in the list, passes', moved_tree, moved_allow, 0,
        'CheckLayout: OK: 3 list lines')
    run('rule 3: a moved against line not replaced fails as moved', moved_tree, SELF_ALLOW, 1,
        ['1 against-the-rule or seam line(s) changed includer file', moved_text],
        ['new include edge(s) against', 'allow-list line(s) name an edge that is gone'])
    run('rule 3: the old line kept beside the new one fails', moved_tree, SELF_ALLOW + [new_wp], 1,
        ['1 allow-list line(s) name an edge that is gone',
         '  src/game/spells/pipeline/Spell.cpp -> src/proto/WorldPacket.h'],
        'moved:')
    run('rule 3: the old include kept, a second includer: count grew, fails',
        with_file('src/game/maps/Map.cpp', moved_tree['src/game/maps/Map.cpp']), SELF_ALLOW, 1,
        ['  src/game/maps/Map.cpp -> src/proto/WorldPacket.h   [against: domain -> proto] the header has 2 '
         'domain -> proto '
         'includer file(s) in the tree, 1 listed'], 'moved:')
    two_new = dict(moved_tree, **{
        'src/game/entities/Unit.cpp': '#include "Unit.h"\n#include "zlib.h"\n#include "WorldPacket.h"\n'})
    run('rule 3: two includers for one deleted line fail (list untouched)', two_new, SELF_ALLOW, 1,
        ['  moved: replace the old line src/game/spells/pipeline/Spell.cpp -> src/proto/WorldPacket.h with '
         'src/game/entities/Unit.cpp -> src/proto/WorldPacket.h   [against: domain -> proto]',
         '  src/game/maps/Map.cpp -> src/proto/WorldPacket.h   [against: domain -> proto] the header '
         'has 2 domain -> proto includer file(s) in the tree, 1 listed'])
    run('rule 3: two includers for one deleted line fail (line replaced)', two_new, moved_allow, 1,
        '  src/game/entities/Unit.cpp -> src/proto/WorldPacket.h   [against: domain -> proto] the header has 2 '
        'domain -> proto '
        'includer file(s) in the tree, 1 listed', 'moved:')
    old_pl = ('src/game/maps/Map.cpp', 'src/game/entities/player/Player.h')
    new_pl = ('src/game/maps/MapGrid.cpp', 'src/game/entities/player/Player.h')
    seam_tree = dict(SELF_TREE, **{
        'src/game/maps/Map.cpp': '#include "Map.h"\n#include "Unit.h"\n',
        'src/game/maps/MapGrid.cpp': '#include "Player.h"\n'})
    run('rule 3: a moved seam line, replaced in the list, passes', seam_tree,
        [e for e in SELF_ALLOW if e != old_pl] + [new_pl], 0, 'CheckLayout: OK: 3 list lines')
    run('rule 3: a moved seam line not replaced fails as moved', seam_tree, SELF_ALLOW, 1,
        '  moved: replace the old line src/game/maps/Map.cpp -> src/game/entities/player/Player.h with '
        'src/game/maps/MapGrid.cpp -> src/game/entities/player/Player.h   [seam: maps -> entities/player]',
        'new include edge(s) into a gated seam')
    run('rule 3: a move does not cross kinds (seam line, against includer)',
        dict(SELF_TREE, **{'src/game/maps/Map.cpp': '#include "Map.h"\n#include "Unit.h"\n',
                           'src/game/data/dbc/DBCStores.cpp': '#include "Player.h"\n'}), SELF_ALLOW, 1,
        ['  src/game/data/dbc/DBCStores.cpp -> src/game/entities/player/Player.h   [against: data -> domain]',
         '  src/game/maps/Map.cpp -> src/game/entities/player/Player.h'], 'moved:')
    run('rule 3: a move does not cross headers (stale H1 line, new H2 edge)',
        dict(SELF_TREE, **{'src/proto/Opcodes.h': '#include "Common.h"\n',
                           'src/game/spells/pipeline/Spell.cpp': '#include "Unit.h"\n',
                           'src/game/maps/Map.cpp':
                               '#include "Map.h"\n#include "Unit.h"\n#include "Player.h"\n#include "Opcodes.h"\n'}),
        SELF_ALLOW, 1,
        ['1 new include edge(s) against', '  src/game/maps/Map.cpp -> src/proto/Opcodes.h   [against: domain -> '
         'proto] the header has 1 domain -> proto includer file(s) in the tree, 0 listed',
         '1 allow-list line(s) name an edge that is gone',
         '  src/game/spells/pipeline/Spell.cpp -> src/proto/WorldPacket.h'],
        'moved:')
    run('rule 3: a move does not cross layer pairs (against)',
        dict(SELF_TREE, **{'src/game/spells/pipeline/Spell.cpp': '#include "Unit.h"\n',
                           'src/game/data/world/ObjectMgr.cpp': '#include "WorldPacket.h"\n'}), SELF_ALLOW, 1,
        ['  src/game/data/world/ObjectMgr.cpp -> src/proto/WorldPacket.h   [against: data -> proto] the header has 1 '
         'data -> proto includer file(s) in the tree, 0 listed',
         '  src/game/spells/pipeline/Spell.cpp -> src/proto/WorldPacket.h'], 'moved:')
    run('rule 3: a move does not cross layer pairs (seam)',
        dict(SELF_TREE, **{'src/game/maps/Map.cpp': '#include "Map.h"\n#include "Unit.h"\n',
                           'src/game/spells/pipeline/Spell.cpp':
                               '#include "Unit.h"\n#include "WorldPacket.h"\n#include "Player.h"\n'}),
        SELF_ALLOW, 1,
        ['  src/game/spells/pipeline/Spell.cpp -> src/game/entities/player/Player.h   [seam: spells -> entities/player]',
         '  src/game/maps/Map.cpp -> src/game/entities/player/Player.h'], 'moved:')
    # Bare includes: SELF_TREE holds 9 (core 6: Player.h, Store.cpp, Spell.cpp, Map.cpp twice, pchdef.h; tests 3:
    # Unit.h, Player.h and ToolDefs.h, which is no tool's root file). Not bare: a header in the includer's own directory,
    # a path from src/game, a root's own file (Common.h from src/shared, WorldPacket.h from src/proto), a path
    # from a tool's root.
    map_qualified = with_file('src/game/maps/Map.cpp', '#include "Map.h"\n#include "entities/Unit.h"\n#include "Player.h"\n')
    run('bare: the count at the ceiling passes, the table lists the areas', SELF_TREE, SELF_ALLOW, 0,
        ['layout: bare includes: 9, at the ceiling of 9 (core 6, classes 0, harness 0, tests 3, legacy 0, scripts 0, '
         'other 0)', 'layout:   core          6', 'layout:   tests         3', 'layout:   total         9'],
        ceiling=9, table=True)
    run('bare: the table is off without --bare', SELF_TREE, SELF_ALLOW, 0, 'bare includes: 9, at the ceiling of 9',
        'bare includes by area', ceiling=9)
    run('bare: a count above the ceiling fails', SELF_TREE, SELF_ALLOW, 1,
        ['9 bare include(s), above the ceiling of 8', 'CheckLayout: FAIL'], 'CheckLayout: OK', ceiling=8)
    run('bare: a scratch bare include fails',
        dict(SELF_TREE, **{'src/game/entities/Creature.h': '',
                           'src/game/maps/Map.h': '#include "Common.h"\n#include "Creature.h"\n'}),
        SELF_ALLOW, 1, ['10 bare include(s), above the ceiling of 9', 'by its path from its library root'], ceiling=9)
    run('bare: a bare include turned into a qualified one asks for a lower ceiling', map_qualified, SELF_ALLOW, 1,
        ['8 bare include(s), below the ceiling of 9: lower BARE_CEILING in src/tests/tools/layout_gate.py to 8',
         'CheckLayout: FAIL'], 'CheckLayout: OK', ceiling=9)
    run('bare: the lowered ceiling passes', map_qualified, SELF_ALLOW, 0, 'bare includes: 8, at the ceiling of 8',
        ceiling=8)
    run('bare: a path relative to the includer is not bare',
        with_file('src/game/maps/Map.cpp', '#include "Map.h"\n#include "../entities/Unit.h"\n#include "Player.h"\n'),
        SELF_ALLOW, 0, 'bare includes: 8, at the ceiling of 8', ceiling=8)
    run('bare: a path from a tool\'s root is not bare',
        dict(SELF_TREE, **{'src/tools/loadtest/src/Net.h': '', 'src/tests/NetTest.cpp': '#include "Net.h"\n'}),
        SELF_ALLOW, 0, 'bare includes: 9, at the ceiling of 9', ceiling=9)
    run('bare: an include in an #if 0 block is counted',
        with_file('src/game/maps/Map.cpp',
                  '#include "Map.h"\n#if 0\n#include "Unit.h"\n#endif\n#include "Unit.h"\n#include "Player.h"\n'),
        SELF_ALLOW, 1, '10 bare include(s), above the ceiling of 9', ceiling=9)
    run('bare: not gated where the caller gives no ceiling', SELF_TREE, SELF_ALLOW, 0, 'CheckLayout: OK',
        'bare include')

    run('bare: the spelling with the tool folder in front is bare',
        dict(SELF_TREE, **{'src/tools/loadtest/src/Net.h': '', 'src/tests/NetTest.cpp': '#include "src/Net.h"\n'}),
        SELF_ALLOW, 1, '10 bare include(s), above the ceiling of 9', ceiling=9)
    run('bare: a quoted include in a precompiled header counts',
        with_file('src/game/pchdomain.h', '#include "Unit.h"\n'), SELF_ALLOW, 1,
        '10 bare include(s), above the ceiling of 9', ceiling=9)
    run('bare: an angle include of a project header counts',
        with_file('src/game/maps/Map.h', '#include "Common.h"\n#include <Unit.h>\n'), SELF_ALLOW, 1,
        '10 bare include(s), above the ceiling of 9', ceiling=9)
    run('bare: an angle include from a root, a system, a dep/ or a generated header does not',
        with_file('src/game/maps/Map.h',
                  '#include <Common.h>\n#include <entities/Unit.h>\n#include <vector>\n#include <zlib.h>\n'
                  '#include <BuildInfo.h>\n'), SELF_ALLOW, 0, 'bare includes: 9, at the ceiling of 9', ceiling=9)
    run('bare: a project header named like a system header is not counted in angle brackets',
        dict(SELF_TREE, **{'src/game/entities/time.h': '',
                           'src/game/maps/Map.h': '#include "Common.h"\n#include <time.h>\n'}),
        SELF_ALLOW, 0, 'bare includes: 9, at the ceiling of 9', ceiling=9)

    # --test-layout: a test sits in the folder of src/tests that mirrors its subject's folder under src/.
    mirrored = {k: v for k, v in SELF_TREE.items() if k != 'src/tests/UnitTest.cpp'}
    mirrored['src/tests/game/entities/UnitTest.cpp'] = '#include "Unit.h"\n'
    run('test-layout: off unless asked, a flat test passes', SELF_TREE, SELF_ALLOW, 0, 'CheckLayout: OK',
        'test layout')
    run('test-layout: a flat test fails and is named', SELF_TREE, SELF_ALLOW, 1,
        ['layout: test layout: 1 of 1 test file(s) not in the folder that mirrors their subject',
         '  src/tests/UnitTest.cpp', 'CheckLayout: FAIL'], tests=True)
    run('test-layout: a test in its subject\'s folder passes', mirrored, SELF_ALLOW, 0,
        ['layout: test layout: 0 of 1 test file(s)', 'CheckLayout: OK'], tests=True)
    run('test-layout: a test in a folder that holds no such subject fails',
        dict(mirrored, **{'src/tests/game/maps/UnitTest.cpp': '#include "Common.h"\n'}), SELF_ALLOW, 1,
        ['1 of 2 test file(s)', '  src/tests/game/maps/UnitTest.cpp'], '  src/tests/game/entities/UnitTest.cpp',
        tests=True)
    run('test-layout: the folder of a header the test includes counts',
        dict(mirrored, **{'src/tests/game/entities/player/PlayerBagTest.cpp': '#include "Player.h"\n'}),
        SELF_ALLOW, 0, '0 of 2 test file(s)', tests=True)
    run('test-layout: a folder with no src/ counterpart fails',
        dict(mirrored, **{'src/tests/nowhere/UnitTest.cpp': '#include "Unit.h"\n'}), SELF_ALLOW, 1,
        '  src/tests/nowhere/UnitTest.cpp', tests=True)
    run('test-layout: the class tests and the helper folders are left out',
        dict(mirrored, **{'src/tests/spells/mage/MageTest.cpp': '', 'src/tests/support/HelperTest.cpp': ''}),
        SELF_ALLOW, 0, '0 of 1 test file(s)', tests=True)
    # The test-layout allow-list: a flat test that is a row passes; a row for a test that is gone, that passes
    # already, with no reason or out of order fails.
    flat_row = '# no single subject\nsrc/tests/UnitTest.cpp\n'
    run('test-layout: a flat test on the allow-list passes and is counted', SELF_TREE, SELF_ALLOW, 0,
        ['layout: test layout: 0 of 1 test file(s) not in the folder that mirrors their subject (1 more on the '
         'allow-list)', 'CheckLayout: OK'], test_allow=flat_row, tests=True)
    run('test-layout: a row whose test does not exist fails',
        SELF_TREE, SELF_ALLOW, 1,
        'src/tests/GoneTest.cpp is on the allow-list but does not exist: delete the row',
        test_allow='# was removed\nsrc/tests/GoneTest.cpp\n\n' + flat_row, tests=True)
    run('test-layout: a row whose test already passes fails', mirrored, SELF_ALLOW, 1,
        'src/tests/game/entities/UnitTest.cpp is on the allow-list but sits in the folder that mirrors its subject',
        test_allow='# not needed\nsrc/tests/game/entities/UnitTest.cpp\n', tests=True)
    run('test-layout: a row with no reason fails', SELF_TREE, SELF_ALLOW, 1,
        'the row has no reason line directly above it: src/tests/UnitTest.cpp',
        test_allow='src/tests/UnitTest.cpp\n', tests=True)
    run('test-layout: a reason not directly above its row fails', SELF_TREE, SELF_ALLOW, 1,
        'a reason line not directly above a row: # no single subject',
        test_allow='# no single subject\n\nsrc/tests/UnitTest.cpp\n', tests=True)
    run('test-layout: rows out of order fail',
        dict(SELF_TREE, **{'src/tests/AaaTest.cpp': '#include "Common.h"\n'}), SELF_ALLOW, 1,
        'the rows are not sorted: src/tests/AaaTest.cpp comes after src/tests/UnitTest.cpp',
        test_allow=flat_row + '# no single subject either\nsrc/tests/AaaTest.cpp\n', tests=True)
    run('test-layout: a row listed twice fails', SELF_TREE, SELF_ALLOW, 1, 'listed twice: src/tests/UnitTest.cpp',
        test_allow=flat_row + flat_row, tests=True)
    run('test-layout: a missing allow-list fails', SELF_TREE, SELF_ALLOW, 1,
        'test-layout allow-list', test_allow=None, tests=True)
    run('test-layout: the allow-list is not read unless asked', SELF_TREE, SELF_ALLOW, 0, 'CheckLayout: OK',
        'allow-list but', test_allow='# gone\nsrc/tests/GoneTest.cpp\n')
    run('a zero scan fails', {'src/README': 'x', 'dep/zlib/zlib.h': ''}, [], 1, 'found no C/C++ file')
    with tempfile.TemporaryDirectory() as tmp:
        ap = build(tmp, SELF_TREE, [])
        got = []
        rc = generate(tmp, ap, out=got.append)
        rc2 = check(tmp, ap, out=got.append)
        ok = rc == 0 and rc2 == 0 and read_allow(ap)[0] == set(SELF_ALLOW)
        rows.append('generate')
        print('self-test: %-66s %s' % ('--generate writes what --check then passes', 'PASS' if ok else 'FAIL'))
        expect(ok, 'generate/check round trip: %d %d\n%s' % (rc, rc2, '\n'.join(got)))

    def generated(tree, allow):
        """--generate on a fixture: its exit, the list it leaves and its output."""
        with tempfile.TemporaryDirectory() as tmp:
            ap = build(tmp, tree, allow)
            got = []
            rc = generate(tmp, ap, out=got.append)
            with open(ap, encoding='utf-8') as fh:
                text = fh.read()
            rc2 = check(tmp, ap, out=got.append)
            return rc, text, got, rc2, read_allow(ap)[2]

    def row(label, ok, detail):
        rows.append(label)
        print('self-test: %-66s %s' % (label, 'PASS' if ok else 'FAIL'))
        expect(ok, '%s: %s' % (label, detail))

    row('bare: the plain --check is gated (the default ceiling is BARE_CEILING)',
        isinstance(BARE_CEILING, int) and BARE_CEILING >= 0 and gate.__defaults__[2] == BARE_CEILING,
        'check defaults %r' % (gate.__defaults__,))

    why, first = '# Map.cpp reads the player', '# the first entry, right below the header'
    reasoned = format_allow(SELF_ALLOW, {SELF_ALLOW[0]: first, SELF_ALLOW[1]: why})
    rc, text, got, rc2, kept = generated(SELF_TREE, reasoned)
    row('reason lines survive --generate (the first entry\'s too)',
        rc == 0 and rc2 == 0 and text == reasoned and '%s\n%s -> %s\n' % ((why,) + SELF_ALLOW[1]) in text
        and kept == {SELF_ALLOW[0]: first, SELF_ALLOW[1]: why}, '%d %d\n%s\n%s' % (rc, rc2, text, '\n'.join(got)))
    gone_tree = with_file('src/game/maps/Map.cpp', '#include "Map.h"\n#include "Unit.h"\n')
    run('a reason whose entry is gone fails with the stale entry', gone_tree, reasoned, 1,
        ['1 allow-list line(s) name an edge that is gone',
         '  src/game/maps/Map.cpp -> src/game/entities/player/Player.h   (its reason goes with it: %s)' % why])
    rc, text, got, _, _ = generated(gone_tree, reasoned)
    row('--generate drops a reason with its entry',
        rc == 0 and why not in text and text == format_allow(SELF_ALLOW[:1] + SELF_ALLOW[2:], {SELF_ALLOW[0]: first})
        and '  - src/game/maps/Map.cpp -> src/game/entities/player/Player.h   (and its reason: %s)' % why in got,
        '%d\n%s\n%s' % (rc, text, '\n'.join(got)))
    moved_seam = [e for e in SELF_ALLOW if e != old_pl] + [new_pl]
    run('a moved seam line names its reason', seam_tree, reasoned, 1,
        '  moved: replace the old line src/game/maps/Map.cpp -> src/game/entities/player/Player.h with '
        'src/game/maps/MapGrid.cpp -> src/game/entities/player/Player.h   [seam: maps -> entities/player]'
        '   (its reason moves with it: %s)' % why)
    rc, text, got, rc2, kept = generated(seam_tree, reasoned)
    row('--generate carries a moved line\'s reason to the new line',
        rc == 0 and rc2 == 0 and text == format_allow(moved_seam, {SELF_ALLOW[0]: first, new_pl: why})
        and kept == {SELF_ALLOW[0]: first, new_pl: why},
        '%d %d\n%s\n%s' % (rc, rc2, text, '\n'.join(got)))
    rc, text, got, _, kept = generated(SELF_TREE, format_allow(SELF_ALLOW))
    row('the header\'s "#" lines are not reasons', rc == 0 and kept == {}, '%d %r' % (rc, kept))
    r1, r2 = '# Spell.cpp sends a packet', '# MapPacket.cpp sends a packet'
    two_line = ('src/game/maps/MapPacket.cpp', 'src/proto/WorldPacket.h')
    two_allow = format_allow(SELF_ALLOW + [two_line], {SELF_ALLOW[0]: first, old_wp: r1, two_line: r2})
    two_before = dict(SELF_TREE, **{'src/game/maps/MapPacket.cpp': '#include "WorldPacket.h"\n'})
    two_moved = dict(SELF_TREE, **{'src/game/spells/pipeline/Spell.cpp': '#include "Unit.h"\n',
                                   'src/game/maps/AMapPacket.cpp': '#include "WorldPacket.h"\n',
                                   'src/game/spells/ZSpellPacket.cpp': '#include "WorldPacket.h"\n'})
    run('two moves, one header: the baseline list passes', two_before, two_allow, 0, 'CheckLayout: OK')
    run('two moves, one header: --check names both reasons, not moving', two_moved, two_allow, 1,
        ['with src/game/maps/AMapPacket.cpp -> src/proto/WorldPacket.h   [against: domain -> proto]   (its reason, '
         'which --generate drops: more than one line moved under this layer pair and header, so give each new '
         'line its reason by hand: %s)' % r2, 'give each new line its reason by hand: %s)' % r1],
        'its reason moves with it')
    rc, text, got, rc2, kept = generated(two_moved, two_allow)
    row('two moves, one header: --generate carries no reason, names both',
        rc == 0 and rc2 == 0 and kept == {SELF_ALLOW[0]: first}
        and any('reason NOT carried from src/game/spells/pipeline/Spell.cpp -> src/proto/WorldPacket.h' in g
                and g.endswith(r1) for g in got)
        and any('reason NOT carried from src/game/maps/MapPacket.cpp -> src/proto/WorldPacket.h' in g
                and g.endswith(r2) for g in got), '%d %d %r\n%s' % (rc, rc2, kept, '\n'.join(got)))
    no_blank = reasoned.replace(ALLOW_HEADER + '\n', ALLOW_HEADER, 1)
    run('a reason right below the header, no blank line, fails', SELF_TREE, no_blank, 1,
        ['the list does not start with a header block and one blank line',
         'a "#" line in a header block with no blank line after it: %s -- add the blank line after the header, '
         'then the line becomes a reason or an error' % first])
    rc, text, got, _, _ = generated(SELF_TREE, no_blank)
    row('--generate keeps that list as it is (the line is not deleted)', rc == 1 and text == no_blank,
        '%d\n%s' % (rc, '\n'.join(got)))
    above = '# above the header\n' + reasoned
    run('a "#" line above the header is part of the header block', SELF_TREE, above, 0, 'CheckLayout: OK')
    rc, text, got, rc2, _ = generated(SELF_TREE, above)
    row('--generate replaces that header block and names the line', rc == 0 and rc2 == 0 and text == reasoned
        and '  header line replaced by the tool\'s header: # above the header' in got, '%d\n%s' % (rc, '\n'.join(got)))
    reworded = reasoned.replace('After removing or moving edges', 'After removing, moving or splitting edges', 1)
    run('a reworded header line passes --check', SELF_TREE, reworded, 0, 'CheckLayout: OK')
    rc, text, got, rc2, kept = generated(SELF_TREE, reworded)
    row('--generate repairs a reworded header line, reasons kept', rc == 0 and rc2 == 0 and text == reasoned
        and kept == {SELF_ALLOW[0]: first, SELF_ALLOW[1]: why}
        and any(g.startswith('  header line replaced by the tool\'s header: # After removing, moving') for g in got),
        '%d\n%s' % (rc, '\n'.join(got)))
    old_header = ALLOW_HEADER + ''.join('%s -> %s\n' % e for e in sorted(SELF_ALLOW))
    run('a header with no blank line after it fails', SELF_TREE, old_header, 1,
        'the list does not start with a header block and one blank line', 'no blank line after it:')
    rc, text, got, rc2, _ = generated(SELF_TREE, old_header)
    row('--generate writes the header and its blank line', rc == 0 and rc2 == 0 and text == format_allow(SELF_ALLOW),
        '%d %d\n%s' % (rc, rc2, '\n'.join(got)))
    run('a reason with no text fails', SELF_TREE, reasoned.replace(why + '\n', '#\n'), 1,
        'a reason line with no text: #')
    run('a reason line not directly above an entry fails', SELF_TREE,
        reasoned.replace(why + '\n', why + '\n\n'), 1, 'a reason line not directly above an entry: %s' % why)
    run('two reason lines above one entry fail', SELF_TREE,
        reasoned.replace(why + '\n', '# first\n' + why + '\n'), 1, 'a reason line not directly above an entry: # first')
    run('a reason line at the end of the list fails', SELF_TREE, reasoned + '# trailing\n', 1,
        'a reason line not directly above an entry: # trailing')
    def renamed(label, tree, allow, renames, want, needles=(), absent=(), generate_too=False, written=None):
        """--check (or --generate) with a rename map; `written`: the list --generate must leave."""
        needles = [needles] if isinstance(needles, str) else list(needles)
        absent = [absent] if isinstance(absent, str) else list(absent)
        with tempfile.TemporaryDirectory() as tmp:
            ap = build(tmp, tree, allow)
            rp = os.path.join(tmp, 'renames.txt')
            with open(rp, 'w', encoding='utf-8') as fh:
                fh.write('# old path -> new path\n' + ''.join(r + '\n' if isinstance(r, str) else '%s -> %s\n' % r
                                                              for r in renames))
            got = []
            rc = (generate if generate_too else check)(tmp, ap, out=got.append, renamed=rp)
            with open(ap, encoding='utf-8') as fh:
                left = fh.read()
            text = '\n'.join(got)
            missing = [n for n in needles if n not in text]
            present = [n for n in absent if n in text]
            ok = rc == want and not missing and not present and (written is None or left == written)
            row(label, ok, 'exit %d, expected %d, missing %r, unexpected %r\n%s\n%s'
                % (rc, want, missing, present, text, left))

    def rename(tree, old, new, text=None):
        t = {k: v for k, v in tree.items() if k != old}
        t[new] = tree[old] if text is None else text
        return t

    sp, sd = 'src/game/spells/pipeline/Spell.cpp', 'src/game/spells/effects/Spell.cpp'
    moved_sp = rename(SELF_TREE, sp, sd)
    renamed('renamed: an includer moved to another directory carries its line', moved_sp, SELF_ALLOW, [(sp, sd)], 0,
            ['1 renamed file(s): 1 list line(s) carried to new paths',
             '  carried: src/game/spells/pipeline/Spell.cpp -> src/proto/WorldPacket.h  =>  '
             'src/game/spells/effects/Spell.cpp -> src/proto/WorldPacket.h', 'CheckLayout: OK: 3 list lines'])
    run('renamed: the same tree with no map fails', moved_sp, SELF_ALLOW, 1,
        '  moved: replace the old line src/game/spells/pipeline/Spell.cpp -> src/proto/WorldPacket.h with '
        'src/game/spells/effects/Spell.cpp -> src/proto/WorldPacket.h')
    pl, px = 'src/game/entities/player/Player.h', 'src/game/entities/player/core/Player.h'
    renamed('renamed: a header moved carries the lines naming it', rename(SELF_TREE, pl, px), SELF_ALLOW, [(pl, px)], 0,
            ['  carried: src/game/maps/Map.cpp -> src/game/entities/player/Player.h  =>  src/game/maps/Map.cpp -> '
             'src/game/entities/player/core/Player.h', 'CheckLayout: OK'])
    renamed('renamed: a moved file with a new include fails',
            rename(SELF_TREE, sp, sd, SELF_TREE[sp] + '#include "Player.h"\n'), SELF_ALLOW, [(sp, sd)], 1,
            '  src/game/spells/effects/Spell.cpp -> src/game/entities/player/Player.h   [seam: spells -> entities/player]')
    renamed('renamed: an old path still in the tree fails', dict(moved_sp, **{sp: SELF_TREE[sp]}), SELF_ALLOW,
            [(sp, sd)], 1, 'renames.txt:2: the old path src/game/spells/pipeline/Spell.cpp is still in the tree')
    renamed('renamed: a new path the tree does not have fails', moved_sp, SELF_ALLOW,
            [(sp, sd), ('src/game/maps/Gone.cpp', 'src/game/maps/Elsewhere.cpp')], 1,
            'renames.txt:3: the new path src/game/maps/Elsewhere.cpp is not in the tree')
    renamed('renamed: a malformed or repeated map line fails', moved_sp, SELF_ALLOW,
            [(sp, sd), sp + ' ' + sd, (sp, 'src/game/spells/effects/Other.cpp')], 1,
            ['renames.txt:3: not "<old path> -> <new path>"', 'renames.txt:4: a path renamed twice'])
    mh, mb = 'src/shared/Common.cpp', 'src/shared/CommonInit.cpp'
    renamed('renamed: a map entry no list line uses is reported', rename(moved_sp, mh, mb), SELF_ALLOW,
            [(sp, sd), (mh, mb)], 0,
            ['  renamed, no list line carried: src/shared/Common.cpp -> src/shared/CommonInit.cpp', 'CheckLayout: OK'])
    why_wp = '# Spell.cpp sends a packet'
    reasoned_sp = format_allow(SELF_ALLOW, {old_wp: why_wp})
    renamed('renamed: --generate carries the reason to the renamed line', moved_sp, reasoned_sp, [(sp, sd)], 0,
            '  carried: src/game/spells/pipeline/Spell.cpp', generate_too=True,
            written=format_allow([e for e in SELF_ALLOW if e != old_wp] + [(sd, old_wp[1])], {(sd, old_wp[1]): why_wp}))
    store = SELF_ALLOW[0]
    old_store = ('src/game/data/OldStore.cpp', store[1])
    why_store, why_old = '# the store reads the unit', '# the old store read the unit'
    differing = format_allow(SELF_ALLOW + [old_store], {store: why_store, old_store: why_old})
    renamed('renamed: a key carried from lines with different reasons fails', SELF_TREE, differing,
            [(old_store[0], store[0])], 1,
            'src/game/data/Store.cpp -> src/game/entities/Unit.h is carried from lines with different reasons: '
            'src/game/data/OldStore.cpp -> src/game/entities/Unit.h %s | src/game/data/Store.cpp -> '
            'src/game/entities/Unit.h %s' % (why_old, why_store))
    renamed('renamed: --generate writes nothing on different reasons', SELF_TREE, differing,
            [(old_store[0], store[0])], 1, 'the list is not written while the rename map has errors',
            generate_too=True, written=differing)
    renamed('renamed: a key carried from lines with one reason passes', SELF_TREE,
            format_allow(SELF_ALLOW + [old_store], {store: why_store, old_store: why_store}),
            [(old_store[0], store[0])], 0,
            ['  carried: src/game/data/OldStore.cpp -> src/game/entities/Unit.h  =>  src/game/data/Store.cpp -> '
             'src/game/entities/Unit.h', 'CheckLayout: OK: 3 list lines'])
    renamed('renamed: --generate writes nothing while an old path is in the tree',
            dict(moved_sp, **{sp: SELF_TREE[sp]}), reasoned_sp, [(sp, sd)], 1,
            'the list is not written while the rename map has errors', generate_too=True, written=reasoned_sp)

    for a, b, want in [('game/entities/Unit.cpp', 'proto/WorldPacket.h', ('against', ('domain', 'proto'))),
                       ('game/data/world/ObjectMgr.cpp', 'motion/State.h', ('against', ('data', 'motion'))),
                       ('motion/Kernel.cpp', 'shared/Database/Database.h', ('against', ('motion', 'persistence'))),
                       ('realmd/Main.cpp', 'proto/WorldPacket.h', ('against', ('realmd', 'proto'))),
                       ('realmd/Main.cpp', 'shared/Database/Database.h', None),
                       ('game/entities/Unit.cpp', 'game/spells/auras/SpellAuras.h', ('seam', ('entities', 'spells/aura'))),
                       ('game/spells/auras/SpellAuras.cpp', 'game/spells/data/SpellMgr.h', None),
                       ('game/spells/data/SpellMgr.h', 'game/spells/data/SpellAuraDefines.h', None),
                       ('game/spells/data/SpellMgr.cpp', 'game/entities/Unit.h', ('against', ('data', 'domain'))),
                       ('game/maps/Map.cpp', 'game/entities/Creature.h', ('sideways', ('maps', 'entities'))),
                       ('shared/Utilities/ObjectGuid.cpp', 'game/data/world/ObjectMgr.h', ('against', ('foundation', 'data'))),
                       ('game/AuctionHouseBot/AuctionHouseBot.cpp', 'game/entities/Unit.h', None),
                       ('tests/X.cpp', 'game/Harness/Harness.h', None),
                       ('game/session/WorldSession.cpp', 'game/app/World.h', ('against', ('session', 'app'))),
                       ('game/session/packets/spells/CooldownPackets.cpp', 'proto/WorldPacket.h', None),
                       ('game/session/packets/spells/CooldownPacketSinks.cpp', 'game/entities/player/Player.h', None),
                       ('game/data/world/ObjectMgr.h', 'game/data/MailLevelRewardStore.h', None),
                       ('game/data/MailLevelRewardStore.cpp', 'game/entities/Unit.h', ('against', ('data', 'domain'))),
                       ('game/spells/SpellCooldownMgr.cpp', 'game/session/packets/spells/CooldownPackets.h',
                        ('against', ('domain', 'session'))),
                       ('game/entities/Bag.cpp', 'game/entities/player/Player.h',
                        ('seam', ('entities', 'entities/player')) if SEAM_SAME_PEER else None)]:
        got = classify(a, b)
        expect(got == want, 'classify(%s, %s) = %r, expected %r' % (a, b, got, want))
    saved = SEAM_SAME_PEER
    for flag in (False, True):
        SEAM_SAME_PEER = flag
        for a, b, want in [('game/entities/Bag.cpp', 'game/entities/player/Player.h',
                            ('seam', ('entities', 'entities/player')) if flag else None),
                           ('game/spells/pipeline/Spell.cpp', 'game/spells/auras/SpellAuras.h',
                            ('seam', ('spells', 'spells/aura')) if flag else None),
                           ('game/entities/player/Player.cpp', 'game/entities/player/Player.h', None),
                           ('game/spells/auras/SpellAuras.cpp', 'game/spells/auras/SpellAuras.h', None),
                           ('game/maps/Map.cpp', 'game/entities/player/Player.h', ('seam', ('maps', 'entities/player')))]:
            got = classify(a, b)
            expect(got == want, 'classify, SEAM_SAME_PEER %s: (%s, %s) = %r, expected %r' % (flag, a, b, got, want))
    SEAM_SAME_PEER = saved
    rows.append('classify')
    print('self-test: %-66s %s' % ('classify: section 1 table, SEAM_SAME_PEER both ways', 'PASS' if not [
        f for f in failures if f.startswith('classify')] else 'FAIL'))

    for f in failures:
        print('SELF-TEST FAILED: ' + f)
    print('self-test: %s (%d rows, %d failure(s))' % ('PASS' if not failures else 'FAIL', len(rows), len(failures)))
    return 1 if failures else 0


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__[__doc__.index('CheckLayout:'):],
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', default=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..')))
    ap.add_argument('--allow', help='the allow-list (default: <root>/%s)' % ALLOW_REL)
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument('--check', action='store_true')
    g.add_argument('--generate', action='store_true')
    g.add_argument('--self-test', action='store_true')
    ap.add_argument('--bare', action='store_true', help='with --check: also print the bare-include count per area')
    ap.add_argument('--test-layout', action='store_true',
                    help='with --check: every *Test.cpp under src/tests sits in the folder that mirrors its subject')
    ap.add_argument('--renamed', metavar='MAP',
                    help='"<old path> -> <new path>" lines: the list is read at the tree\'s paths')
    args = ap.parse_args(argv[1:])
    if (args.bare or args.test_layout) and not args.check:
        ap.error('--bare and --test-layout go with --check')
    if args.self_test:
        return self_test()
    root = os.path.abspath(args.root)
    allow = args.allow or os.path.join(root, *ALLOW_REL.split('/'))
    if args.check:
        return check(root, allow, renamed=args.renamed, table=args.bare, tests=args.test_layout)
    return generate(root, allow, renamed=args.renamed)


if __name__ == '__main__':
    sys.exit(main(sys.argv))
