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

#ifndef MANGOSSERVER_SPELLS_HOOKS_DAMAGEDONEHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_DAMAGEDONEHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"
#include "data/dbc/SharedDefines.h"

struct SpellEntry;
class Unit;

/**
 * @file DamageDoneHook.h
 * @brief The DamageDone hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// DamageDone's context. Value: void.
struct DamageDoneContext
{
    /// `castWord`, when given, is the word the cast's hits share (Spell::m_scriptWord): a heal's call and a melee-class
    /// hit's pass it, the magic damage dispatch passes none.
    DamageDoneContext(Unit& casterUnit, Unit& victimUnit, SpellEntry const& spellEntry, DamageEffectType type,
                      float& doneMultiplier, int32* castWord = NULL)
        : caster(casterUnit), victim(victimUnit), spell(spellEntry), damageType(type), doneTotalMod(doneMultiplier),
          m_castWord(castWord)
    {
        AssertSpellSeamOwner(caster);
    }

    /// The word the cast's hits share, 0 until a body sets it and 0 with no cast (a call that passes none).
    int32 CastWord() const;
    /// Sets the word the cast's hits share; nothing with no cast.
    void SetCastWord(int32 value);

    Unit& caster;                                   ///< the unit that deals the damage
    Unit& victim;                                   ///< the unit it is dealt to
    SpellEntry const& spell;                        ///< the spell
    DamageEffectType damageType;                    ///< SPELL_DIRECT_DAMAGE for a hit, DOT for a periodic amount
    float& doneTotalMod;                            ///< the done multiplier, which a body may change

    private:
        int32* m_castWord;                          ///< the cast's shared word; NULL when the call has no cast
};

/// `UnitCombat::SpellDamageBonusDone`, before its family switch, for the spell and for each dummy aura of the caster;
/// the melee dispatch of `UnitCombat::MeleeDamageBonusDone`; and the heal dispatch of
/// `UnitCombat::SpellHealingBonusDone` (HEAL for a direct heal; DOT for a HoT's apply, which a DoT's amount shares; two
/// callers pass SPELL_DIRECT_DAMAGE). The outcome is not read.
struct DamageDoneHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_DAMAGE_DONE;
    typedef void Value;
    typedef DamageDoneContext Context;
};

#endif
