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

#ifndef MANGOSSERVER_SPELLS_HOOKS_ATTACKPOWERHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_ATTACKPOWERHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"

class Unit;

/**
 * @file AttackPowerHook.h
 * @brief The AttackPower hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// AttackPower's context. Value: void.
struct AttackPowerContext
{
    AttackPowerContext(Unit& formedUnit, float& attackPowerFactor)
        : unit(formedUnit), factor(attackPowerFactor)
    {
        AssertSpellSeamOwner(unit);
    }

    Unit& unit;                                     ///< the unit whose melee attack power is reckoned
    float& factor;                                  ///< what its whole attack power is multiplied by; 1 at the call
};

/// `Player::UpdateAttackPowerAndDamage`, melee, for the spell of the shapeshift aura he wears. The outcome is not
/// read.
struct AttackPowerHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_ATTACK_POWER;
    typedef void Value;
    typedef AttackPowerContext Context;
};

#endif
