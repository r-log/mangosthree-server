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

#ifndef MANGOSSERVER_SPELLS_HOOKS_AURAEXPIREHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_AURAEXPIREHOOK_H

#include "SeamOwner.h"
#include "AuraHandle.h"
#include "HookKeys.h"

struct SpellEntry;
class Unit;

/**
 * @file AuraExpireHook.h
 * @brief The AuraExpire hook of a spell script: its context and its hook type.
 *
 * Where the hook runs and what a body may change are in design/spell-script-hooks.md.
 */

/// AuraExpire's context: a holder whose time has run out, still on its unit with every effect. Value: void.
struct AuraExpireContext
{
    AuraExpireContext(Unit& targetUnit, Unit* casterUnit, SpellEntry const& spellEntry, AuraHandle const& holder)
        : target(targetUnit), caster(casterUnit), spell(spellEntry), aura(holder)
    {
        AssertSpellSeamOwner(target);
    }

    /// The target casts `spellId` at `to`, triggered, as AuraRemoveContext::CastTriggered.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);

    Unit& target;                                   ///< the unit that holds the aura
    Unit* caster;                                   ///< the aura's caster; NULL when it cannot be found
    SpellEntry const& spell;                        ///< the aura's spell
    AuraHandle aura;                                ///< the aura's holder
};

/// `UnitAuras::UpdateHolders`, before an expired holder is taken off: what a script puts on takes its place without
/// a gap, and may take the holder off itself. The outcome is not read.
struct AuraExpireHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_AURA_EXPIRE;
    typedef void Value;
    typedef AuraExpireContext Context;
};

#endif
