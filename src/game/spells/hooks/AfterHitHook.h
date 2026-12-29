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

#ifndef MANGOSSERVER_SPELLS_HOOKS_AFTERHITHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_AFTERHITHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"
#include "data/dbc/DBCEnums.h"

#include <list>

struct SpellEntry;
class Unit;

/**
 * @file AfterHitHook.h
 * @brief The AfterHit hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// AfterHit's context. Value: void.
struct AfterHitContext
{
    /// `castWord`, when given, is the word the cast's hits share (Spell::m_scriptWord): the cast passes its own; a
    /// context built outside a cast has none.
    AfterHitContext(Unit& casterUnit, Unit& targetUnit, SpellEntry const& spellEntry, uint32 dealt, bool critical,
                    uint32 absorbedPart, uint32 resistedPart, bool isHeal, int32* castWord = NULL, uint32 wasted = 0)
        : caster(casterUnit), target(targetUnit), spell(spellEntry), amount(dealt), crit(critical),
          absorbed(absorbedPart), resisted(resistedPart), heal(isHeal), overheal(wasted), m_castWord(castWord)
    {
        AssertSpellSeamOwner(caster);
    }

    /// The caster casts `spellId` at `to`, triggered by this spell.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// The caster casts `spellId` at `to` as CastTriggered does, but the cast neither waits on nor starts a cooldown:
    /// the spell's own cooldown is taken off his store before the cast (which Spell::CheckCast would refuse on it)...
    void CastTriggeredKeepingCooldowns(Unit& to, uint32 spellId);
    /// The caster casts `spellId` at `to`, triggered by his own aura of `auraSpellId` at `auraEffect`, as a proc of
    /// that aura casts: the aura's spell is the trigger and its caster the original caster, so the cast's hits start no
    /// procs...
    bool CastTriggeredByAura(Unit& to, uint32 spellId, uint32 auraSpellId, SpellEffectIndex auraEffect,
                             int32 const* basePoints = NULL);
    /// `from` casts `spellId` at `to`, triggered, with this context's caster as the original caster and this spell as
    /// the trigger.
    void CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// `from` casts `spellId` at `to`, triggered, as his own cast: `from` is the original caster too, and no spell is
    /// the trigger, since a cast of speed 0 takes its trigger's speed (Spell::cast) and would land after this hit...
    void CastTriggeredAsOwn(Unit& from, Unit& to, uint32 spellId);
    /// Fills `out`, cleared first, with the units an area spell of the caster that strikes enemies takes within
    /// `radius` yards of `center`, as the area fill of SPELL_TARGETS_AOE_DAMAGE takes them...
    void EnemiesAround(Unit const& center, float radius, std::list<Unit*>& out) const;
    /// Tells the units around the caster that `to` is immune to his `spellId`, as the engine tells a spell its target
    /// is immune to (UnitCombat::SendSpellMiss, SPELL_MISS_IMMUNE); nothing is cast.
    void ShowImmune(Unit& to, uint32 spellId);
    /// Removes every aura of `spellId` from `from`.
    void RemoveAura(Unit& from, uint32 spellId);
    /// Whether the caster's cooldown store holds `spellId` on cooldown now (a spell cooldown that has not run out, a
    /// category cooldown too, as the store keeps each as one for every spell it covers).
    bool OnCooldown(uint32 spellId) const;
    /// Starts a cooldown of `ms` on `spellId` in the caster's store and tells his client (the cooldown packet
    /// Player::ProhibitSpellSchool sends, the spell and `ms`), replacing a cooldown the spell holds...
    void StartCooldownOf(uint32 spellId, uint32 ms);
    /// The word the cast's hits share (Spell::m_scriptWord), as the cast's target rows and effect-value rows left it: 0
    /// until a row sets it, and 0 for a context built outside a cast.
    int32 CastWord() const;

    Unit& caster;                                   ///< the unit that dealt the heal or the damage
    Unit& target;                                   ///< the unit it was dealt to
    SpellEntry const& spell;                        ///< the spell cast
    uint32 amount;                                  ///< the heal or the damage dealt, after absorbs and resists
    bool crit;                                      ///< whether it was a critical hit
    uint32 absorbed;                                ///< the part absorbed
    uint32 resisted;                                ///< the part resisted; 0 for a heal
    bool heal;                                      ///< true for a heal, false for damage
    uint32 overheal;                                ///< the part of a heal the target had no room for; 0 for damage
    float takenInHit = 0.0f;                        ///< the damage-taken multiplier the damage took; 0 when unknown
    float lowHealthInHit = 0.0f;                    ///< the caster's low-health multiplier it took; 0 when unknown

private:
    int32* m_castWord;                              ///< the cast's shared word (Spell::m_scriptWord)
};

/// `Spell::DoAllEffectOnTarget`, after the heal or the damage is dealt. The outcome is not read.
struct AfterHitHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_AFTER_HIT;
    typedef void Value;
    typedef AfterHitContext Context;
};

#endif
