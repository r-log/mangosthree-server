#!/usr/bin/env python3
r"""include_paths.py [--root <repo root>] --check | --apply | --self-test [--verbose]: every include under src/ names the path
from its library's root, so that one include directory per target is enough.

Why: design/architecture.md, "Includes name the path from the library root". An include that only an include directory of a
subfolder resolves (`#include "Player.h"` from src/game/spells/) makes the compiler's command line a list of every folder, hides
which layer a file reaches into, and lets two headers of one name (ItemSpells.h in four class folders, Md5.h and Sha1.h in
shared/Auth and shared/Crypto) be told apart only by the order of the list.

The rule: a header in the includer's own directory may be named bare. Every other project include is the path from the
library root that holds the header, one of src/game, src/shared, src/proto, src/motion, src/scripts, src/tests, src/realmd,
src/mangosd, src/tools/mep and src/tools/loadtest/src (ROOTS). An include that already reaches its header from a root, or
through `../`, is left as it is. `""` and `<>`, the spacing, the line ending and a trailing comment are kept; only the spelling
between the delimiters changes, in the letter case the file has on disk.

How an include is read: the tool resolves each `#include "..."` and `#include <...>` line at the start of a line, in a comment or
an #if block too, to the file the compiler finds, first, and rewrites second. The compiler's search is the one of the target that
compiles the includer: a quoted include is looked for in the includer's directory, then in the include directories of the target,
in order. The targets and their directories (TARGETS, "old" for the directories before the change, "new" for the directories
after it; a target also takes the directories its PUBLIC and INTERFACE link libraries hand on) are written down in this file,
and the tool follows the includes from every .cpp file, and from the precompiled headers, to find the targets that compile each
header: a header included from the tests, the scripts and the domain is resolved for all three. A file nothing includes is read as
the target of its folder. A line that reaches two files in two targets, a line the new directories send to another file, an
include the new roots cannot reach from a target that compiles its includer and a spelling that two files end with and the search
order does not settle are errors: nothing is written and the exit code is 1. A spelling that reaches no file under src/ (a system,
a dep/ or a generated header: BuildInfo.h, the *ScriptFiles.inc lists) is left alone.

--check   prints each line that would change, as `src/<file>:<line>: <old> -> <new>`, and exits 1 when there is one, or when there
          is an error. A spelling in another letter case than the file on disk is an error (Linux does not find it), and so is a
          quoted include that reaches nothing while a header of that name exists under src/.
--apply   rewrites the files; a second --apply changes nothing.
--verbose also prints the lines inside an #if or #ifdef block of a platform (_WIN32, _MSC_VER, __linux__ and the like) or of
          #if 0, which nothing compiles on a machine of the other kind, the spellings that two files end with, the includes a
          target cannot resolve, and the files no .cpp file reaches.
--root    the repository root; default: the root of the tree this file lives in.
--self-test runs the fixtures: a tree of its own is built, checked, applied and checked again.

Python 3.6 or later, standard library only. The files are read and written as UTF-8 and their line endings are kept.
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
import shutil
import sys
import tempfile

# The library roots, relative to src/. A header's spelling is its path from the root it lies under.
ROOTS = ('game', 'shared', 'proto', 'motion', 'scripts', 'tests', 'realmd', 'mangosd', 'tools/mep',
         'tools/loadtest/src')

# Files that are read as includers: the extensions the compiler is handed or includes.
EXTENSIONS = ('.h', '.hpp', '.cpp', '.inl', '.inc', '.cc', '.c')
TU_EXTENSIONS = ('.cpp', '.cc', '.c')
# The vendored assembly library of the oracle tests names its headers beside itself; nothing there is ours.
SKIP_PREFIXES = ('tests/oracle/s2n-bignum/',)
# The precompiled headers: nothing includes them, the compiler does, for the target named.
PCH = {'game/pchdomain.h': 'domain', 'game/pchsession.h': 'session', 'game/pchworld.h': 'world',
       'game/pchscripts.h': 'scripts', 'scripts/legacy/pch.h': 'scripts_legacy'}

INCLUDE_RX = re.compile(r'^(\s*#\s*include\s*)(["<])([^">\r\n]+)([">])')
COND_RX = re.compile(r'^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)')
PLATFORM_RX = re.compile(r'WIN32|WIN64|_MSC_VER|MSVC|MINGW|CYGWIN|__linux|__unix|__APPLE|__FreeBSD|__GNUC__|__clang__|'
                         r'_AIX|__sun|__HAIKU|ANDROID|\bAPPLE\b|\bLINUX\b')

SHARED_FOLDERS = ('Auth', 'Common', 'Config', 'Console', 'DataStores', 'Database', 'Linux', 'LockedQueue', 'Log',
                  'Threading', 'Time', 'Utilities', 'Utilities/LinkedReference', 'Win', 'Dynamic', 'GameSystem',
                  'Platform', 'Policies')
PLAYER_FOLDERS = ('achievements', 'combat', 'interaction', 'inventory', 'persistence', 'pets', 'pvp', 'quests', 'social',
                  'spells', 'talents', 'world')
DOMAIN_OLD = (['game', 'game/ai', 'game/combat', 'game/economy', 'game/entities', 'game/entities/motion',
               'game/entities/player'] + ['game/entities/player/' + p for p in PLAYER_FOLDERS]
              + ['game/maps', 'game/pvp/battleground', 'game/pvp/outdoor', 'game/social'])

# name -> (directories before the change, directories after it, the libraries it links, in order). The directories a
# target lists itself (target_include_directories) come first, then those of its link libraries, depth first.
# A directory is relative to src/. This is src/*/CMakeLists.txt as of the change that wrote this file.
TARGETS = {
    'crypto': (['shared'], ['shared'], []),
    'shared': (['shared'] + ['shared/' + f for f in SHARED_FOLDERS], ['shared'], ['crypto']),
    'shared_db': ([], [], ['shared']),
    'geometry': (['shared'], ['shared'], []),
    'terrain': (['shared'], ['shared'], ['geometry']),
    'proto': (['proto'], ['proto'], ['shared', 'crypto']),
    'motion': (['motion'], ['motion'], ['proto']),
    'persistence': (['game'], ['game'], ['shared_db']),
    'data': (['game', 'game/data/dbc', 'game/data/world'], ['game'], ['persistence']),
    'domain': (DOMAIN_OLD, ['game'], ['data', 'persistence', 'terrain', 'geometry', 'shared_db', 'motion']),
    'session': (['game', 'game/session'], ['game'], ['domain', 'proto']),
    'scripts': (['scripts', 'game/ChatCommands', 'game/dbscripts'], ['scripts'], ['session']),
    'scripts_legacy': (['scripts/legacy', 'scripts/legacy/base', 'scripts/legacy/include'], [], ['scripts']),
    # The harness scenario libraries take the include directories of world.
    'world': (['game', 'game/AuctionHouseBot', 'game/Harness', 'game/app'], ['game'],
              ['scripts', 'session', 'domain', 'data', 'persistence', 'terrain', 'geometry', 'shared_db', 'proto',
               'motion']),
    'extractor_client': (['tools/mep', 'tools/mep/client'], ['tools/mep'], ['terrain']),
    'extractor_data': (['shared', 'game'], ['shared', 'game'], ['extractor_client']),
    'extractor_mpq': ([], [], ['extractor_data']),
    'keymint': (['tools/mep'], ['tools/mep'], ['proto', 'shared', 'crypto']),
    'client_patcher': (['tools/mep/patch'], ['tools/mep'], ['crypto']),
    'mep': (['shared/Console'], [], ['extractor_mpq', 'keymint', 'client_patcher']),
    'mep_gui': ([], [], []),
    'height_check': ([], [], ['terrain']),
    'loadtest': (['tools/loadtest/src'], ['tools/loadtest/src'], ['proto']),
    # The vendored oracle library offers its own header folder to the target that links it; that folder is not a root of ours,
    # so an include of its header names the path from src/tests (after the change the model does not offer the folder).
    'oracle': (['tests/oracle/s2n-bignum/include'], [], []),
    'tests': (['tests', 'motion/movement', 'realmd', 'tools/loadtest/src'], ['tests', 'realmd', 'tools/loadtest/src'],
              ['world', 'scripts', 'motion', 'proto', 'shared_db', 'crypto', 'extractor_client', 'extractor_data', 'oracle']),
    'mangosd': (['mangosd'], ['mangosd'], ['world', 'proto', 'scripts', 'scripts_legacy']),
    'realmd': (['realmd'], ['realmd'], ['shared_db']),
    'realmd_tests': (['realmd'], ['realmd'], ['shared']),
}

# Folders and files of src/ -> the targets that compile them: the first matching prefix wins; a file can belong to two.
TARGET_OF = [
    ('game/Harness/', ['world']), ('game/app/', ['world']), ('game/AuctionHouseBot/', ['world']),
    ('game/ChatCommands/', ['scripts']), ('game/dbscripts/', ['scripts']), ('game/session/', ['session']),
    ('game/persistence/', ['persistence']), ('game/data/', ['data']), ('game/spells/data/', ['data']),
    ('game/', ['domain']),
    ('shared/Database/', ['shared_db']), ('shared/Crypto/', ['crypto']), ('shared/Geometry/', ['geometry']),
    ('shared/terrain/', ['terrain']), ('shared/Console/ConsoleUI.', ['shared', 'mep']),
    ('shared/Console/Terminal.', ['shared', 'mep']), ('shared/DataStores/DBCFileLoader.', ['shared', 'extractor_data']),
    ('shared/', ['shared']),
    ('proto/', ['proto']), ('motion/', ['motion']),
    ('scripts/legacy/', ['scripts_legacy']), ('scripts/', ['scripts']),
    ('tests/', ['tests']),
    ('realmd/Auth/Srp6.', ['realmd', 'realmd_tests', 'tests']), ('realmd/', ['realmd', 'realmd_tests']),
    ('mangosd/', ['mangosd']),
    ('tools/height-check/', ['height_check']), ('tools/loadtest/', ['loadtest']),
    ('tools/mep/client/StormLibArchive.', ['extractor_mpq']),
    ('tools/mep/client/ModelLoaders.', ['extractor_data']), ('tools/mep/client/MpqTileSource.', ['extractor_data']),
    ('tools/mep/client/', ['extractor_client']), ('tools/mep/nav/', ['extractor_data']),
    ('tools/mep/stores/', ['extractor_data']),
    ('tools/mep/patch/PatchMain.', ['mep']), ('tools/mep/patch/', ['client_patcher']),
    ('tools/mep/KeyMint.', ['keymint']), ('tools/mep/ExtractorGui.', ['mep_gui']), ('tools/mep/', ['mep']),
]


class ToolError(Exception):
    pass


def directories(name, which, seen=None):
    """The include directories of a target, in the compiler's order: its own, then those of the libraries it links."""
    seen = set() if seen is None else seen
    if name in seen:
        return []
    seen.add(name)
    own = TARGETS[name][which]
    out = list(own)
    for link in TARGETS[name][2]:
        out.extend(directories(link, which, seen))
    done = []
    for d in out:
        if d not in done:
            done.append(d)
    return done


