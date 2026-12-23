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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SUDDENDEATH_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SUDDENDEATH_H

#include "spells/classes/warrior/Warrior.h"

class Unit;
struct AfterCastContext;

/**
 * @file SuddenDeath.h
 * @brief Sudden Death: the ids and leaves of SuddenDeath.cpp.
 *
 * The 4.3.4 client's text of Sudden Death (29723 and 29725) reads "Your melee hits have a 3% / 6% chance of resetting
 * the cooldown on your Colossus Smash, and you keep 5 / 10 rage after using Execute". Each rank's first effect is a
 * proc trigger of the buff 52437 (a dummy on Colossus Smash's class mask, 2 s); its class mask [0x2010, 0x8, 0] and
 * the missing proc row let only a white swing through. SuddenDeath.cpp registers five rows. The check-proc rows of the
 * two ranks answer as the retail 4.3.4 sniff (build 15595, 2012-05-28) shows it: of the buff's 86 casts, hits followed
 * by one within 0.8 s were 34 of 296 white swings, 19 of 163 Heroic Strikes, 13 of 119 Mortal Strikes, 10 of 94
 * Overpowers, 6 of 53 Colossus Smashes, 10 of 83 Bladestorm ticks and 18 of 206 Opportunity Strikes, about the same
 * rate for each: every melee hit of the warrior starts it, Bladestorm's ticks included. Opportunity Strike (76858) is
 * cast by Strikes of Opportunity's aura, so its hit starts a proc only because ProcTables.cpp lists it among the
 * triggered casts that do (in 9 of the 86 buff casts it is the only candidate source). Heroic Throw (0 of 17), Execute
 * (1 of 19), Slam's hit (0 of 12) and Retaliation's counterattack (0 of 13) did not: 1 of 61 where the others' rate
 * gives about six. That refusal is a ruling, not a fact: as a group it has a chance of about 0.02 (no one spell is
 * significant alone) and agrees with Strikes of Opportunity's own exclusion of the same three. The on-proc rows of the
 * two ranks end Colossus Smash's cooldown whole (the spell's own recovery time, 20 s; a cooldown left with under a
 * second ends), then the proc goes on and the handler casts the buff. The after-cast row of the buff keeps the rule of
 * the Item - Warrior T10 Melee 4P Bonus piece (70847): its first effect's value is the percent chance to cast Extra
 * Charge! (70849) at the warrior. Execute keeps the rank's first effect's value of rage (5 or 10) through
 * ExecuteKeptRage (fury/Execute.cpp).
 */

namespace Warrior
{
    /// Registers the five rows on `registry`: the check-proc and on-proc rows of both ranks and the buff's after-cast
    /// row; answers 5, the rows registered.
    uint32 RegisterSuddenDeath(SpellHandlerRegistry& registry);

    /// Sudden Death, ranks 1 and 2.
    uint32 const SUDDEN_DEATH_RANK_1 = 29723;
    uint32 const SUDDEN_DEATH_RANK_2 = 29725;

    /// The buff the proc casts: a dummy aura on Colossus Smash's class mask, 2 s.
    uint32 const SUDDEN_DEATH_BUFF = 52437;

    /// Item - Warrior T10 Melee 4P Bonus, and the aura its piece makes the buff cast.
    uint32 const T10_MELEE_4P_BONUS = 70847;
    uint32 const EXTRA_CHARGE = 70849;

    /// The after-cast row of a buff of the Item - Warrior T10 Melee 4P Bonus piece (70847): a warrior who wears it
    /// casts Extra Charge! (70849) at himself with the chance of the piece's first effect, a percent, rolled through
    /// the proc seam. Sudden Death's buff (52437) and Bloodsurge's (46916, fury/Bloodsurge.cpp) both register it.
    SpellHandlerOutcome<void> ExtraChargeAfterCast(AfterCastContext& ctx);

    /// Whether an event of `spellId` (0 for a white swing) can start Sudden Death: every melee hit of the warrior can
    /// but Heroic Throw, Execute, Slam's hit and Retaliation's counterattack.
    bool SuddenDeathProcsFrom(uint32 spellId);

    /// The rage, in tenths of a point, `caster` keeps after Execute through Sudden Death: its rank's first effect's
    /// value times ten (50 or 100); 0 for a warrior who holds neither rank. The better rank counts.
    int32 SuddenDeathKeptRage(Unit const& caster);
}

#endif
