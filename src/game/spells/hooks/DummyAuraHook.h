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

#ifndef MANGOSSERVER_SPELLS_HOOKS_DUMMYAURAHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_DUMMYAURAHOOK_H

#include "SeamOwner.h"
#include "AuraHandle.h"
#include "HookKeys.h"
#include "data/dbc/DBCEnums.h"
#include "entities/unit/UnitDefines.h"

struct SpellEntry;
class Unit;

class Aura;

/**
 * @file DummyAuraHook.h
 * @brief The DummyAura hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// DummyAura's context. Value: void.
struct DummyAuraContext
{
    DummyAuraContext(Unit& targetUnit, Unit* casterUnit, SpellEntry const& spellEntry, SpellEffectIndex effectIndex,
                     AuraHandle const& holder, bool applying, AuraRemoveMode removeMode, int32& auraAmount,
                     Aura* thisAura)
        : target(targetUnit), caster(casterUnit), spell(spellEntry), effIndex(effectIndex), aura(holder),
          apply(applying), mode(removeMode), amount(auraAmount), m_aura(thisAura)
    {
        AssertSpellSeamOwner(target);
    }

    /// `from` casts `spellId` at `to`, triggered by this aura effect, as `from->CastSpell(to, spellId, true, NULL,
    /// aura)` casts: with no item, and the original caster and the triggering spell taken from the aura.
    void CastTriggeredByAura(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// `from` casts `spellId` at `to`, triggered, with no triggering spell or aura, as `from->CastSpell(to, spellId,
    /// true)` casts.
    void CastTriggered(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// Removes every aura of `spellId` from `from`.
    void RemoveAura(Unit& from, uint32 spellId);

    Unit& target;                                   ///< the unit the aura is on
    Unit* caster;                                   ///< the aura's caster; NULL when it cannot be found
    SpellEntry const& spell;                        ///< the aura's spell
    SpellEffectIndex effIndex;                      ///< the dummy effect
    AuraHandle aura;                                ///< the aura's holder
    bool apply;                                     ///< true at the apply, false at the un-apply
    AuraRemoveMode mode;                            ///< why the aura is un-applied
    int32& amount;                                  ///< the effect's amount, which a body may change at the apply

    private:
        Aura* m_aura;                               ///< this aura effect, the trigger of CastTriggeredByAura
};

/// `Aura::HandleAuraDummy`, for a real apply or un-apply, before its family switches. Return() ends the handler.
struct DummyAuraHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_DUMMY_AURA;
    typedef void Value;
    typedef DummyAuraContext Context;
};

#endif
