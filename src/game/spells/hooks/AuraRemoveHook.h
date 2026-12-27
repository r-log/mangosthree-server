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

#ifndef MANGOSSERVER_SPELLS_HOOKS_AURAREMOVEHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_AURAREMOVEHOOK_H

#include "SeamOwner.h"
#include "AuraHandle.h"
#include "HookKeys.h"
#include "entities/unit/UnitDefines.h"

#include <list>

struct SpellEntry;
class Unit;

/**
 * @file AuraRemoveHook.h
 * @brief The AuraRemove hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// AuraRemove's context. Value: void.
struct AuraRemoveContext
{
    AuraRemoveContext(Unit& targetUnit, Unit* casterUnit, SpellEntry const& spellEntry, AuraHandle const& holder,
                      AuraRemoveMode removeMode, Unit* dispellingUnit = NULL)
        : target(targetUnit), caster(casterUnit), spell(spellEntry), aura(holder), mode(removeMode),
          dispeller(dispellingUnit)
    {
        AssertSpellSeamOwner(target);
    }

    /// The target casts `spellId` at `to`, triggered, for the aura's caster, as the holder's boosts cast: with no
    /// triggering spell.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    void CastTriggeredKeepingCooldowns(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// `from` casts `spellId` at `to`, triggered, as its own cast with the aura's caster as the original caster: with
    /// no triggering spell or aura.
    void CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// Fills `out`, cleared first, with the units an area spell of the aura's caster that strikes enemies takes within
    /// `radius` yards of `center`, as AfterHitContext::EnemiesAround does for the caster of a hit...
    void EnemiesAround(Unit const& center, float radius, std::list<Unit*>& out) const;
    /// Removes every aura of `spellId` from `from`.
    void RemoveAura(Unit& from, uint32 spellId);
    /// Removes from `from` the auras of `spellId` that the removed aura's caster put on it, as AURA_REMOVE_BY_DEFAULT
    /// whatever the mode of this removal.
    void RemoveAuraOfCaster(Unit& from, uint32 spellId);
    /// Puts the aura's spell on `to` anew, by its caster, for `durationMs`; false when he is gone or `to` cannot take it.
    bool GiveAuraFor(Unit& to, int32 durationMs, int32 scriptWord = 0);

    Unit& target;                                   ///< the unit the aura is removed from
    Unit* caster;                                   ///< the aura's caster; NULL when it cannot be found
    SpellEntry const& spell;                        ///< the aura's spell
    AuraHandle aura;                                ///< the aura's holder
    AuraRemoveMode mode;                            ///< why the aura is removed
    Unit* dispeller;                                ///< the unit whose dispel took the holder
};

/// `UnitAuras::RemoveSpellAuraHolder`, at the holder's boosts. Return() skips the boosts.
struct AuraRemoveHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_AURA_REMOVE;
    typedef void Value;
    typedef AuraRemoveContext Context;
};

#endif
