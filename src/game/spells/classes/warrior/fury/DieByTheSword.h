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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_DIEBYTHESWORD_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_DIEBYTHESWORD_H

#include "spells/classes/warrior/Warrior.h"
#include "spells/data/SpellMgr.h"

/**
 * @file DieByTheSword.h
 * @brief Die by the Sword's gate: the ids and leaves of DieByTheSword.cpp.
 *
 * The 4.3.4 client's text of Die by the Sword (81913, 81914) reads "Increases your parry chance by $85386s1% for
 * $85386d whenever you are brought to 20% health or less. This effect cannot occur more often than once every 2
 * minutes." Each rank's first effect is a proc trigger of the buff (85386: 100 percent parry for 4 s; 86624: 100
 * percent for 8 s). The world's proc row (Rel22_16_042) gives both ranks any school, the taken hits' proc flags (a
 * melee hit and a melee spell, a ranged hit and a ranged spell, an area spell, a negative spell and a periodic tick
 * taken) and the 120 s cooldown, which the engine starts at the proc. DieByTheSword.cpp registers one check-proc row on
 * each rank that lets through only a hit taken whose damage leaves him at 20 percent of his maximum health or less, and
 * that only while he holds neither buff. A hit's proc is made before its damage is dealt, so the health the hit leaves
 * is his health less the damage the event carries, which is the damage after his absorbs: a hit his absorbs took
 * whole carries none and is refused. The row's other answers are the engine's own: the chance (100, which asks
 * nothing), the cooldown and the cast of the buff at himself.
 */

namespace Warrior
{
    /// Registers the check-proc rows of both ranks on `registry`; answers 2, the rows registered.
    uint32 RegisterDieByTheSword(SpellHandlerRegistry& registry);

    /// Die by the Sword, ranks 1 and 2.
    uint32 const DIE_BY_THE_SWORD_RANK_1 = 81913;
    uint32 const DIE_BY_THE_SWORD_RANK_2 = 81914;

    /// The buffs the ranks cast at him: rank 1's, 4 s, and rank 2's, 8 s, each 100 percent parry.
    uint32 const DIE_BY_THE_SWORD_BUFF_RANK_1 = 85386;
    uint32 const DIE_BY_THE_SWORD_BUFF_RANK_2 = 86624;

    /// The percent of his maximum health he is brought to or below, the text's "20% health".
    uint32 const DIE_BY_THE_SWORD_PERCENT = 20;

    /// The proc flags of a hit he takes, the ones the rank 2 row of the world holds (664232): a melee hit, a melee
    /// spell, a ranged hit, a ranged spell, an area spell, a negative spell and a periodic tick, each as taken.
    uint32 const DIE_BY_THE_SWORD_TAKEN_HITS =
        PROC_FLAG_TAKEN_MELEE_HIT | PROC_FLAG_TAKEN_MELEE_SPELL_HIT | PROC_FLAG_TAKEN_RANGED_HIT |
        PROC_FLAG_TAKEN_RANGED_SPELL_HIT | PROC_FLAG_TAKEN_AOE_SPELL_HIT | PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT |
        PROC_FLAG_ON_TAKE_PERIODIC;

    /// Whether a hit of `damage`, dealt to a unit at `health` of `maxHealth`, brings it to 20 percent of its maximum
    /// health or less: its health less the damage is at most the maximum times 20 over 100 (a killing blow is one).
    bool BroughtToTwentyPercent(uint32 health, uint32 maxHealth, uint32 damage);
}

#endif
