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

#ifndef MANGOSSERVER_SPELLS_HOOKS_PREHITHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_PREHITHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"
#include "data/dbc/DBCEnums.h"

struct SpellEntry;
class Unit;

class Item;

/**
 * @file PreHitHook.h
 * @brief The PreHit hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// PreHit's context: a unit the cast hits, after the cast's precast spells and before the unit's aura holder and
/// effects. Value: void.
struct PreHitContext
{
    PreHitContext(Unit& casterUnit, Unit& hitUnit, SpellEntry const& spellEntry, Item* item, uint32* hitEffects = NULL,
                  uint32 triggerSpellId = 0, Unit* explicitTarget = NULL, float* hitMultiplier = NULL)
        : caster(casterUnit), target(hitUnit), spell(spellEntry), castItem(item), triggeredBySpell(triggerSpellId),
          castTarget(explicitTarget), m_hitEffects(hitEffects), m_hitMultiplier(hitMultiplier)
    {
        AssertSpellSeamOwner(caster);
    }

    /// The caster casts `spellId` at `to`, triggered, from the cast's item, with no triggering aura and no trigger
    /// spell: as the cast's precast spells are cast. A non-zero entry of `basePoints` replaces that effect's value.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// Takes the effect `effIndex` off this unit's hit: the engine handles the cast's other effects on it as before,
    /// and on the other units the cast hits as their own hits say.
    void SkipEffect(SpellEffectIndex effIndex);
    /// The school mask of the hit unit's current non-melee casts an interrupt effect of this cast would stop (the test
    /// of Spell::EffectInterruptCast, Spell::StopsOnInterrupt): 0 when it casts nothing an interrupt stops...
    uint32 InterruptibleSchools() const;
    void ScaleHit(float share)                      ///< this unit's damage or heal times `share`; spells with no speed
    {
        if (m_hitMultiplier)
        {
            *m_hitMultiplier *= share;
        }
    }

    Unit& caster;                                   ///< the caster
    Unit& target;                                   ///< the unit hit
    SpellEntry const& spell;                        ///< the spell cast
    Item* castItem;                                 ///< the item the spell is cast from; NULL when none
    uint32 triggeredBySpell;                        ///< the id of the spell that triggered the hit's cast; 0 for none
    Unit* castTarget;                               ///< the cast's explicit unit target; NULL when it has none

private:
    uint32* m_hitEffects;                           ///< the hit's effect mask on this unit; NULL outside a hit
    float* m_hitMultiplier;                         ///< Spell::m_hitMultiplier of this unit's hit; NULL outside a hit
};

/// `Spell::DoSpellHitOnUnit`, once per unit hit, after the precast spells and before the unit's aura holder and
/// effects. The outcome is not read: Return() is the same as Continue().
struct PreHitHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_PRE_HIT;
    typedef void Value;
    typedef PreHitContext Context;
};

#endif
