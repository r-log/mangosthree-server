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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FELARMOR_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FELARMOR_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file FelArmor.h
 * @brief Fel Armor's heal: the leaves of FelArmor.cpp.
 *
 * The client's text of Fel Armor (28176) reads "causes you to be healed for $s2% of any single-target spell damage
 * you deal": the aura's second effect, a dummy, holds the percent (3), and the heal is the spell 96379. The retail
 * 4.3.4 sniff (build 15595, 2012-05-28), packets 54250 and 55900 among 125 heals, shows 96379 healing 2.99 percent of
 * the one damage line it can be matched to, a direct hit or a tick alike. The aura's proc flags take the warlock's
 * successful harmful spell hits and his periodic damage, and it has no spell_proc_event row, so the script's check is
 * the whole decision: FelArmorTakes lets through the damage a hit or a tick of his own single-target spell dealt, and
 * refuses an area spell's (Rain of Fire's, Hellfire's, its burn of himself too), a heal tick, an event that dealt
 * nothing and every cast end.
 * Only the damage of the warlock himself reaches the aura: a demon's hit is its own event, which no aura of the
 * warlock sees. FelArmor.cpp registers two rows, the check-proc row and the on-proc row of 28176; the on-proc row
 * heals him through FelArmorHeal, once for the aura's dummy effect (a spell with more than one effect reaches an
 * on-proc row once for each).
 */

namespace Warlock
{
    /// Registers Fel Armor's rows on `registry`: the check-proc and on-proc rows of 28176; answers 2, the rows
    /// registered.
    uint32 RegisterFelArmor(SpellHandlerRegistry& registry);

    /// Whether an event heals him: a spell dealt it (`spellKnown`), that spell is no area spell (`areaSpell`, the
    /// engine's IsAreaOfEffectSpell), it is the warlock's successful harmful hit or his periodic damage (`procFlag`),
    /// the hit landed (`procEx` holds a normal or critical hit) and is no periodic heal, and it dealt `damage` above 0.
    bool FelArmorTakes(bool spellKnown, bool areaSpell, uint32 procFlag, uint32 procEx, uint32 damage);

    /// What the heal is for damage of `damage` at `percent` percent: `percent` x `damage` / 100, the fraction cut off;
    /// 0 for a percent of 0 or less. The base points of the heal's one effect.
    int32 FelArmorHeal(int32 percent, uint32 damage);
}

#endif
