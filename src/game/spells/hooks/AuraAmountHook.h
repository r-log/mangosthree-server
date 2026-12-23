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

#ifndef MANGOSSERVER_SPELLS_HOOKS_AURAAMOUNTHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_AURAAMOUNTHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"
#include "data/dbc/DBCEnums.h"

struct SpellEntry;
class Unit;

/**
 * @file AuraAmountHook.h
 * @brief The AuraAmount hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// AuraAmount's context. Value: void.
struct AuraAmountContext
{
    AuraAmountContext(Unit* casterUnit, Unit& targetUnit, SpellEntry const& spellEntry, SpellEffectIndex effectIndex,
                      int32& auraAmount)
        : caster(casterUnit), target(targetUnit), spell(spellEntry), effIndex(effectIndex), amount(auraAmount)
    {
        AssertSpellSeamOwner(target);
    }

    Unit* caster;                                   ///< the aura's caster; NULL when there is none
    Unit& target;                                   ///< the unit the aura is made for
    SpellEntry const& spell;                        ///< the aura's spell
    SpellEffectIndex effIndex;                      ///< the aura's effect
    int32& amount;                                  ///< the amount of one stack, which a body may change
};

/// The `Aura` constructor, after the amount is calculated. The outcome is not read. A school absorb's amount a body
/// leaves is the whole absorb.
struct AuraAmountHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_AURA_AMOUNT;
    typedef void Value;
    typedef AuraAmountContext Context;
};

#endif
