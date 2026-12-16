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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DARKINTENT_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DARKINTENT_H

#include "spells/classes/warlock/Warlock.h"

class Unit;

/**
 * @file DarkIntent.h
 * @brief Dark Intent (80398) and the link it makes between the warlock and his target: the leaves of DarkIntent.cpp.
 *
 * The client's text reads "You link yourself with the targeted friendly target, increasing both of your haste by
 * $80398s1%. When you or the linked target gains a critical periodic damage or healing effect, the other gains
 * increased periodic damage and healing lasting for $85759d. You gain $85759s1%, while the target gains
 * ${$85759m1/3}%. Stacks up to $85759u times." The cast triggers 85767 on the target (haste, cast by the warlock);
 * the retail 4.3.4 sniff (build 15595, 2012-05-28), packets 19886 to 19889, shows the same cast sending 85768 on the
 * warlock with the caster flag set: the linked target is its caster. Both hold haste, and each holds a proc: 85767
 * on the target for his critical periodic ticks, 85768 on the warlock for his. A tick of one gives the other the
 * variant of Dark Intent that the receiver's class has, ten spells that differ in the periodic effects they raise
 * (85759 mage, 94310 warlock, 94311 priest, 94312 death knight, 94313 warrior, 94318 druid, 94319 shaman, 94320 hunter,
 * 94323 paladin, 94324 rogue), three stacks of 7 s each. The variant's own value (3) is the warlock's; the target gets
 * a third of it ("the target gains 1%", patch 4.1.0), and direct critical hits give nothing (the hotfix of 2011-04-27).
 * A demon receives the variant of its template's class: the Felhunter's and the Succubus' are class 2 (the paladin's
 * 94323, which the sniff shows on a warlock's Felhunters) and the Imp's class 8 (the mage's 85759).
 *
 * DarkIntent.cpp registers seven rows: the aura-apply row of 85767, which has the warlock cast 85768 on himself for
 * the target; the aura-remove rows of 85767 and 85768, each taking the other off; and a check-proc and an on-proc row
 * on each of 85767 and 85768.
 */

namespace Warlock
{
    /// Registers Dark Intent's rows on `registry`: the aura-apply row of 85767, the aura-remove, check-proc and on-proc
    /// rows of 85767 and of 85768; answers 7, the rows registered.
    uint32 RegisterDarkIntent(SpellHandlerRegistry& registry);

    /// The variant of Dark Intent a unit of class `classId` receives (the CLASS_* of the client's data): the spell of
    /// the class's family among the ten; 0 for a class that has none.
    uint32 DarkIntentVariant(uint32 classId);

    /// The variant `receiver` receives: DarkIntentVariant of his class, whether he is a player or a creature (a
    /// creature's class is its template's: the Felhunter and the Succubus hold 2, the Imp 8); 0 for a class with none.
    uint32 DarkIntentVariantOf(Unit const& receiver);

    /// Whether an event gives the other side a stack: the holder's own periodic tick (`procFlag` holds
    /// PROC_FLAG_ON_DO_PERIODIC) that was a critical hit (`procEx` holds PROC_EX_CRITICAL_HIT), a damage tick or a heal
    /// tick; a direct hit or heal of any kind gives none.
    bool DarkIntentTakes(uint32 procFlag, uint32 procEx);

    /// The percent of periodic damage and healing the target gains for each stack: 1, a third of the variant's own 3
    /// ("${$85759m1/3}%" in the client's text of 4.3.4).
    int32 DarkIntentTargetPercent();
}

#endif
