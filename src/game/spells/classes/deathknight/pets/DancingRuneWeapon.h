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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DANCINGRUNEWEAPON_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DANCINGRUNEWEAPON_H

#include "spells/classes/deathknight/DeathKnight.h"
#include "spells/classes/shared/GuardianAI.h"

/**
 * @file DancingRuneWeapon.h
 * @brief Dancing Rune Weapon: the leaves of DancingRuneWeapon.cpp.
 *
 * The cast (49028) also puts 81256 on the death knight (his parry, and his threat with the glyph) and summons the rune
 * weapon (creature 27893). While it lasts, the weapon repeats ten of his spells at his target, free and triggered, so
 * that its diseases, its damage and its procs are its own and none of his. It strikes with his main-hand weapon's
 * damage and his attack power and critical strike chance as they were at the summon; its own 51906 halves everything it
 * does. Its threat is his, added without his presence. Its Rune Strike takes the attack power share that the spell
 * pays a player alone.
 */

namespace DeathKnight
{
    /// The talent's cast, the knight's buff beside it, and the creature the cast summons.
    uint32 const DANCING_RUNE_WEAPON = 49028;
    uint32 const DANCING_RUNE_WEAPON_BUFF = 81256;
    uint32 const RUNE_WEAPON_ENTRY = 27893;

    /// The auras the weapon casts on itself at the summon: the halved damage and the knight's critical strike chance.
    uint32 const RUNE_WEAPON_DAMAGE_SCALING = 51906;
    uint32 const RUNE_WEAPON_CRIT_SCALING = 110474;

    /// The name the rune weapon's AI is registered under.
    char const* const RUNE_WEAPON_AI = "DeathKnightRuneWeaponAI";

    /// Registers the rune weapon's AI (once), the AfterCast and OnProc rows of 49028 and the EffectValue row of Rune
    /// Strike (56815); answers 3, the rows.
    uint32 RegisterDancingRuneWeapon(SpellHandlerRegistry& registry);

    /// Whether the rune weapon repeats the knight's spell `spellId`. Blood Strike is assumed; Death and Decay, summons
    /// and every other spell it does not repeat.
    bool RuneWeaponCopies(uint32 spellId);

    /// The numbers the rune weapon takes from the knight: the health it was made with, his main-hand weapon's damage
    /// range and attack power, and the weapon's own swing time, by which the attack power's share of a swing goes
    /// (assumed).
    Shared::GuardianNumbers RuneWeaponNumbers(uint32 health, float weaponMin, float weaponMax, int32 attackPower,
                                              uint32 swingMs);
}

#endif
