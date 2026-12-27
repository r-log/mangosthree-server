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

#ifndef MANGOSSERVER_SPELLS_HOOKS_AFTERCASTHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_AFTERCASTHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"

struct SpellEntry;
class Unit;

class Spell;

/**
 * @file AfterCastHook.h
 * @brief The AfterCast hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// AfterCast's context: the cast that just finished, what it hit, where it was aimed and the item it was cast from.
/// Value: void.
struct AfterCastContext
{
    /// `cast` is the cast that finished (Spell::finish passes this one); a context built outside a cast has none, and
    /// CastTriggeredAtOwnTargets casts nothing.
    AfterCastContext(Unit& casterUnit, SpellEntry const& spellEntry, uint32 enemies, Unit* explicitTarget,
                     bool destinationSet, float x, float y, float z, uint32 itemEntry, Spell* cast = NULL,
                     bool triggeredCast = false, int32* castWord = NULL)
        : caster(casterUnit), spell(spellEntry), enemiesHit(enemies), target(explicitTarget),
          hasDestination(destinationSet), destX(x), destY(y), destZ(z), castItemEntry(itemEntry),
          triggered(triggeredCast), m_cast(cast), m_castWord(castWord)
    {
        AssertSpellSeamOwner(caster);
    }

    /// The caster casts `spellId` at the point, triggered, with this cast's spell as the trigger and no triggering
    /// aura.
    void CastTriggeredAt(float x, float y, float z, uint32 spellId);
    /// The caster casts `spellId` at `to`, triggered, with this cast's spell as the trigger and no triggering aura.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    void CastTriggeredKeepingCooldowns(Unit& to, uint32 spellId);  ///< CastTriggered, no cooldown waited on or started
    /// Starts a cooldown of `ms` on the cast's spell in the caster's store and tells his client (the cooldown packet
    /// Player::ProhibitSpellSchool sends, the spell and `ms`), replacing a cooldown the spell holds.
    void StartCooldown(uint32 ms);
    /// Takes `ms` milliseconds off the caster's running cooldown of `spellId` and tells his client the cut, as
    /// OnProcContext::ShortenCooldown does for the holder of an aura: the store rounds the cut up to whole seconds.
    /// True when it cut; false for a caster that is not a player, an `ms` of 0 or no such running cooldown.
    bool ShortenCooldown(uint32 spellId, uint32 ms);
    /// The caster casts `spellId`, triggered, at this cast's own targets and for its original caster, as
    /// Spell::CastTriggerSpells cast what the cast queued: a new spell started with the cast's targets...
    void CastTriggeredAtOwnTargets(uint32 spellId);
    /// The mana (or other power) the finished cast cost its caster, as the cast took it: the spell's cost with its
    /// caster's modifiers, and 0 for a triggered cast and for a context built outside a cast.
    uint32 PowerCost() const;
    /// The stacks the finished cast's dispel effects removed from their targets, summed over every effect and target (a
    /// dispel that failed its roll removes none)...
    uint32 Dispelled() const;
    /// The Holy Power the finished cast spent, as Spell::GetUsedHolyPower holds it: the power the cost took, 3 under
    /// Divine Purpose, and 0 for a spell that spends none and for a context built outside a cast.
    uint32 UsedHolyPower() const;
    uint32 UsedComboPoints() const;                 ///< the combo points a finisher was cast with; else 0
    int32 CastWord() const;

    Unit& caster;                                   ///< the caster
    SpellEntry const& spell;                        ///< the spell cast
    uint32 enemiesHit;                              ///< the cast's unit targets it hit, not friendly to the caster
    Unit* target;                                   ///< the cast's explicit unit target
    bool hasDestination;                            ///< whether the cast carried a destination
    float destX, destY, destZ;                      ///< the destination when hasDestination
    uint32 castItemEntry;                           ///< the entry of the item the cast started from
    bool triggered;                                 ///< whether the cast was a triggered one

private:
    Spell* m_cast;                                  ///< the cast that finished; NULL outside a cast
    int32* m_castWord;
};

/// `Spell::finish`, once per cast that finished successfully, before the add-target-trigger auras. The outcome is not
/// read: Return() is the same as Continue().
struct AfterCastHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_AFTER_CAST;
    typedef void Value;
    typedef AfterCastContext Context;
};

#endif
