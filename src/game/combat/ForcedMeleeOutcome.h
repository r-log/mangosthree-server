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

#ifndef MANGOSSERVER_COMBAT_FORCEDMELEEOUTCOME_H
#define MANGOSSERVER_COMBAT_FORCEDMELEEOUTCOME_H

#include "Utilities/ObjectGuid.h"

#include <cstdint>

/**
 * @file ForcedMeleeOutcome.h
 * @brief The seam through which a test fixture forces the outcome of one melee or magic roll.
 *
 * The melee rolls (a white swing's outcome, a special attack's miss, dodge and parry, its block and its crit, a blocked
 * swing's critical block) each ask Combat::TakeForcedOutcome before they roll. The answer is "none" while no source is
 * set, which is always the case in the running server: only the harness's staged warrior calls
 * Combat::SetForcedOutcomeSource. A source that answers true hands the roll its outcome and the roll does not draw.
 * The magic rolls ask too (a harmful spell's hit roll, its resist roll, a damage hit's resist step). The ask can
 * tell the source the chance the roll would draw against (`chance`), so that a fixture reads it back.
 */

namespace Combat
{
    /// The roll that asks: what it decides and which of the attacker's and the victim's rolls it is.
    enum class ForcedRoll : std::uint8_t
    {
        WhiteSwing,     ///< a white swing's outcome (UnitCombat::RollMeleeOutcomeAgainst)
        SpecialHit,     ///< a special attack's miss, dodge and parry (UnitCombat::MeleeSpellHitResult)
        SpecialBlock,   ///< a special attack's block (UnitCombat::IsSpellBlocked; the victim is the unit that blocks)
        SpecialCrit,    ///< a special attack's or a tick's crit (UnitCombat::IsSpellCrit)
        CriticalBlock,  ///< a blocked white swing's critical block (UnitCombat::CalculateMeleeDamage; victim blocks)
        MagicHit,       ///< a harmful magic spell's hit roll (UnitCombat::MagicSpellHitResult; takes Miss; its chance is
                        ///< the miss chance)
        MagicResist,    ///< a magic spell's resist roll (UnitCombat::MagicSpellHitResult; takes Resist; the chance is
                        ///< the resist chance)
        PartialResist   ///< a magic damage hit's resist step (UnitCombat::CalculateDamageAbsorbAndResist; Hit: no step;
                        ///< the chance is the average resistance x 10000, in hundredths of a percent)
    };

    /// What a source forces. A roll takes the kinds it decides: a special attack's hit roll takes Miss, Dodge and
    /// Parry and reads every other kind as a hit; its block roll takes Block and its crit roll takes Crit, and each
    /// reads every other kind as none of its own; a white swing takes every melee kind and reads Resist as a plain hit.
    /// The critical block roll takes Crit (the blocked amount doubles) and reads every other kind as no critical
    /// block. The magic hit roll takes Miss, the magic resist roll takes Resist, and the partial resist step takes
    /// Hit as "no step"; each reads every other kind as a hit.
    enum class ForcedOutcome : std::uint8_t
    {
        Hit,
        Miss,
        Dodge,
        Parry,
        Block,
        Crit,
        Resist
    };

    /// A source of forced outcomes: answers true and sets `outcome` for the roll of `attacker` against `victim`, false
    /// to let the roll draw. `chance` is what the roll was told to draw against, in hundredths of a percent (1200 is
    /// 12%): the critical block roll and the special attacks' block roll tell it, and -1 stands for "not told".
    typedef bool (*ForcedOutcomeSource)(ObjectGuid attacker, ObjectGuid victim, ForcedRoll roll, ForcedOutcome& outcome,
                                        int32 chance);

    /// Sets the source every roll asks; a null pointer (the start-up state) leaves every roll to its own draw.
    void SetForcedOutcomeSource(ForcedOutcomeSource source);

    /// Asks the source for the roll of `attacker` against `victim`, telling it `chance` (-1: not told). False when no
    /// source is set or the source declines, whatever the chance; `outcome` is left as it was then.
    bool TakeForcedOutcome(ObjectGuid attacker, ObjectGuid victim, ForcedRoll roll, ForcedOutcome& outcome,
                           int32 chance = -1);
}

#endif
