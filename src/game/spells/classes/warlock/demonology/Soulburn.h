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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULBURN_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULBURN_H

#include "spells/classes/warlock/Warlock.h"

class Unit;

/**
 * @file Soulburn.h
 * @brief Soulburn (74434) and the companion aura it brings (93312): the leaves of Soulburn.cpp.
 *
 * The client's text reads "Consumes a Soul Shard, allowing you to use the secondary effects on some of your spells":
 * the aura holds for 15 s and makes the summons and Soul Fire instant (its first effect), and the first of those
 * spells, Soul Fire, a summon, Healthstone or Demonic Circle: Teleport, uses it up. The retail 4.3.4 sniff (build
 * 15595, 2012-05-28), packets 55955, 55956, 182051 and 182052, shows Soulburn Dummy (93312) cast with every Soulburn,
 * on the warlock beside 74434 with no duration, and both leaving in one update at the start of the spell that uses
 * Soulburn up (packets 56272 and 182484). Soulburn.cpp registers two rows: the after-cast row of 74434, which casts the
 * dummy at the warlock, and the aura-remove row of 74434, which takes the dummy off whenever Soulburn leaves (an
 * expiry, a cancel, Drain Life's own use-up in the engine, or ConsumeSoulburn). The spells that use Soulburn up call
 * ConsumeSoulburn from their own files: Soul Fire, the summons, Healthstone, Demonic Circle: Teleport and Searing Pain,
 * which uses it up once its hit has landed (SearingPain.cpp).
 */

namespace Warlock
{
    /// Registers Soulburn's rows on `registry`: the after-cast row and the aura-remove row of 74434; answers 2, the
    /// rows registered.
    uint32 RegisterSoulburn(SpellHandlerRegistry& registry);

    /// Uses `caster`'s Soulburn up: when he holds 74434, takes it off with the dummy 93312 and answers true; answers
    /// false, and changes nothing, when he does not.
    bool ConsumeSoulburn(Unit& caster);
}

#endif
