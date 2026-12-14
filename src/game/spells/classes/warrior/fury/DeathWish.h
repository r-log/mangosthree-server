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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_DEATHWISH_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_DEATHWISH_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file DeathWish.h
 * @brief Death Wish: the leaves of DeathWish.cpp.
 *
 * Death Wish (12292, a Fury talent that is also the ability: 100 rage tenths, 180000 ms cooldown, no global cooldown,
 * any stance, dispel type 9, 30000 ms) raises his physical damage by its first effect's 20 and the damage he takes by
 * its third effect's 5 (Glyph of Death Wish, 94374, takes 5 off that effect through a spell modifier). It is an Enrage:
 * the aura state is set while it stands (the engine's holder code), and the Enrage talent does not proc while he holds
 * it (fury/Enrage.cpp). DeathWish.cpp registers two rows on 12292. The cast check refuses the cast, with "can't do
 * that right now", while Enraged Regeneration heals him (fury/EnragedRegeneration.h): no new Enrage effect of his own
 * may be gained then. The apply row, at the real apply, takes the Enrage talent's three buffs off him: the two Enrages
 * exclude each other, so a running Enrage ends when Death Wish starts. Wrecking Crew's buffs (57518, 57519) stay.
 */

namespace Warrior
{
    /// Registers Death Wish's two rows on `registry`; answers 2, the rows registered.
    uint32 RegisterDeathWish(SpellHandlerRegistry& registry);

    /// Death Wish.
    uint32 const DEATH_WISH = 12292;

    /// Whether Death Wish's cast ends a running holder of `spellId`: the three buffs of the Enrage talent (12880,
    /// 14201, 14202), and no other spell (Wrecking Crew's 57518 and 57519 and every other aura stay).
    bool DeathWishEndsEnrage(uint32 spellId);
}

#endif