OLD, NEW = 0, 1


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


def targets_of(rel):
    for prefix, names in TARGET_OF:
        if rel.startswith(prefix):
            return list(names)
    return []


def list_files(src):
    """Every file under src/ as sorted '/'-paths relative to it."""
    out = []
    for d, dirs, fs in os.walk(src):
        dirs.sort()
        for f in fs:
            out.append(os.path.relpath(os.path.join(d, f), src).replace(os.sep, '/'))
    return sorted(out)


def read_text(path):
    with open(path, 'rb') as fh:
        return fh.read().decode('utf-8', 'surrogateescape')


def parse_includes(text):
    """[(line index, prefix, opening, spelling, closing)] of the include lines of a file."""
    out = []
    for i, ln in enumerate(text.split('\n')):
        m = INCLUDE_RX.match(ln)
        if m:
            out.append((i, m.group(1), m.group(2), m.group(3), m.group(4)))
    return out


def locate(includer, spelling, quoted, dirs, lower):
    """(the file the compiler finds, True when it is found beside the includer) or (None, False)."""
    sp = spelling.replace('\\', '/')
    if quoted:
        rel = normpath((includer.rsplit('/', 1)[0] + '/' if '/' in includer else '') + sp)
        if rel is not None and rel.lower() in lower:
            return lower[rel.lower()], True
    for d in dirs:
        rel = normpath(d + '/' + sp)
        if rel is not None and rel.lower() in lower:
            return lower[rel.lower()], False
    return None, False


