#!/usr/bin/env python3
r"""std_includes.py [--root <repo root>] [--rows <file>] --check | --generate | --measure [--header <h>] | --self-test: a file that
names a `std::` symbol includes the standard header that declares it.

Why: libstdc++ includes many standard headers from one another, MSVC's library includes fewer. A file that names
`std::sort` and gets <algorithm> only because a project header happens to include it compiles on Linux and not on
Windows the day that project header stops including it. Removing includes from the hot headers is how builds get
faster, so the files that lean on someone else's include are listed one by one and the list only shrinks.

What is read: every .h, .hpp, .inl, .inc, .cc and .cpp file under src/. Comments and string and character literals are
blanked first, so a mention there does not count. A file USES a header when it names one of the symbols of the table
below as `std::<name>` (`\bstd::name\b`; a name with a prefix rule matches any longer name that starts with it). A file
INCLUDES a header when a line `#include <header>` is in it (an `#ifdef` around it does not matter), or `#include <c-header.h>`
for the C library headers (<cstring> and <string.h>, ...). It is listed against a header when it uses the header and
does not include it. A file is listed once per header, however many of its symbols it names. The project headers a file
includes are not followed: the rule is direct inclusion, so a .cpp that gets <vector> from its own header is counted.

The table (the symbols of each header; `name*` is a prefix rule):
  algorithm   sort stable_sort partial_sort nth_element find find_if find_if_not find_first_of count count_if remove
              (<cstdio> declares remove(const char*) too) remove_if reverse unique lower_bound upper_bound equal_range
              binary_search copy copy_if copy_n fill fill_n transform for_each any_of all_of none_of min max min_element
              max_element minmax clamp swap_ranges rotate shuffle partition stable_partition generate set_intersection
              set_difference set_union merge includes mismatch adjacent_find search search_n replace replace_if
              is_sorted is_permutation next_permutation lexicographical_compare equal
  functional  function bind ref cref reference_wrapper less greater less_equal greater_equal equal_to not_equal_to plus
              minus multiplies divides negate logical_and logical_or logical_not mem_fn placeholders
  optional    optional nullopt make_optional nullopt_t bad_optional_access
  variant     variant visit get_if holds_alternative monostate
  any         any any_cast bad_any_cast make_any
  memory      unique_ptr shared_ptr weak_ptr make_unique make_shared enable_shared_from_this static_pointer_cast
              dynamic_pointer_cast const_pointer_cast allocator addressof default_delete
  string      string basic_string to_string stoi stol stoul stoull stoll stof stod getline wstring u16string u32string
              char_traits
  string_view string_view basic_string_view wstring_view
  vector      vector
  map         map multimap
  set         set multiset
  unordered_map  unordered_map unordered_multimap
  unordered_set  unordered_set unordered_multiset
  array       array
  list        list
  deque       deque
  queue       queue priority_queue
  stack       stack
  bitset      bitset
  tuple       tuple make_tuple tie forward_as_tuple tuple_cat
  utility     pair make_pair exchange declval as_const integer_sequence index_sequence make_index_sequence
  numeric     accumulate iota partial_sum inner_product adjacent_difference gcd lcm reduce
  chrono      chrono
  mutex       mutex recursive_mutex timed_mutex lock_guard unique_lock scoped_lock call_once once_flag
  shared_mutex  shared_mutex shared_lock
  condition_variable  condition_variable condition_variable_any
  thread      thread this_thread
  atomic      atomic* memory_order*
  future      future shared_future promise async packaged_task
  sstream     stringstream ostringstream istringstream
  fstream     ifstream ofstream fstream
  iostream    cout cerr cin clog (<istream> and <ostream> do not declare them)
  limits      numeric_limits
  cmath       sqrt pow floor ceil round trunc fabs sin cos tan asin acos atan atan2 exp log log2 log10 fmod isnan isinf
              isfinite hypot cbrt lround llround
  cstring     memcpy memset memcmp memmove strlen strcmp strncmp strcpy strncpy strchr strrchr strstr
  cstdlib     strtol strtoul strtoll strtoull strtod atoi atol atof qsort getenv exit abort
  cstdio      printf snprintf sprintf fprintf fopen fclose fread fwrite fputs fgets remove (with <algorithm>) rename
  ctime       time localtime gmtime strftime mktime difftime tm time_t clock
  type_traits is_same enable_if decay conditional underlying_type is_integral is_floating_point is_enum is_base_of
              is_pointer is_signed is_unsigned is_arithmetic is_convertible is_constructible integral_constant
              true_type false_type remove_reference remove_cv remove_const remove_pointer add_const common_type
              make_unsigned make_signed void_t conjunction disjunction negation invoke_result is_invocable is_trivially_copyable
  iterator    back_inserter inserter front_inserter distance advance next prev istream_iterator ostream_iterator
              reverse_iterator make_move_iterator iterator_traits
  stdexcept   runtime_error logic_error invalid_argument out_of_range length_error domain_error overflow_error
              range_error underflow_error
  exception   exception terminate current_exception exception_ptr rethrow_exception
  filesystem  filesystem
  random      mt19937 mt19937_64 uniform_int_distribution uniform_real_distribution normal_distribution random_device
              default_random_engine
  regex       regex smatch regex_match regex_search regex_replace
  new         bad_alloc nothrow
  span        span

The rows are in src/tests/std_includes.txt: one line per file that names a symbol of a header it does not include,
`<path> <header>`, sorted, `#` lines and blank lines ignored. --check measures every file and fails for
  * a pair that is not in the list: `<path>:<line>: std::<name> is named and <header> is not included: add
    `#include <header>``, the file, the line and the symbol of its first use;
  * a listed pair that no longer holds (the include was added, the symbol went, the file went):
    `std_includes.txt:<n>: <path> no longer names ... : remove this line`;
  * a malformed row (a header that is not in the table, a field missing or extra), a duplicate row, a rows file that is
    missing, and a tree with no source file under src/.
Exit 0 when none of them holds, 1 otherwise, 2 on a usage error. --generate rewrites the list from the tree; the cure for a
new pair is the include in the file, so the list can only shrink. --measure prints the lines --generate would write, with
--header <name> only that header's. Two branches that each fix a different file touch different lines and merge
without a conflict; two that fix the same file both remove the same line.

Not caught: a name used without `std::` (`using namespace std`, an unqualified call found by argument-dependent
lookup; `using std::sort;` is read, it names `std::sort`), a symbol that is not in the table, a header included only
inside a macro, and a name that two headers declare (the table takes the one that the standard names for it).
`std::move` and `std::forward` are not in the table: MSVC declares them in <type_traits>, which every standard header
of its library includes, so a file that names them gets them with any other include and the pair never breaks a build;
they would only add a line to the list for every file that moves a value. `std::initializer_list` is not in it either:
<vector>, <string>, <map> and the other containers are required to include it.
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

ROWS_REL = 'src/tests/std_includes.txt'
EXTENSIONS = ('.h', '.hpp', '.inl', '.inc', '.cc', '.cpp')
ROWS_HEADER = '''# std_includes.txt: src/tests/tools/std_includes.py. One line per file that names a std:: symbol of a standard header
# and does not include it: `<path> <header>`, sorted. A pair that is not here fails; a line whose pair no longer holds
# fails. The cure for a new pair is the include in the file, not a line here.
# After adding includes: python src/tests/tools/std_includes.py --generate
'''

TABLE = {
    'algorithm': 'sort stable_sort partial_sort nth_element find find_if find_if_not find_first_of count count_if '
                 'remove remove_if reverse unique lower_bound upper_bound equal_range binary_search copy copy_if '
                 'copy_n fill fill_n transform for_each any_of all_of none_of min max min_element max_element '
                 'minmax clamp swap_ranges rotate shuffle partition stable_partition generate set_intersection '
                 'set_difference set_union merge includes mismatch adjacent_find search search_n replace replace_if '
                 'is_sorted is_permutation next_permutation lexicographical_compare equal',
    'functional': 'function bind ref cref reference_wrapper less greater less_equal greater_equal equal_to '
                  'not_equal_to plus minus multiplies divides negate logical_and logical_or logical_not mem_fn '
                  'placeholders',
    'optional': 'optional nullopt make_optional nullopt_t bad_optional_access',
    'variant': 'variant visit get_if holds_alternative monostate',
    'any': 'any any_cast bad_any_cast make_any',
    'memory': 'unique_ptr shared_ptr weak_ptr make_unique make_shared enable_shared_from_this static_pointer_cast '
              'dynamic_pointer_cast const_pointer_cast allocator addressof default_delete',
    'string': 'string basic_string to_string stoi stol stoul stoull stoll stof stod getline wstring u16string '
              'u32string char_traits',
    'string_view': 'string_view basic_string_view wstring_view',
    'vector': 'vector',
    'map': 'map multimap',
    'set': 'set multiset',
    'unordered_map': 'unordered_map unordered_multimap',
    'unordered_set': 'unordered_set unordered_multiset',
    'array': 'array',
    'list': 'list',
    'deque': 'deque',
    'queue': 'queue priority_queue',
    'stack': 'stack',
    'bitset': 'bitset',
    'tuple': 'tuple make_tuple tie forward_as_tuple tuple_cat',
    'utility': 'pair make_pair exchange declval as_const integer_sequence index_sequence '
               'make_index_sequence',
    'numeric': 'accumulate iota partial_sum inner_product adjacent_difference gcd lcm reduce',
    'chrono': 'chrono',
    'mutex': 'mutex recursive_mutex timed_mutex lock_guard unique_lock scoped_lock call_once once_flag',
    'shared_mutex': 'shared_mutex shared_lock',
    'condition_variable': 'condition_variable condition_variable_any',
    'thread': 'thread this_thread',
    'atomic': 'atomic* memory_order*',
    'future': 'future shared_future promise async packaged_task',
    'sstream': 'stringstream ostringstream istringstream',
    'fstream': 'ifstream ofstream fstream',
    'iostream': 'cout cerr cin clog',
    'limits': 'numeric_limits',
    'cmath': 'sqrt pow floor ceil round trunc fabs sin cos tan asin acos atan atan2 exp log log2 log10 fmod isnan '
             'isinf isfinite hypot cbrt lround llround',
    'cstring': 'memcpy memset memcmp memmove strlen strcmp strncmp strcpy strncpy strchr strrchr strstr',
    'cstdlib': 'strtol strtoul strtoll strtoull strtod atoi atol atof qsort getenv exit abort',
    'cstdio': 'printf snprintf sprintf fprintf fopen fclose fread fwrite fputs fgets remove rename',
    'ctime': 'time localtime gmtime strftime mktime difftime tm time_t clock',
    'type_traits': 'is_same enable_if decay conditional underlying_type is_integral is_floating_point is_enum '
                   'is_base_of is_pointer is_signed is_unsigned is_arithmetic is_convertible is_constructible '
                   'integral_constant true_type false_type remove_reference remove_cv remove_const remove_pointer '
                   'add_const common_type make_unsigned make_signed void_t conjunction disjunction negation '
                   'invoke_result is_invocable is_trivially_copyable',
    'iterator': 'back_inserter inserter front_inserter distance advance next prev istream_iterator '
                'ostream_iterator reverse_iterator make_move_iterator iterator_traits',
    'stdexcept': 'runtime_error logic_error invalid_argument out_of_range length_error domain_error overflow_error '
                 'range_error underflow_error',
    'exception': 'exception terminate current_exception exception_ptr rethrow_exception',
    'filesystem': 'filesystem',
    'random': 'mt19937 mt19937_64 uniform_int_distribution uniform_real_distribution normal_distribution '
              'random_device default_random_engine',
    'regex': 'regex smatch regex_match regex_search regex_replace',
    'new': 'bad_alloc nothrow',
    'span': 'span',
}
# a name that two headers declare: the header that the standard names for it first, then the others that satisfy it
ALSO = {('cstdio', 'remove'): ('algorithm',), ('algorithm', 'remove'): ('cstdio',)}
# the C library headers that also satisfy a <c...> header
C_HEADERS = {'cmath': 'math.h', 'cstring': 'string.h', 'cstdlib': 'stdlib.h', 'cstdio': 'stdio.h', 'ctime': 'time.h'}

EXACT = {}
PREFIX = []
for _header, _names in TABLE.items():
    for _name in _names.split():
        if _name.endswith('*'):
            PREFIX.append((_name[:-1], _header))
        else:
            EXACT.setdefault(_name, []).append(_header)
STD_RX = re.compile(r'\bstd::([A-Za-z_]\w*)')
INCLUDE_RX = re.compile(r'^[ \t]*#[ \t]*include[ \t]*<([^>\n]+)>', re.M)
STRIP_RX = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)


def blank(text):
    """Comments and string and character literals blanked, every newline kept."""
    def sub(m):
        s = m.group(0)
        if s[0] in '"\'':
            return s[0] + ' ' * (len(s) - 2) + s[0] if len(s) >= 2 else s
        return re.sub(r'[^\n]', ' ', s)
    return STRIP_RX.sub(sub, text)


def lean(text):
    """{header: (line, name)} of the headers of the table that text uses and does not include: the first use of each."""
    t = blank(text)
    included = set(INCLUDE_RX.findall(t))
    for header, c_header in C_HEADERS.items():
        if c_header in included:
            included.add(header)
    out = {}
    for m in STD_RX.finditer(t):
        name = m.group(1)
        heads = list(EXACT.get(name, ()))
        for prefix, header in PREFIX:
            if name.startswith(prefix):
                heads.append(header)
        for header in heads:
            if header in included or header in out:
                continue
            if any(other in included for other in ALSO.get((header, name), ())):
                continue
            out[header] = (t.count(chr(10), 0, m.start()) + 1, name)
    return out


def missing(text):
    """The sorted headers of the table that text uses and does not include."""
    return sorted(lean(text))


def read(path):
    with open(path, 'rb') as fh:
        return fh.read().decode('utf-8', 'replace')


def sources(root):
    found = []
    for base, dirs, files in os.walk(os.path.join(root, 'src')):
        dirs[:] = sorted(d for d in dirs if not d.startswith('.'))
        for name in sorted(files):
            if name.endswith(EXTENSIONS):
                found.append(os.path.join(base, name))
    return found


def measure(root):
    """({(rel path, header): (line, name)}, number of files read)."""
    pairs = {}
    files = sources(root)
    for path in files:
        text = read(path)
        if 'std::' not in text:
            continue
        rel = os.path.relpath(path, root).replace(os.sep, '/')
        for header, where in lean(text).items():
            pairs[(rel, header)] = where
    return pairs, len(files)


def parse_rows(path):
    """({(rel path, header): row number}, [problem])."""
    rows = {}
    problems = []
    for no, raw in enumerate(read(path).split('\n'), 1):
        line = raw.strip()
        if not line or line.startswith('#'):
            continue
        where = '%s:%d' % (ROWS_REL, no)
        parts = line.split()
        if len(parts) != 2:
            problems.append('%s: malformed row, expected `<path> <header>`: %s' % (where, line))
            continue
        rel, header = parts
        if header not in TABLE:
            problems.append('%s: %s is not a header of the table' % (where, header))
        elif (rel, header) in rows:
            problems.append('%s: duplicate row %s %s' % (where, rel, header))
        else:
            rows[(rel, header)] = no
    return rows, problems


def check(root, rows_path, out=print):
    if not os.path.isfile(rows_path):
        out('std_includes: no rows file at %s' % rows_path)
        return 1
    rows, bad = parse_rows(rows_path)
    pairs, seen = measure(root)
    if not seen:
        bad.append('std_includes: no source file under %s: a gate that reads nothing passes nothing' % (
            os.path.join(root, 'src')))
    for (rel, header), (line, name) in sorted(pairs.items()):
        if (rel, header) not in rows:
            bad.append('%s:%d: std::%s is named and <%s> is not included: add `#include <%s>`' % (
                rel, line, name, header, header))
    for (rel, header), no in sorted(rows.items(), key=lambda kv: kv[1]):
        if (rel, header) not in pairs:
            bad.append('%s:%d: %s no longer names a symbol of <%s> without including it: remove this line' % (
                ROWS_REL, no, rel, header))
    bad.sort()
    for line in bad:
        out(line)
    out('std_includes: %d files read, %d listed (file, header) pairs, %d problem%s' % (
        seen, len(rows), len(bad), '' if len(bad) == 1 else 's'))
    return 1 if bad else 0


def render(pairs):
    return ROWS_HEADER + ''.join('%s %s\n' % (rel, header) for rel, header in sorted(pairs))


def self_test():
    failures = []

    def expect(label, got, want):
        if got != want:
            failures.append('%s: %r, expected %r' % (label, got, want))

    expect('sort without algorithm', missing('void f() { std::sort(a, b); }\n'), ['algorithm'])
    expect('sort with algorithm', missing('#include <algorithm>\nvoid f() { std::sort(a, b); }\n'), [])
    expect('an include with spaces', missing('#  include  <algorithm>\nvoid f() { std::sort(a, b); }\n'), [])
    expect('a quoted include is not the header', missing('#include "algorithm"\nstd::sort(a, b);\n'), ['algorithm'])
    expect('two symbols of one header count once', missing('std::sort(a, b);\nstd::min(1, 2);\n'), ['algorithm'])
    expect('two headers', missing('std::vector<int> v;\nstd::string s;\n'), ['string', 'vector'])
    expect('one of two included', missing('#include <vector>\nstd::vector<int> v;\nstd::string s;\n'), ['string'])
    expect('a symbol that is not in the table', missing('std::size_t n;\nstd::nonesuch x;\n'), [])
    expect('a longer name is not the symbol', missing('std::vector_like<int> v;\nstd::sorted(a);\n'), [])
    expect('a prefix before std is not std', missing('mystd::sort(a, b);\nxstd::vector<int> v;\n'), [])
    expect('a leading scope is read', missing('::std::sort(a, b);\n'), ['algorithm'])
    expect('line comment', missing('// std::sort(a, b);\nint a;\n'), [])
    expect('block comment', missing('/* std::vector<int>\n   std::string */\nint a;\n'), [])
    expect('string', missing('const char* s = "std::sort";\n'), [])
    expect('an include in a comment does not count', missing('// #include <algorithm>\nstd::sort(a, b);\n'),
           ['algorithm'])
    expect('chrono', missing('auto t = std::chrono::steady_clock::now();\n'), ['chrono'])
    expect('chrono included', missing('#include <chrono>\nauto t = std::chrono::steady_clock::now();\n'), [])
    expect('prefix rule: atomic', missing('std::atomic<int> a;\nstd::atomic_flag f;\nstd::memory_order_relaxed;\n'),
           ['atomic'])
    expect('prefix rule: atomic included', missing('#include <atomic>\nstd::atomic<int> a;\n'), [])
    expect('remove with algorithm', missing('#include <algorithm>\nstd::remove(a, b, c);\n'), [])
    expect('remove with cstdio', missing('#include <cstdio>\nstd::remove(name);\n'), [])
    expect('remove with nothing', missing('std::remove(a, b, c);\n'), ['algorithm', 'cstdio'])
    expect('c header satisfies', missing('#include <string.h>\nstd::memcpy(a, b, 4);\n'), [])
    expect('c++ header satisfies', missing('#include <cstring>\nstd::memcpy(a, b, 4);\n'), [])
    expect('cmath', missing('float x = std::sqrt(2.0f);\n'), ['cmath'])
    expect('utility', missing('auto p = std::make_pair(1, 2);\n'), ['utility'])
    expect('move and forward are not in the table', missing('auto q = std::move(p);\nauto r = std::forward<T>(p);\n'), [])
    expect('a function-like name that is also a type', missing('std::function<void()> f;\n'), ['functional'])
    expect('this_thread', missing('std::this_thread::yield();\n'), ['thread'])
    expect('a using declaration is read', missing('using std::sort;\n'), ['algorithm'])
    expect('using namespace is not read', missing('using namespace std;\nstring s;\n'), [])
    expect('initializer_list is not in the table', missing('std::initializer_list<int> l;\n'), [])
    expect('the line and the name of the first use', lean('int a;\n\nauto x = std::sqrt(1);\nauto y = std::floor(2);\n'),
           {'cmath': (3, 'sqrt')})
    expect('the first of two headers', lean('std::vector<int> v;\nstd::string s;\n'),
           {'vector': (1, 'vector'), 'string': (2, 'string')})

    # every header of the table is read, from a literal copy of one symbol per header
    probe = {'algorithm': 'sort', 'functional': 'function', 'optional': 'optional', 'variant': 'variant',
             'any': 'any', 'memory': 'unique_ptr', 'string': 'string', 'string_view': 'string_view',
             'vector': 'vector', 'map': 'map', 'set': 'set', 'unordered_map': 'unordered_map',
             'unordered_set': 'unordered_set', 'array': 'array', 'list': 'list', 'deque': 'deque',
             'queue': 'queue', 'stack': 'stack', 'bitset': 'bitset', 'tuple': 'tuple', 'utility': 'pair',
             'numeric': 'accumulate', 'chrono': 'chrono', 'mutex': 'mutex', 'shared_mutex': 'shared_mutex',
             'condition_variable': 'condition_variable', 'thread': 'thread', 'atomic': 'atomic', 'future': 'future',
             'sstream': 'stringstream', 'fstream': 'ifstream', 'iostream': 'cout', 'limits': 'numeric_limits',
             'cmath': 'sqrt', 'cstring': 'memcpy', 'cstdlib': 'strtol', 'cstdio': 'printf', 'ctime': 'localtime',
             'type_traits': 'is_same', 'iterator': 'back_inserter', 'stdexcept': 'runtime_error',
             'exception': 'exception_ptr', 'filesystem': 'filesystem', 'random': 'mt19937', 'regex': 'regex',
             'new': 'bad_alloc', 'span': 'span'}
    expect('the probe covers the table', sorted(probe), sorted(TABLE))
    for header, symbol in sorted(probe.items()):
        expect('%s read from %s' % (header, symbol), missing('auto x = std::%s;\n' % symbol), [header])
        expect('%s satisfied' % header, missing('#include <%s>\nauto x = std::%s;\n' % (header, symbol)), [])

    def tree(files):
        root = tempfile.mkdtemp(prefix='std_includes_')
        for rel, text in files.items():
            path = os.path.join(root, *rel.split('/'))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'wb') as fh:
                fh.write(text.encode('utf-8'))
        return root

    def expect_check(label, files, rows, want, text=None):
        lines = []
        root = tree(dict(files, **{ROWS_REL: rows}))
        try:
            rc = check(root, os.path.join(root, *ROWS_REL.split('/')), out=lines.append)
        finally:
            shutil.rmtree(root, ignore_errors=True)
        joined = ' | '.join(lines)
        if rc != want:
            failures.append('check %s: rc %d, expected %d (%s)' % (label, rc, want, joined))
        elif text is not None and text not in joined:
            failures.append('check %s: output lacks %r (%s)' % (label, text, joined))

    clean = {'src/game/A.cpp': '#include <algorithm>\nvoid f() { std::sort(a, b); }\n'}
    leaning = dict(clean, **{'src/game/B.cpp': 'int a;\nvoid g() { std::sort(a, b); }\n'})
    expect_check('a clean tree passes with no rows', clean, '# none\n', 0)
    expect_check('a leaning file not in the list fails and is named', leaning, '# none\n', 1,
                 'src/game/B.cpp:2: std::sort is named and <algorithm> is not included: add `#include <algorithm>`')
    expect_check('the listed pair passes', leaning, 'src/game/B.cpp algorithm\n', 0)
    expect_check('a second leaning file fails and is named',
                 dict(leaning, **{'src/game/C.cpp': 'std::vector<int> v;\n'}), 'src/game/B.cpp algorithm\n', 1,
                 'src/game/C.cpp:1: std::vector is named and <vector> is not included')
    expect_check('a listed pair that no longer holds fails', clean, 'src/game/A.cpp algorithm\n', 1,
                 'std_includes.txt:1: src/game/A.cpp no longer names a symbol of <algorithm> without including it: '
                 'remove this line')
    expect_check('a listed pair of a deleted file fails', clean, 'src/game/Gone.cpp vector\n', 1, 'remove this line')
    expect_check('a header that is not in the table fails', clean, 'src/game/A.cpp algorithms\n', 1,
                 'not a header of the table')
    expect_check('a duplicate row fails', leaning, 'src/game/B.cpp algorithm\nsrc/game/B.cpp algorithm\n', 1,
                 'duplicate')
    expect_check('a missing field fails', leaning, 'src/game/B.cpp\n', 1, 'malformed')
    expect_check('an extra field fails', leaning, 'src/game/B.cpp algorithm 1\n', 1, 'malformed')
    expect_check('a tree with no source fails', {'src/game/A.txt': 'x\n'}, '# none\n', 1, 'no source file')
    expect_check('a header file is read', {'src/game/A.h': 'std::vector<int> v;\n'}, 'src/game/A.h vector\n', 0)
    expect_check('a file with std:: only in a comment passes', {'src/game/A.cpp': '// std::sort\nint a;\n'},
                 '# none\n', 0)
    expect_check('a non-ASCII line is read', {'src/game/A.cpp': '// caf' + chr(233) + '\nstd::sort(a, b);\n'},
                 'src/game/A.cpp algorithm\n', 0)

    root = tree(dict(leaning, **{ROWS_REL: '# none\n'}))
    try:
        rows_path = os.path.join(root, *ROWS_REL.split('/'))
        pairs, _ = measure(root)
        expect('measure', sorted(pairs), [('src/game/B.cpp', 'algorithm')])
        expect('render', render(pairs), ROWS_HEADER + 'src/game/B.cpp algorithm\n')
        with open(rows_path, 'wb') as fh:
            fh.write(render(pairs).encode('utf-8'))
        lines = []
        expect('a generated file passes', check(root, rows_path, out=lines.append), 0)
    finally:
        shutil.rmtree(root, ignore_errors=True)

    for f in failures:
        print('self-test: ' + f)
    if failures:
        return 1
    print('std_includes self-test: ok')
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
    ap.add_argument('--rows', help='the rows file (default: <root>/%s)' % ROWS_REL)
    ap.add_argument('--header', help='with --measure: only the pairs of this header')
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
        return check(root, rows_path, out=emit)
    pairs, seen = measure(root)
    if not seen:
        emit('std_includes: no source file under %s' % os.path.join(root, 'src'))
        return 1
    if args.header:
        if args.header not in TABLE:
            emit('std_includes: %s is not a header of the table' % args.header)
            return 2
        pairs = dict((k, v) for k, v in pairs.items() if k[1] == args.header)
    if args.measure:
        sys.stdout.write(render(pairs))
        return 0
    os.makedirs(os.path.dirname(rows_path), exist_ok=True)
    with open(rows_path, 'wb') as fh:
        fh.write(render(pairs).encode('utf-8'))
    emit('std_includes: wrote %s' % rows_path)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
