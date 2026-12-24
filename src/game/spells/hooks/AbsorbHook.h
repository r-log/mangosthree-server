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

#ifndef MANGOSSERVER_SPELLS_HOOKS_ABSORBHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_ABSORBHOOK_H

#include "SeamOwner.h"
#include "AuraHandle.h"
#include "HookKeys.h"
#include "data/dbc/DBCEnums.h"

struct SpellEntry;
class Unit;

class Aura;

/**
 * @file AbsorbHook.h
 * @brief The Absorb hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// Absorb's context: a school-absorb aura of the unit hit that the blow reaches, before the shield is spent. Value:
/// void.
struct AbsorbContext
{
    AbsorbContext(Unit& hitUnit, Unit& attackerUnit, SpellEntry const& shieldSpell, SpellEffectIndex effectIndex,
                  AuraHandle const& holder, int32& remainingDamage, int32& absorbAmount, bool reflectAllowed,
                  uint32& reflectSpellId, int32& reflectAmount, Aura*& reflectAura, Aura* thisAura = NULL)
        : target(hitUnit), attacker(attackerUnit), spell(shieldSpell), effIndex(effectIndex), aura(holder),
          remaining(remainingDamage), absorb(absorbAmount), canReflect(reflectAllowed),
          m_reflectSpell(reflectSpellId), m_reflectDamage(reflectAmount), m_reflectAura(reflectAura), m_aura(thisAura)
    {
        AssertSpellSeamOwner(target);
    }

    /// Whether a reflect is already recorded: the engine's reflect aura is set (when the context was built with the
    /// shield's aura), else its reflect spell is.
    bool ReflectTaken() const
    {
        return m_aura ? m_reflectAura != NULL : m_reflectSpell != 0;
    }

    /// Records the engine's reflect: the spell `spellId` cast back at the attacker for `damage`.
    void Reflect(uint32 spellId, int32 damage);

    void CastTriggered(uint32 spellId, int32 const* basePoints = NULL);

    Unit& target;                                   ///< the unit hit
    Unit& attacker;                                 ///< the attacker
    SpellEntry const& spell;                        ///< the shield's spell
    SpellEffectIndex effIndex;                      ///< the shield's effect
    AuraHandle aura;                                ///< the shield's holder
    int32& remaining;                               ///< the blow's remaining damage, which a body may lower
    int32& absorb;                                  ///< what the shield can absorb, which a body may lower
    bool const canReflect;                          ///< whether the blow may be reflected (set by the engine only)

    private:
        uint32& m_reflectSpell;                     ///< the engine's reflect spell
        int32& m_reflectDamage;                     ///< the engine's reflect damage
        Aura*& m_reflectAura;                       ///< the engine's reflect trigger aura
        Aura* m_aura;                               ///< the shield's aura; NULL for a context built by a unit test
};

/// `UnitCombat::CalculateDamageAbsorbAndResist`, for each school-absorb aura of the unit hit that the blow reaches,
/// keyed by the shield's spell, before the shield is spent. Return(): the generic step does not spend this shield (the
/// body took its part itself: the old `continue`); Continue(): the shield is spent as any (the old `break`).
struct AbsorbHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_ABSORB;
    typedef void Value;
    typedef AbsorbContext Context;
};

#endif
