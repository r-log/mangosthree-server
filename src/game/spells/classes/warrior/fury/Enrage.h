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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_ENRAGE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_ENRAGE_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Enrage.h
 * @brief The Enrage talent: the leaves of Enrage.cpp.
 *
 * The 4.3.4 client's text of Enrage (12317, 13045, 13046) reads "Your melee hits have a $h% chance to Enrage you,
 * giving you a $12880s1% physical damage bonus for $12880d": each rank is an aura (aura 42) that triggers its buff
 * (12880, 14201, 14202: physical damage done 3, 7 and 10 percent for 9000 ms, dispel type 9) at 3, 6 and 9 percent on
 * any melee hit, a white swing of either hand or a melee special. The client's data gives the three ranks no class
 * mask, and the world's proc row of rank 1 (which let only critical strikes start it) is deleted in 22.16.041, so the
 * chance is rolled on every hit that deals damage. Enrage.cpp registers one check-proc row on each rank: the talent
 * does not proc while he holds Death Wish (the two Enrages exclude each other: Death Wish's own cast ends a running
 * one) and not while Enraged Regeneration heals him (fury/EnragedRegeneration.h); every other event passes with
 * Continue, so the engine's masks and hit kinds still decide. The row runs after the chance is rolled, so a roll that
 * lands is taken and then refused.
 */

namespace Warrior
{
    /// Registers the check-proc row of each rank of the Enrage talent on `registry`; answers 3, the rows registered.
    uint32 RegisterEnrage(SpellHandlerRegistry& registry);

    /// The Enrage talent's ranks: 12317 (3 percent), 13045 (6) and 13046 (9).
    uint32 const ENRAGE_RANK_1 = 12317;
    uint32 const ENRAGE_RANK_2 = 13045;
    uint32 const ENRAGE_RANK_3 = 13046;

    /// The buffs the ranks trigger: 12880 (physical damage +3), 14201 (+7) and 14202 (+10), 9000 ms each.
    uint32 const ENRAGE_BUFF_RANK_1 = 12880;
    uint32 const ENRAGE_BUFF_RANK_2 = 14201;
    uint32 const ENRAGE_BUFF_RANK_3 = 14202;

    /// Whether the talent may proc: neither Death Wish (`deathWish`) nor Enraged Regeneration (`regeneration`) is held
    /// by its owner.
    bool EnrageProcAllowed(bool deathWish, bool regeneration);
}

#endif
