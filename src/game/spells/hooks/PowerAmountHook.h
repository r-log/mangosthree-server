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

#ifndef MANGOSSERVER_SPELLS_HOOKS_POWERAMOUNTHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_POWERAMOUNTHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"
#include "data/dbc/SharedDefines.h"

class Unit;

/**
 * @file PowerAmountHook.h
 * @brief The PowerAmount hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// PowerAmount's context: a change of a power of a unit that holds an aura 328 naming that power. Value: void.
struct PowerAmountContext
{
    PowerAmountContext(Unit& holderUnit, Powers changed, int32 was, int32 is, int32 named, bool wasEmptied)
        : unit(holderUnit), power(changed), before(was), now(is), amount(named), emptied(wasEmptied)
    {
        AssertSpellSeamOwner(unit);
    }

    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);

    Unit& unit;                                     ///< the unit whose power changed, which holds the aura
    Powers power;                                   ///< the power
    int32 before;                                   ///< its signed value before the change
    int32 now;                                      ///< its signed value now
    int32 amount;
    bool emptied;
};

/// `PowerAmountReached`, once for each aura 328 naming the power, before its trigger spell. Return() skips that cast.
struct PowerAmountHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_POWER_AMOUNT;
    typedef void Value;
    typedef PowerAmountContext Context;
};

#endif