def case_matches(spelling, target):
    """True when the spelling, apart from its ./ and ../ parts, ends the path of the file in the same letter case."""
    parts = [p for p in normpath_parts(spelling) if p != '..']
    return target.split('/')[-len(parts):] == parts


def normpath_parts(spelling):
    """The parts of a spelling with ./ dropped and `a/../` folded; leading ../ parts are kept."""
    parts = []
    for p in spelling.replace('\\', '/').split('/'):
        if p == '..' and parts and parts[-1] != '..':
            parts.pop()
        elif p not in ('', '.'):
            parts.append(p)
    return parts


def spelling_from_root(target):
    """The path of a file from the root it lies under, or None."""
    best = None
    for r in ROOTS:
        if target.startswith(r + '/') and (best is None or len(r) > len(best)):
            best = r
    return None if best is None else target[len(best) + 1:]


def analyse(root, verbose_out=None):
    """({file: [(line index, old line prefix, opening, old spelling, closing, new spelling)]}, errors, notes, counts)."""
    src = os.path.join(root, 'src')
    if not os.path.isdir(src):
        raise ToolError('no src/ directory under %s: pass --root <the absolute repo root>' % root)
    names = list_files(src)
    lower = {n.lower(): n for n in names}
    files = [n for n in names if n.endswith(EXTENSIONS) and not n.startswith(SKIP_PREFIXES)]
    if not any(f.endswith(TU_EXTENSIONS) for f in files):
        raise ToolError('found no source file under %s -- a tool that scans nothing changes nothing' % src)
    texts, incs = {}, {}
    for f in files:
        texts[f] = read_text(os.path.join(src, f))
        incs[f] = parse_includes(texts[f])
    old_dirs = {t: directories(t, OLD) for t in TARGETS}
    new_dirs = {t: directories(t, NEW) for t in TARGETS}

    # The targets that compile each file: every .cpp and every precompiled header, then what they include, to a fixpoint.
    ctx = {f: set() for f in files}
    work = []
    for f in files:
        if f.endswith(TU_EXTENSIONS):
            for t in targets_of(f):
                ctx[f].add(t)
                work.append((f, t))
        elif f in PCH:
            ctx[f].add(PCH[f])
            work.append((f, PCH[f]))
    while work:
        f, t = work.pop()
        for _, _, op, sp, _ in incs[f]:
            hit, _ = locate(f, sp, op == '"', old_dirs[t], lower)
            if hit is not None and hit in ctx and t not in ctx[hit]:
                ctx[hit].add(t)
                work.append((hit, t))
    unreached = [f for f in files if not ctx[f]]
    for f in unreached:
        ctx[f].update(targets_of(f))

    errors, notes = [], []
    changes = collections.defaultdict(list)
    counts = collections.Counter()
    by_basename = collections.defaultdict(list)
    for n in names:
        by_basename[n.rsplit('/', 1)[-1].lower()].append(n)
    for f in files:
        for idx, pre, op, sp, cl in incs[f]:
            quoted = op == '"'
            counts['lines'] += 1
            found = {}
            beside = False
            for t in sorted(ctx[f]):
                hit, own = locate(f, sp, quoted, old_dirs[t], lower)
                found[t] = hit
                beside = beside or own
            hits = set(h for h in found.values() if h is not None)
            if not hits:
                named = by_basename.get(sp.replace('\\', '/').rsplit('/', 1)[-1].lower())
                if quoted and named:
                    errors.append('src/%s:%d: #include "%s" reaches no file; name the path from the library root: %s'
                                  % (f, idx + 1, sp, ' or '.join('"%s"' % (spelling_from_root(n) or n) for n in named)))
                    continue
                counts['outside src'] += 1
                if verbose_out is not None and by_basename.get(sp.replace('\\', '/').rsplit('/', 1)[-1].lower()):
                    notes.append('src/%s:%d: #include %s%s%s reaches no file under src/ from %s, and a file of that '
                                 'name exists' % (f, idx + 1, op, sp, cl, ', '.join(sorted(ctx[f])) or 'no target'))
                continue
            if len(hits) > 1:
                errors.append('src/%s:%d: #include %s%s%s reaches %s from the targets %s'
                              % (f, idx + 1, op, sp, cl, ' and '.join('src/' + h for h in sorted(hits)),
                                 ', '.join('%s (%s)' % (t, 'src/' + h) for t, h in sorted(found.items()) if h)))
                continue
            target = next(iter(hits))
            missing = sorted(t for t, h in found.items() if h is None)
            if missing:
                notes.append('src/%s:%d: #include %s%s%s reaches src/%s, not from %s'
                             % (f, idx + 1, op, sp, cl, target, ', '.join(missing)))
            if beside:
                if not case_matches(sp, target):
                    errors.append('src/%s:%d: #include "%s" is src/%s in another letter case' % (f, idx + 1, sp, target))
                    continue
                counts['beside the includer'] += 1
                continue
            targets = sorted(t for t, h in found.items() if h is not None)
            # the spelling as it is: does every target that reaches the header today still reach the same file?
            if all(locate(f, sp, quoted, new_dirs[t], lower)[0] == target for t in targets):
                if not case_matches(sp, target):
                    errors.append('src/%s:%d: #include %s%s%s is src/%s in another letter case'
                                  % (f, idx + 1, op, sp, cl, target))
                    continue
                counts['from a root already'] += 1
                continue
            new = spelling_from_root(target)
            if new is None:
                errors.append('src/%s:%d: #include %s%s%s reaches src/%s, which lies under no include root'
                              % (f, idx + 1, op, sp, cl, target))
                continue
            bad = [t for t in targets if locate(f, new, quoted, new_dirs[t], lower)[0] != target]
            if bad:
                errors.append('src/%s:%d: #include %s%s%s becomes "%s", which reaches %s from %s'
                              % (f, idx + 1, op, sp, cl, new, ', '.join(
                                  'src/' + (locate(f, new, quoted, new_dirs[t], lower)[0] or '(nothing)') for t in bad),
                                 ', '.join(bad)))
                continue
            counts['rewritten'] += 1
            changes[f].append((idx, pre, op, sp, cl, new))
    counts['unreached'] = len(unreached)
    if verbose_out is not None:
        for f in unreached:
            notes.append('src/%s: no .cpp file or precompiled header reaches it; read as the target of its folder' % f)
        for line in conditional(files, texts, changes):
            notes.append(line)
        for n, paths in sorted(by_basename.items()):
            paths = [p for p in paths if p.endswith(EXTENSIONS) and not p.startswith(SKIP_PREFIXES)
                     and p.rsplit('.', 1)[-1] in ('h', 'hpp', 'inc', 'inl')]
            if len(paths) > 1:
                notes.append('the spelling %s: two or more files end with it: %s' % (n, ', '.join('src/' + p for p in paths)))
    return changes, errors, notes, counts, texts


