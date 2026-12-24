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

#ifndef MANGOSSERVER_SPELLS_HOOKS_AURAAPPLYHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_AURAAPPLYHOOK_H

#include "SeamOwner.h"
#include "AuraHandle.h"
#include "HookKeys.h"
#include "data/dbc/DBCEnums.h"

struct SpellEntry;
class Unit;

/**
 * @file AuraApplyHook.h
 * @brief The AuraApply hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// AuraApply's context. Value: void.
struct AuraApplyContext
{
    AuraApplyContext(Unit& targetUnit, Unit* casterUnit, SpellEntry const& spellEntry, AuraHandle const& holder,
                     bool realApply)
        : target(targetUnit), caster(casterUnit), spell(spellEntry), aura(holder), real(realApply)
    {
        AssertSpellSeamOwner(target);
    }

    /// The target casts `spellId` at `to`, triggered, for the aura's caster, as the holder's boosts cast: with no
    /// triggering spell.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// `from` casts `spellId` at `to`, triggered, as its own cast: with no triggering spell and no other original
    /// caster.
    void CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId);
    /// `from` casts `spellId` at `to`, triggered by the applied holder's aura at `eff` (no trigger when the holder has
    /// none there), with no item and no other original caster...
    void CastTriggeredByAura(Unit& from, Unit& to, uint32 spellId, SpellEffectIndex eff, int32 const* basePoints = NULL);
    /// Removes every aura of `spellId` from `from`.
    void RemoveAura(Unit& from, uint32 spellId);

    Unit& target;                                   ///< the unit the aura is applied to
    Unit* caster;                                   ///< the aura's caster; NULL when it cannot be found
    SpellEntry const& spell;                        ///< the aura's spell
    AuraHandle aura;                                ///< the aura's holder
    /// True at the call after the holder is added. At the call before the stacking checks a body only takes an effect
    /// off the holder, caps its stack or ends the auras it replaces, with what replacing them costs the target.
    bool real;
};

/// `UnitAuras::AddSpellAuraHolder`, before the stacking checks (`real` false, the outcome not read) and at the holder's
/// boosts (`real` true, Return() skips the boosts).
struct AuraApplyHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_AURA_APPLY;
    typedef void Value;
    typedef AuraApplyContext Context;
};

#endif
