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

#ifndef MANGOSSERVER_SPELLS_HOOKS_SELECTTARGETSHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_SELECTTARGETSHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"
#include "data/dbc/DBCEnums.h"

#include <list>

struct SpellEntry;
class Unit;

class Spell;

/**
 * @file SelectTargetsHook.h
 * @brief The SelectTargets hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// SelectTargets's context. Value: void.
struct SelectTargetsContext
{
    /// `cast` is the cast whose targets are selected and `effectRadius` the radius Spell::SetTargetMap holds when the
    /// hook runs: the effect's, as Spell::GetSpellRangeAndRadius reckons it with the caster's radius modifiers...
    SelectTargetsContext(Unit& casterUnit, SpellEntry const& spellEntry, SpellEffectIndex effectIndex,
                         uint32 implicitTargetMode, std::list<Unit*>& unitTargets, uint32& maxTargetCount,
                         Unit* castTargetUnit = NULL, Spell* cast = NULL, float effectRadius = 0.0f,
                         int32* castWord = NULL)
        : caster(casterUnit), spell(spellEntry), effIndex(effectIndex), targetMode(implicitTargetMode),
          targets(unitTargets), maxTargets(maxTargetCount), castTarget(castTargetUnit), m_cast(cast),
          m_radius(effectRadius), m_castWord(castWord)
    {
        AssertSpellSeamOwner(caster);
    }

    /// Puts in the list, in place of the units it holds, the `count` living units of the lowest health percent among
    /// the members of the caster's raid or party and their pets, him and his pet included...
    void RaidOrPartyByHealthWithPets(uint32 count, float radius = 0.0f);
    void GroupByHealthNear(Unit& center, uint32 count);
    /// Fills `out`, cleared first, with the units an area spell of the caster that strikes enemies takes within
    /// `radius` yards of `center`, as AfterHitContext::EnemiesAround takes them...
    void EnemiesAround(Unit const& center, float radius, std::list<Unit*>& out) const;
    /// Sets the word the cast's hits share (Spell::m_scriptWord), which the done and the effect-value rows of the
    /// cast's later hits read (DamageDoneContext::CastWord, EffectValueContext::CastWord)...
    void SetCastWord(int32 value);
    float DistanceFromDestination(Unit const& unit) const;  ///< yards from the cast's destination; 0 outside a cast

    Unit& caster;                                   ///< the caster
    SpellEntry const& spell;                        ///< the spell cast
    SpellEffectIndex effIndex;                      ///< the effect whose targets are selected
    uint32 targetMode;                              ///< the implicit target mode that filled the list
    std::list<Unit*>& targets;                      ///< the effect's unit list, which a body may change
    uint32& maxTargets;                             ///< the most targets the cut after the hook keeps, 0 for no cut
    Unit* castTarget;                               ///< the cast's explicit unit target; NULL when it has none

private:
    Spell* m_cast;                                  ///< the cast whose targets are selected; NULL outside a cast
    float m_radius;                                 ///< the radius Spell::SetTargetMap holds when the hook runs
    int32* m_castWord;                              ///< the cast's shared word (Spell::m_scriptWord)
};

/// `Spell::SetTargetMap`, after the target mode filled the unit list. Return() skips the caster's removal and the cut
/// to the maximum target count.
struct SelectTargetsHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_SELECT_TARGETS;
    typedef void Value;
    typedef SelectTargetsContext Context;
};

#endif
