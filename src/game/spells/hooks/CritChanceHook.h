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

#ifndef MANGOSSERVER_SPELLS_HOOKS_CRITCHANCEHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_CRITCHANCEHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"
#include "data/dbc/SharedDefines.h"

struct SpellEntry;
class Unit;

/**
 * @file CritChanceHook.h
 * @brief The CritChance hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// CritChance's context, for a magic or a melee-class spell with a victim. Value: void.
struct CritChanceContext
{
    CritChanceContext(Unit& casterUnit, Unit& victimUnit, SpellEntry const& spellEntry, DamageEffectType type,
                      float& chance, bool periodicTick = false)
        : caster(casterUnit), victim(victimUnit), spell(spellEntry), damageType(type), critChance(chance),
          periodic(periodicTick)
    {
        AssertSpellSeamOwner(caster);
    }

    Unit& caster;                                   ///< the unit that casts
    Unit& victim;                                   ///< the spell's victim
    SpellEntry const& spell;                        ///< the spell
    DamageEffectType damageType;                    ///< a hit (SPELL_DIRECT_DAMAGE), a damage tick (DOT) or a heal (HEAL)
    float& critChance;                              ///< the crit chance in percent, which a body may change
    bool periodic;                                  ///< a tick of an aura rolls: a heal tick is HEAL with this set
};

/// `UnitCombat::IsSpellCrit`, for a magic or a melee-class spell with a victim, before its family switch. The outcome
/// is not read.
struct CritChanceHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_CRIT_CHANCE;
    typedef void Value;
    typedef CritChanceContext Context;
};

#endif