def conditional(files, texts, changes):
    """The rewritten lines that lie inside an #if block of a platform or of #if 0."""
    out = []
    for f in sorted(changes):
        stack = []
        wanted = {c[0]: c for c in changes[f]}
        for i, ln in enumerate(texts[f].split('\n')):
            m = COND_RX.match(ln)
            if m:
                kind, rest = m.group(1), m.group(2).strip()
                if kind in ('if', 'ifdef', 'ifndef'):
                    stack.append(kind + ' ' + rest)
                elif kind in ('elif', 'else') and stack:
                    stack[-1] = stack[-1] + ' / ' + kind + ' ' + rest
                elif kind == 'endif' and stack:
                    stack.pop()
                continue
            if i in wanted:
                cond = [s for s in stack if PLATFORM_RX.search(s) or re.search(r'\bif\s+0\b', s)]
                if cond:
                    c = wanted[i]
                    out.append('src/%s:%d: #include %s%s%s -> %s, inside "%s"' % (f, i + 1, c[2], c[3], c[4], c[5], cond[-1]))
    return out


def rewrite(text, edits):
    lines = text.split('\n')
    for idx, pre, op, sp, cl, new in edits:
        ln = lines[idx]
        m = INCLUDE_RX.match(ln)
        lines[idx] = pre + op + new + cl + ln[m.end():]
    return '\n'.join(lines)


