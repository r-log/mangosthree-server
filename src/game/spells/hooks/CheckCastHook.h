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

#ifndef MANGOSSERVER_SPELLS_HOOKS_CHECKCASTHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_CHECKCASTHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"
#include "data/dbc/SharedDefines.h"

struct SpellEntry;
class Unit;

/**
 * @file CheckCastHook.h
 * @brief The CheckCast hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// CheckCast's context. Value: SpellCastResult.
struct CheckCastContext
{
    CheckCastContext(Unit const& casterUnit, Unit const* targetUnit, SpellEntry const& spellEntry, bool strictCheck)
        : caster(casterUnit), target(targetUnit), spell(spellEntry), strict(strictCheck)
    {
        AssertSpellSeamOwner(caster);
    }

    Unit const& caster;                             ///< the caster
    Unit const* target;                             ///< the cast's unit target; NULL when it has none
    SpellEntry const& spell;                        ///< the spell cast
    bool strict;                                    ///< `Spell::CheckCast`'s `strict`

    bool InCasterRaid(Unit const& unit) const;      ///< is `unit`, or its master, a player in a player caster's raid
};

/// `Spell::CheckCast`, after the checks of the spell's aura effects. Return(result) refuses the cast unless the result
/// is SPELL_CAST_OK.
struct CheckCastHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_CHECK_CAST;
    typedef SpellCastResult Value;
    typedef CheckCastContext Context;
};

#endif
