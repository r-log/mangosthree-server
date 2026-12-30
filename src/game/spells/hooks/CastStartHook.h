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

#ifndef MANGOSSERVER_SPELLS_HOOKS_CASTSTARTHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_CASTSTARTHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"

struct SpellEntry;
class Unit;

/**
 * @file CastStartHook.h
 * @brief The CastStart hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// CastStart's context: a cast its caster has just begun, after its cast time and its global cooldown are set. Value:
/// void.
struct CastStartContext
{
    CastStartContext(Unit& casterUnit, SpellEntry const& spellEntry, Unit* explicitTarget, int32 castTime)
        : caster(casterUnit), spell(spellEntry), target(explicitTarget), castTimeMs(castTime)
    {
        AssertSpellSeamOwner(caster);
    }

    /// The caster casts `spellId` at `to`, triggered, with no trigger spell and no triggering aura, so it does not
    /// travel at this cast's spell's speed: a spell that has no speed of its own lands at once.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// The caster casts the dispel `spellId` at `to` as CastTriggered casts it, and answers the stacks of `to`'s auras
    /// it took off (DispelWatch), as DummyEffectContext::CastTriggeredDispel does.
    uint32 CastTriggeredDispel(Unit& to, uint32 spellId);

    Unit& caster;                                   ///< the caster
    SpellEntry const& spell;                        ///< the spell cast
    Unit* target;                                   ///< the cast's explicit unit target; NULL when it has none
    int32 castTimeMs;                               ///< the cast time in ms the caster was told
};

/// `Spell::Prepare`, once per cast the caster begins himself, after its cast time and global cooldown are set, before
/// an instant cast goes off. The outcome is not read: Return() is the same as Continue().
struct CastStartHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_CAST_START;
    typedef void Value;
    typedef CastStartContext Context;
};

#endif