def run(root, apply, verbose, out):
    try:
        changes, errors, notes, counts, texts = analyse(root, out if verbose else None)
    except ToolError as e:
        out('include_paths: ERROR: %s' % e)
        return 1
    if verbose:
        for n in notes:
            out('include_paths: note: %s' % n)
    if errors:
        for e in errors:
            out('include_paths: ERROR: %s' % e)
        out('include_paths: FAIL: %d include(s) the tool cannot settle; nothing written' % len(errors))
        return 1
    total = sum(len(v) for v in changes.values())
    if verbose or not apply:
        for f in sorted(changes):
            for idx, pre, op, sp, cl, new in changes[f]:
                out('src/%s:%d: %s -> %s' % (f, idx + 1, sp, new))
    if apply:
        src = os.path.join(root, 'src')
        for f in sorted(changes):
            with open(os.path.join(src, f), 'wb') as fh:
                fh.write(rewrite(texts[f], changes[f]).encode('utf-8', 'surrogateescape'))
    summary = ('%d include line(s) read: %d beside the includer, %d from a root already, %d outside src/, '
               '%d %s in %d file(s)' % (counts['lines'], counts['beside the includer'], counts['from a root already'],
                                         counts['outside src'], total, 'rewritten' if apply else 'to rewrite', len(changes)))
    if total and not apply:
        out('include_paths: FAIL: %s; `include_paths.py --apply` writes them' % summary)
        return 1
    out('include_paths: OK: %s' % summary)
    return 0


