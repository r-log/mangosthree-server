/**
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://www.getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_UNSTABLEAFFLICTION_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_UNSTABLEAFFLICTION_H

#include "spells/classes/warlock/Warlock.h"

struct SpellEntry;

/**
 * @file UnstableAffliction.h
 * @brief Unstable Affliction's backlash (30108, 31117): the leaves of UnstableAffliction.cpp.
 *
 * The client's text reads "if the Unstable Affliction is dispelled it will cause $*9;s2 damage to the dispeller and
 * silence them for $31117d": nine times the periodic effect's value (223 at level 85 with no spell power), and a
 * silence of 4 s (31117's second effect, which the spell keeps). The 4.1.0 notes double that damage and say the
 * backlash benefits from Shadow Mastery and can no longer be critical. The spell power share is the coefficient of the
 * periodic effect's second row (30108, effect 1), 0.2, taken nine times over. The whole backlash is
 *
 *     2 x 9 x (the periodic effect's value) + 9 x 0.2 x (the warlock's spell power)
 *
 * which is 4,014 + 1.8 x his spell power at level 85, and his Shadow Mastery on top (4.1.0: the backlash "benefits from
 * Shadow Mastery"). No spell was dispelled in the retail 4.3.4 sniff (build 15595, 2012-05-28), so the figure rests
 * on the client's text and the notes.
 *
 * UnstableAffliction.cpp registers four rows. The aura-apply row of 30108 keeps the whole backlash in the script
 * word of the holder's periodic effect (Warlock::ReckonUnstableAfflictionBacklash: the value the effect has at the
 * warlock's level, his spell power and the effect's coefficient, read as the aura is applied, as a damage over time
 * takes its caster's numbers). The aura-remove row of 30108 makes the dispeller take the backlash (31117) with that word
 * as its damage when a dispel took the holder; the aura-remove row of the creatures' Unstable Afflictions (34439, 35183,
 * whose text reads "$*9;s1") makes it nine times their periodic damage. The dispeller casts it at himself for the aura's
 * caster, so the hit is the caster's and it cannot miss; a caster who cannot be found leaves the hit the dispeller's
 * own, with no silence. 31117 takes no damage modifier of its own (the client's SPELL_ATTR_EX6_NO_DMG_MODS: the
 * modifiers are already in its amount), so the row puts the warlock's Shadow damage done percent (Shadow Mastery among
 * them) on the word at the dispel (Warlock::UnstableAfflictionBacklashDone); a caster who cannot be found leaves the
 * word alone. The client data keeps 31117 from critting
 * (SPELL_ATTR_EX2_CANT_CRIT).
 */

namespace Warlock
{
    /// Registers Unstable Affliction's rows on `registry`: the aura-apply row and the aura-remove row of 30108 and the
    /// aura-remove rows of 34439 and 35183; answers 4, the rows registered.
    uint32 RegisterUnstableAffliction(SpellHandlerRegistry& registry);

    /// The backlash for a periodic effect of `base`, a warlock of `spellPower` Shadow spell power and the effect's
    /// `coefficient` (0.2 for 30108's effect 1): 2 x 9 x `base` + 9 x `coefficient` x `spellPower`, the fraction cut
    /// off; a `base`, a `spellPower` or a `coefficient` below 0 counts as 0, so that 0 and 0 make 0, and the sum is held
    /// to the largest int32.
    int32 UnstableAfflictionBacklash(int32 base, int32 spellPower, float coefficient);

    /// The backlash `caster`'s Unstable Affliction `spell` on `target` would cast now: UnstableAfflictionBacklash of the
    /// periodic effect's value at his level (UnitCombat::CalculateSpellDamage, before his spell power), his Shadow spell power
    /// (UnitCombat::SpellBaseDamageBonusDone of the spell's school) and the effect's coefficient read from the spell. A refresh
    /// that re-reads the caster's numbers re-reckons the word with it.
    int32 ReckonUnstableAfflictionBacklash(Unit& caster, Unit& target, SpellEntry const& spell);

    /// The backlash's damage: the word times the warlock's damage done multiplier for the spell's school (`multiplier`,
    /// his MOD_DAMAGE_PERCENT_DONE auras), the fraction cut off; 0 for a word of 0 or less or a multiplier of 0 or less,
    /// held to the largest int32.
    int32 UnstableAfflictionBacklashDone(int32 word, float multiplier);

    /// The backlash of a creature's Unstable Affliction whose periodic effect holds `periodic`: 9 x `periodic` (their
    /// "$*9;s1"), 0 for a value of 0 or less, held to the largest int32.
    int32 CreatureUnstableAfflictionBacklash(int32 periodic);
}

#endif
