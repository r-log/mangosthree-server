#!/usr/bin/env python3
"""Prints the changes between two commits as Markdown, grouped by area.

Usage: release_changes.py <from> <to> <compare url>

The area is the text before the colon of a commit title ("Hunter: Kill Shot ..."). Titles of
tests, tooling and internal work, and titles without an area, are counted and not listed.
"""
import re
import subprocess
import sys

LIMIT = 100000  # GitHub takes 125,000 characters for the whole text of a release

CLASSES = ('Death Knight', 'Druid', 'Hunter', 'Mage', 'Paladin', 'Priest', 'Rogue', 'Shaman', 'Warlock', 'Warrior')

AREAS = (
    ('Spells and auras', 'spells spell auras aura procs stacking cooldowns mastery masteries haste threat talents stats '
     'racials totems summons|spell targets|periodic damage|resistance buffs|runes, energy and focus'),
    ('Combat and PvP', 'combat pvp duels arena arenas battlegrounds battleground|combat log'),
    ('Creatures, pets and vehicles', 'creatures creature pets pet vehicles vehicle units eventai gameobjects movement'),
    ('Dungeons, raids and scripts', "dungeons dungeon raid raids scripts karazhan|karazhan chess|dungeon finder|"
     "zul'aman|zul'farrak|blackwing lair"),
    ('Items, loot and professions', 'items item loot vendors vendor trade trainers professions profession alchemy '
     'enchanting mixology reforging transmogrification auctions mail feasts skills|void storage|item refunds|guild bank|'
     'healing trinkets|flask of battle|eternal belt buckle|corrupted egg shell|quad core'),
    ('Characters, quests and groups', 'characters character player players quests quest achievements reputation '
     'experience groups group guilds guild chat holidays'),
    ('Server and client', 'database opcodes commands gm maps docker network session login world warden|world map|'
     'client requests|world data|debug builds|windows|linux'),
)

INTERNAL = ('harness', 'tests', 'test', 'docs', 'design', 'cleanup', 'version', 'structure', 'build', 'ci', 'windows ci',
            'class scripts')
INTERNAL_RE = re.compile(r'scenario|asks for the world|world database pin|long lines|from review|review fix|'
                         r'^Fix (S\d|[a-z])|^[^:]*\b(tests|docs|comments|header)\b|type conversions? fewer|\bunit tests?\b|have their own file|\bunused\b|dead (proc )?code', re.I)


def area_names():
    names = {}
    for title, text in AREAS:
        words, *phrases = text.split('|')
        for name in words.split() + phrases:
            names[name] = title
    return names


def place(title, names):
    """The section and the text of one commit title, or None for internal work."""
    match = re.match(r"([A-Z][A-Za-z' ,/-]{1,40}): (.+)", title)
    if not match:
        return None
    area, text = match.groups()
    if area.lower() in INTERNAL or INTERNAL_RE.search(title):
        return None
    text = text[0].upper() + text[1:]
    singular = {c.lower(): c for c in CLASSES}
    singular.update({c.lower() + 's': c for c in CLASSES})
    parts = [p.strip().lower() for p in re.split(r',| and ', area)]
    if area.lower() in singular:
        return singular[area.lower()], text
    if area == 'Every class' or any(p in singular for p in parts):
        return 'Several classes', '**%s:** %s' % (area, text)
    section = names.get(area.lower())
    if section:
        return section, '**%s:** %s' % (area, text)
    return 'Other changes', '**%s:** %s' % (area, text)


def main():
    start, end, url = sys.argv[1:4]
    log = subprocess.run(['git', 'log', '--no-merges', '--reverse', '--format=%s', '%s..%s' % (start, end)],
                         check=True, capture_output=True, encoding='utf-8').stdout
    names = area_names()
    sections = {}
    internal = 0
    for title in log.splitlines():
        placed = place(title, names)
        if placed is None:
            internal += 1
            continue
        lines = sections.setdefault(placed[0], [])
        # An @name would notify that account.
        line = '* ' + placed[1].replace('@', '@\u200b')
        if line not in lines:
            lines.append(line)

    order = [t for t, _ in AREAS] + list(CLASSES) + ['Several classes', 'Other changes']
    total = sum(len(lines) for lines in sections.values())
    fold = total > 40
    out = []
    size = 0
    for title in order:
        lines = sections.get(title)
        if not lines:
            continue
        head = '<details><summary><b>%s</b> (%d)</summary>\n' % (title, len(lines)) if fold else '### %s\n' % title
        block = '\n'.join([head] + lines + (['\n</details>'] if fold else [''])) + '\n'
        if size + len(block) > LIMIT:
            block = '**%s**: %d changes, see the full list.\n' % (title, len(lines))
        out.append(block)
        size += len(block)
    if not total:
        out.append('Nothing changes in play.\n')
    if internal:
        out.append('%s%d commit%s to tests, tooling and the structure of the code. [All changes](%s)'
                   % ('And ' if total else '', internal, '' if internal == 1 else 's', url))
    else:
        out.append('[All changes](%s)' % url)
    sys.stdout.buffer.write('\n'.join(out).encode('utf-8') + b'\n')


if __name__ == '__main__':
    main()
