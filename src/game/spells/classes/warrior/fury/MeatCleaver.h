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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_MEATCLEAVER_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_MEATCLEAVER_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file MeatCleaver.h
 * @brief Meat Cleaver's stack a cast: the ids of MeatCleaver.cpp.
 *
 * The 4.3.4 client's text of Meat Cleaver (12329, 12950) reads "Dealing damage with Cleave or Whirlwind increases the
 * damage of Cleave and Whirlwind by 5% / 10% for 10 sec. This effect stacks up to 3 times." Each rank's first effect
 * is a proc trigger of the buff (85738, 85739: 5 / 10 percent a stack on the class mask of Cleave and Whirlwind, 3
 * stacks, 10 s), and the world's proc row (Rel22_16_042) names Cleave and Whirlwind. A cast hits every target it
 * reaches, and each hit would proc the holder once: MeatCleaver.cpp registers one on-proc row on each rank that counts
 * a cast once. The cast is keyed by the spell of the hit, so Whirlwind's main-hand hit (1680) and its off-hand hit
 * (44949, which 1680's third effect casts once at the caster) are each a pass, and a Whirlwind with a weapon in each
 * hand gives two stacks. The rule keeps, in the first two script words of the holder, the passes already counted and
 * the server update they came in (MeatCleaverFirstOfPass): the events of a dual-wield Whirlwind come as the main hand's
 * hits, the off hand's hits and then one more of the main hand's, so a rule that kept only the last spell counted that
 * last one again (the W6 box: three stacks from one Whirlwind). The row lets the first hit of a pass go on to the
 * engine's handler, which casts the buff at him, and fails the others.
 */

namespace Warrior
{
    /// Registers the on-proc rows of both ranks on `registry`; answers 2, the rows registered.
    uint32 RegisterMeatCleaver(SpellHandlerRegistry& registry);

    /// Meat Cleaver, ranks 1 and 2.
    uint32 const MEAT_CLEAVER_RANK_1 = 12329;
    uint32 const MEAT_CLEAVER_RANK_2 = 12950;

    /// The buffs the ranks cast at him: 5 and 10 percent a stack, 3 stacks, 10 s.
    uint32 const MEAT_CLEAVER_BUFF_RANK_1 = 85738;
    uint32 const MEAT_CLEAVER_BUFF_RANK_2 = 85739;

    /// Whether the proc of `spellId` in the server update `update` is the first of its pass: Cleave (845),
    /// Whirlwind's main-hand hit (1680) and its off-hand hit (44949) are each a pass, counted once in an update
    /// whatever order their hits come in; any other spell is a pass of its own bit. `seenPasses` holds the passes
    /// counted in `lastUpdate`; a new update starts them afresh.
    bool MeatCleaverFirstOfPass(int32& seenPasses, int32& lastUpdate, uint32 spellId, int32 update);
}

#endif
