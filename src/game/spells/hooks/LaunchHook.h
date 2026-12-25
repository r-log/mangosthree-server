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

#ifndef MANGOSSERVER_SPELLS_HOOKS_LAUNCHHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_LAUNCHHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"
#include "data/dbc/DBCEnums.h"
#include "spells/data/SpellAuraDefines.h"

struct SpellEntry;
class Unit;

/**
 * @file LaunchHook.h
 * @brief The Launch hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// Launch's context: the cast that goes off. Value: void.
struct LaunchContext
{
    LaunchContext(Unit& casterUnit, SpellEntry const& spellEntry, uint32 castTimeMs, Unit* explicitTarget = NULL)
        : caster(casterUnit), spell(spellEntry), castTime(castTimeMs), target(explicitTarget)
    {
        AssertSpellSeamOwner(caster);
    }

    /// Removes from the caster every holder with an aura of `type` whose amount is below 0: the slows of that type, not
    /// its hastes.
    void RemoveSlowsOf(AuraType type);
    /// The caster casts `spellId` at `to`, triggered, with no trigger spell and no triggering aura (as
    /// CastStartContext::CastTriggered casts): the cast goes off before the cast-end proc that drops a charge of a
    /// modifier this cast uses...
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    bool CastTriggeredByAura(Unit& to, uint32 spellId, uint32 auraSpellId, SpellEffectIndex auraEffect,
                             int32 const* basePoints = NULL);

    Unit& caster;                                   ///< the caster
    SpellEntry const& spell;                        ///< the spell cast
    uint32 castTime;                                ///< the cast time in ms the cast's timer started at
    Unit* target;                                   ///< the cast's unit target, maybe dead or the caster; NULL if none
};

/// `Spell::cast`, once per cast that goes off, before the caster's cast-end proc. The outcome is not read: Return() is
/// the same as Continue().
struct LaunchHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_LAUNCH;
    typedef void Value;
    typedef LaunchContext Context;
};

#endif