def self_test():
    failures = []

    def expect(label, got, want):
        if got != want:
            failures.append('%s: %r, expected %r' % (label, got, want))

    def tree(files):
        root = tempfile.mkdtemp(prefix='include_paths_')
        for rel, text in files.items():
            path = os.path.join(root, 'src', *rel.split('/'))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'wb') as fh:
                fh.write(text.encode('utf-8'))
        return root

    def snapshot(root):
        out = {}
        for rel in list_files(os.path.join(root, 'src')):
            with open(os.path.join(root, 'src', *rel.split('/')), 'rb') as fh:
                out[rel] = fh.read().decode('utf-8')
        return out

    def go(label, files, want_rc, want_files=None, want_lines=(), apply=True):
        """Runs the tool on a tree of `files` and checks the exit code, the files named, the words in the output; a
        successful --apply is run a second time and must change nothing."""
        root = tree(files)
        try:
            lines = []
            rc = run(root, apply, False, lines.append)
            expect(label + ': exit code', rc, want_rc)
            got = snapshot(root)
            for rel, text in (want_files or {}).items():
                expect(label + ': ' + rel, got.get(rel), text)
            for w in want_lines:
                expect(label + ': the output holds ' + repr(w), any(w in ln for ln in lines), True)
            if rc != 0:
                expect(label + ': nothing is written', got, dict((r, files[r]) for r in files))
            elif apply:
                expect(label + ': a second --apply is quiet', run(root, True, False, [].append), 0)
                expect(label + ': a second --apply changes nothing', snapshot(root), got)
        finally:
            shutil.rmtree(root, ignore_errors=True)

    base = {
        'game/entities/Unit.h': 'class Unit;\n',
        'game/entities/player/Player.h': 'class Player;\n',
        'game/data/dbc/SharedDefines.h': 'enum X {};\n',
        'game/entities/Unit.cpp': '#include "Unit.h"\n',
        'shared/Common/Define.h': '#pragma once\n',
        'shared/Auth/Md5.h': 'int a;\n',
        'shared/Crypto/Md5.h': 'int b;\n',
    }

    def with_(extra):
        d = dict(base)
        d.update(extra)
        return d

    go('a bare include from another folder becomes a path from the root',
       with_({'game/maps/Map.cpp': '#include "Unit.h"\n#include "Define.h"\n#include "Player.h"\n#include "SharedDefines.h"\n'}),
       0, {'game/maps/Map.cpp': '#include "entities/Unit.h"\n#include "Common/Define.h"\n#include "entities/player/Player.h"\n'
                                '#include "data/dbc/SharedDefines.h"\n'})
    go('a header in the includer\'s own directory stays bare',
       with_({'game/maps/A.h': '', 'game/maps/Map.cpp': '#include "A.h"\n'}), 0, {'game/maps/Map.cpp': '#include "A.h"\n'})
    go('an include from a root, through ../ or from the root of another library stays as it is',
       with_({'game/maps/Map.cpp': '#include "entities/Unit.h"\n#include "../entities/Unit.h"\n#include "Common/Define.h"\n'}), 0,
       {'game/maps/Map.cpp': '#include "entities/Unit.h"\n#include "../entities/Unit.h"\n#include "Common/Define.h"\n'})
    go('angle brackets, spacing, a trailing comment and a CRLF line ending are kept',
       with_({'game/maps/Map.cpp': '  #  include   <Unit.h>  // the unit\r\n#include "Unit.h"\r\n'}), 0,
       {'game/maps/Map.cpp': '  #  include   <entities/Unit.h>  // the unit\r\n#include "entities/Unit.h"\r\n'})
    go('the letter case of the file on disk is written',
       with_({'game/maps/Map.cpp': '#include "unit.h"\n#include "DEFINE.H"\n'}), 0,
       {'game/maps/Map.cpp': '#include "entities/Unit.h"\n#include "Common/Define.h"\n'})
    go('a system, a dep and a generated include are not touched',
       with_({'game/maps/Map.cpp': '#include <vector>\n#include "BuildInfo.h"\n#include "ScriptFiles.inc"\n#include <zlib.h>\n'}), 0,
       {'game/maps/Map.cpp': '#include <vector>\n#include "BuildInfo.h"\n#include "ScriptFiles.inc"\n#include <zlib.h>\n'})
    go('a duplicate name is settled by the search order of the target, or by the includer\'s directory',
       with_({'game/maps/Map.cpp': '#include "Md5.h"\n', 'shared/Crypto/Hash.cpp': '#include "Md5.h"\n',
              'shared/Auth/Sha.cpp': '#include "Md5.h"\n#include "Define.h"\n'}), 0,
       {'game/maps/Map.cpp': '#include "Auth/Md5.h"\n', 'shared/Crypto/Hash.cpp': '#include "Md5.h"\n',
        'shared/Auth/Sha.cpp': '#include "Md5.h"\n#include "Common/Define.h"\n'})
    go('the includes of a precompiled header are rewritten',
       with_({'game/pchdomain.h': '#include <map>\n#include "Unit.h"\n'}), 0,
       {'game/pchdomain.h': '#include <map>\n#include "entities/Unit.h"\n'})
    go('a header reached from two targets is resolved for both',
       with_({'game/entities/Shared.h': '#include "Define.h"\n#include "SharedDefines.h"\n',
              'game/entities/A.cpp': '#include "Shared.h"\n', 'game/session/B.cpp': '#include "Shared.h"\n',
              'tests/T.cpp': '#include "Unit.h"\n#include "Shared.h"\n'}), 0,
       {'game/entities/Shared.h': '#include "Common/Define.h"\n#include "data/dbc/SharedDefines.h"\n',
        'tests/T.cpp': '#include "entities/Unit.h"\n#include "entities/Shared.h"\n',
        'game/session/B.cpp': '#include "entities/Shared.h"\n'})
    go('a line that reaches two files from two targets is an error',
       with_({'game/ChatCommands/Clash.h': 'int c;\n', 'game/maps/Clash.h': 'int m;\n', 'game/entities/H.h': '#include "Clash.h"\n',
              'game/entities/A.cpp': '#include "H.h"\n', 'game/ChatCommands/B.cpp': '#include "../entities/H.h"\n'}),
       1, None, ['game/entities/H.h:1', 'reaches src/game/'])
    go('a new spelling that a file of the includer\'s directory would capture is an error',
       with_({'game/spells/Spell.cpp': '#include "SharedDefines.h"\n', 'game/spells/data/dbc/SharedDefines.h': 'int x;\n'}),
       1, None, ['game/spells/Spell.cpp:1', 'data/dbc/SharedDefines.h'])
    go('a path from a root in another letter case is an error', with_({'game/maps/Map.cpp': '#include "entities/unit.h"\n'}),
       1, None, ['game/maps/Map.cpp:1', 'another letter case'])
    go('a header beside the includer in another letter case is an error',
       with_({'game/maps/A.h': '', 'game/maps/Map.cpp': '#include "a.h"\n'}), 1, None,
       ['game/maps/Map.cpp:1', 'another letter case'])
    go('a bare include no directory resolves is an error when the header exists',
       with_({'game/newfolder/Fresh.h': '', 'game/maps/Map.cpp': '#include "Fresh.h"\n'}),
       1, None, ['game/maps/Map.cpp:1', '"newfolder/Fresh.h"'])
    go('an angle-bracket include does not search the includer\'s directory',
       with_({'game/newfolder/Fresh.h': '', 'game/newfolder/Map.cpp': '#include <Fresh.h>\n'}), 0,
       {'game/newfolder/Map.cpp': '#include <Fresh.h>\n'}, ['1 outside src/'])
    go('a header no .cpp file reaches is read as the target of its folder',
       with_({'game/maps/Alone.h': '#include "Unit.h"\n'}), 0, {'game/maps/Alone.h': '#include "entities/Unit.h"\n'})
    go('--check only reports', with_({'game/maps/Map.cpp': '#include "Unit.h"\n'}), 1,
       {'game/maps/Map.cpp': '#include "Unit.h"\n'}, ['FAIL', '1 to rewrite', 'game/maps/Map.cpp:1: Unit.h -> entities/Unit.h', '--apply'],
       apply=False)
    go('--check passes on a tree that is done',
       {'game/entities/Unit.h': 'class Unit;\n', 'game/maps/Map.cpp': '#include "entities/Unit.h"\n'}, 0, None, ['OK'], apply=False)
    go('a tree with no source file is an error', {'game/readme.txt': 'x\n'}, 1, None, ['no source file'])

    # the lines inside a platform block or #if 0 are listed with --verbose
    root = tree(with_({'game/maps/Map.cpp': '#ifdef _WIN32\n#include "Unit.h"\n#endif\n#if 0\n#include "Define.h"\n#endif\n'
                       '#ifdef FOO\n#include "Unit.h"\n#endif\n'}))
    try:
        lines = []
        run(root, False, True, lines.append)
        listed = [n for n in lines if ', inside "' in n]
        expect('platform: the _WIN32 and #if 0 lines are listed', len(listed), 2)
        expect('platform: an #ifdef FOO line is not', any('FOO' in n for n in listed), False)
    finally:
        shutil.rmtree(root, ignore_errors=True)

    # the model: every target links known targets, lists folders under a root before the change and only roots after it
    for name, (old, new, links) in sorted(TARGETS.items()):
        expect('model: %s links known targets' % name, all(l in TARGETS for l in links), True)
        expect('model: %s lists folders under a root' % name,
               all(any(d == r or d.startswith(r + '/') for r in ROOTS) for d in old), True)
        expect('model: %s has roots only after the change' % name, all(d in ROOTS for d in new), True)

    for f in failures:
        print('self-test: ' + f)
    if failures:
        return 1
    print('include_paths self-test: ok')
    return 0


def emit(line):
    """print that survives a console that cannot encode the line: the character is written as an escape."""
    enc = getattr(sys.stdout, 'encoding', None) or 'ascii'
    print(line.encode(enc, 'backslashreplace').decode(enc))


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__[:__doc__.index('Why:')].strip(),
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', default=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                                    '..', '..', '..')))
    ap.add_argument('--verbose', action='store_true')
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument('--check', action='store_true')
    g.add_argument('--apply', action='store_true')
    g.add_argument('--self-test', action='store_true')
    args = ap.parse_args(argv[1:])
    if args.self_test:
        return self_test()
    return run(os.path.abspath(args.root), args.apply, args.verbose, emit)


if __name__ == '__main__':
    sys.exit(main(sys.argv))
