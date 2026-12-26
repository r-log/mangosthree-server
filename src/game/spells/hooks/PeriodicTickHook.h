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

#ifndef MANGOSSERVER_SPELLS_HOOKS_PERIODICTICKHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_PERIODICTICKHOOK_H

#include "SeamOwner.h"
#include "AuraHandle.h"
#include "HookKeys.h"
#include "data/dbc/DBCEnums.h"

struct SpellEntry;
class Unit;

class Aura;

/**
 * @file PeriodicTickHook.h
 * @brief The PeriodicTick hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// PeriodicTick's context. Value: void.
struct PeriodicTickContext
{
    PeriodicTickContext(Unit& targetUnit, Unit* casterUnit, SpellEntry const& spellEntry, SpellEffectIndex effectIndex,
                        AuraHandle const& holder, uint32& tickAmount, bool dummyTick, Aura* thisAura = NULL)
        : target(targetUnit), caster(casterUnit), spell(spellEntry), effIndex(effectIndex), aura(holder),
          amount(tickAmount), dummy(dummyTick), m_aura(thisAura)
    {
        AssertSpellSeamOwner(target);
    }

    /// The aura's caster casts `spellId` at the point, triggered, with the ticking aura's spell as the trigger and no
    /// triggering aura, as AfterCastContext::CastTriggeredAt casts: a cast of the caster's own, so its hits start his
    /// procs.
    void CastTriggeredAt(float x, float y, float z, uint32 spellId, int32 const* basePoints = NULL);
    /// The aura's caster casts `spellId` at `to`, triggered by the ticking aura, as `caster->CastSpell(to, spellId,
    /// true, NULL, aura)` casts: with no item, and the original caster and the triggering spell taken from the aura.
    void CastTriggeredByAura(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    void LoseHealth(uint32 loss);                   ///< `loss` health off as the tick, never the last 1; no log with no aura

    Unit& target;                                   ///< the unit the aura ticks on
    Unit* caster;                                   ///< the aura's caster; NULL when it cannot be found
    SpellEntry const& spell;                        ///< the aura's spell
    SpellEffectIndex effIndex;                      ///< the ticking effect
    AuraHandle aura;                                ///< the aura's holder
    uint32& amount;                                 ///< the tick's damage or heal, which a body may change
    bool dummy;                                     ///< true for the tick of a dummy aura or of a periodic trigger

    private:
        Aura* m_aura;                               ///< ticking effect: CastTriggeredByAura's trigger, LoseHealth's log
};

/// `Aura::PeriodicTick`, before the target's steps (its taken bonus, the crit, its absorb), `Aura::PeriodicDummyTick`,
/// and `Aura::TriggerSpell`, before the trigger spell is looked up. Return() ends the tick.
struct PeriodicTickHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_PERIODIC_TICK;
    typedef void Value;
    typedef PeriodicTickContext Context;
};

#endif
