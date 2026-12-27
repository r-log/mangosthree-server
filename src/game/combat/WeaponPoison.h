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

#ifndef MANGOSSERVER_COMBAT_WEAPONPOISON_H
#define MANGOSSERVER_COMBAT_WEAPONPOISON_H

#include "Platform/Define.h"
#include "entities/unit/UnitDefines.h"

struct SpellEntry;
struct SpellItemEnchantmentEntry;
class Item;
class Unit;

/**
 * @file WeaponPoison.h
 * @brief What a weapon's enchantment and its poison do at a hit: whether a swing starts them, the chance of each, and
 * the cast of the poison for a swing, an ability or a script.
 */

namespace Combat
{
    /// A swing with this outcome starts the weapon's on-hit spells: not a miss, a dodge, a parry or an evade. A block
    /// and a full absorb are hits.
    bool SwingStartsEnchants(MeleeHitOutcome outcome);

    /// The chance in percent of an enchantment's combat spell before the owner's modifiers: `perMinute` procs a minute
    /// by the weapon's base speed `delayMs`, else the enchantment's own chance `ownChance`, else `weaponDefault`.
    float EnchantChance(float perMinute, uint32 delayMs, uint32 ownChance, float weaponDefault);

    /// The poison on `weapon` (its temporary enchantment's combat spell with DISPEL_POISON); NULL when it bears none.
    SpellEntry const* PoisonOn(Item const& weapon);

    /// The chance in percent that a hit of `owner` with `weapon` starts the enchantment's effect `effect`: its rate a
    /// minute by the weapon's base speed, else its own number, else the weapon's default; then his chance and frequency
    /// modifiers.
    float EnchantProcChance(Unit& owner, Item const& weapon, SpellItemEnchantmentEntry const& enchant, uint32 effect);

    /// As a landed swing with `hand` does: its poison rolled (Combat::ProcChanceLands) and cast at `target`; true when
    /// cast. False when the weapon bears none. `share` cuts the chance: Vile Poisons gives Fan of Knives a third to
    /// all of it.
    bool RollWeaponPoison(Unit& attacker, Unit& target, WeaponAttackType hand, float share = 1.0f);

    /// Its poison cast at `target` without a roll; false when the weapon bears none.
    bool CastWeaponPoison(Unit& attacker, Unit& target, WeaponAttackType hand);
}

#endif
