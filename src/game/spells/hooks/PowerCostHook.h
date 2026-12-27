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

#ifndef MANGOSSERVER_SPELLS_HOOKS_POWERCOSTHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_POWERCOSTHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"
#include "Platform/Define.h"

struct SpellEntry;
class Unit;

/**
 * @file PowerCostHook.h
 * @brief The PowerCost hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// PowerCost's context: the cost of a spell for `caster`, its modifiers and cost auras in it. Value: void.
struct PowerCostContext
{
    PowerCostContext(Unit& casterUnit, SpellEntry const& spellEntry, uint32& powerCost)
        : caster(casterUnit), spell(spellEntry), cost(powerCost)
    {
        AssertSpellSeamOwner(caster);
    }

    Unit& caster;                                   ///< the caster
    SpellEntry const& spell;                        ///< the spell
    uint32& cost;                                   ///< the cost, which a body may change
};

/// `Spell::CalculatePowerCost`, at its end, for a cost that depends on the caster's state. The outcome is not read.
struct PowerCostHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_POWER_COST;
    typedef void Value;
    typedef PowerCostContext Context;
};

#endif
