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

#ifndef MANGOSSERVER_SPELLS_HOOKS_EFFECTVALUEHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_EFFECTVALUEHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"
#include "data/dbc/DBCEnums.h"

struct SpellEntry;
class Unit;

class Spell;

/**
 * @file EffectValueHook.h
 * @brief The EffectValue hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// EffectValue's context. Value: void.
struct EffectValueContext
{
    /// `cast` is the cast the effect belongs to (Spell::HandleEffects and the weapon-damage effects pass theirs); a
    /// context built outside a cast has none, and UsedHolyPower answers 0.
    EffectValueContext(Unit& casterUnit, Unit* targetUnit, SpellEntry const& spellEntry, SpellEffectIndex effectIndex,
                       int32& effectValue, Spell* cast = NULL, int32* castWord = NULL)
        : caster(casterUnit), target(targetUnit), spell(spellEntry), effIndex(effectIndex), value(effectValue),
          m_cast(cast), m_castWord(castWord)
    {
        AssertSpellSeamOwner(caster);
    }

    /// The Holy Power the cast spent, as Spell::GetUsedHolyPower holds it: the power the cost took, 3 under Divine
    /// Purpose (Spell::TakePower sets it so), and 0 for a spell that spends none and for a context built outside a
    /// cast.
    uint32 UsedHolyPower() const;
    /// The word the cast's hits share (Spell::m_scriptWord), as the cast's target rows left it
    /// (SelectTargetsContext::SetCastWord) or an effect-value row of an earlier hit: 0 until a row sets it, and 0 for a
    /// context built outside a cast.
    int32 CastWord() const;
    /// Sets the word the cast's hits share, which the heal's done row of the same hit reads (DamageDoneContext::
    /// CastWord): the effect value is reckoned before the heal's done step.
    void SetCastWord(int32 value);
    uint32 PowerCost() const;                       ///< as AfterCastContext::PowerCost

    Unit& caster;                                   ///< the caster
    Unit* target;                                   ///< the effect's unit target; NULL when it has none
    SpellEntry const& spell;                        ///< the spell cast
    SpellEffectIndex effIndex;                      ///< the effect handled
    int32& value;                                   ///< the effect's value for this target, which a body may change

private:
    Spell* m_cast;                                  ///< the cast the effect belongs to; NULL outside a cast
    int32* m_castWord;                              ///< the cast's shared word (Spell::m_scriptWord)
};

/// `Spell::HandleEffects`, after the effect's value is calculated. The outcome is not read.
struct EffectValueHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_EFFECT_VALUE;
    typedef void Value;
    typedef EffectValueContext Context;
};

#endif
