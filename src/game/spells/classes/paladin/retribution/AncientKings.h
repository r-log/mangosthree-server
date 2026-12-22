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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_ANCIENTKINGS_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_ANCIENTKINGS_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file AncientKings.h
 * @brief The Retribution form of Guardian of Ancient Kings (86698) and its Ancient Power: the leaves of
 * AncientKings.cpp.
 *
 * The form (cast by the dispatch in protection/GuardianOfAncientKings.cpp) summons its guardian, 46506, in front of the
 * paladin and holds an aura of his: "Attacks by you and your Guardian infuse you with Ancient Power". AncientKings.cpp
 * registers five rows:
 *  - an apply row on the form: once the holder is on the paladin, he casts Ancient Crusader (86701) at himself, and
 *    his guardian casts its own (86703) at itself. Both are dummy auras whose client data carries the proc flags of an
 *    attack by the paladin or his guardian; the form's own effect, which triggers a spell the client's data does not
 *    hold (86760), is taken off the paladin's hit by a pre-hit row, so that no error is logged for it;
 *  - a check-proc row on 86701 that drops Consecration's tick (81297): its hits start procs, but no tick counts;
 *  - an on-proc row on each of 86701 and 86703: each attack that dealt damage (a white swing, a spell hit, the hit
 *    each target of an area spell takes, one stack for each) casts Ancient Power (86700, 1 percent Strength a stack,
 *    20 stacks, 30 s) on the paladin, who is the caster of every stack, the paladin's own attack through 86701 and the
 *    guardian's swing through 86703. A miss, a dodge, a hit of no damage (Judgement's own cast, the cast end of a
 *    spell) and an attack a proc made (a seal's extra hit, Hand of Light's hit: the engine lets none of them start
 *    procs) give none. Every stack is the paladin's own cast, so the two sources add to one holder, and each stack
 *    gives the 30 s again.
 * Where the guardian stands (in front of the paladin) and its stance (Assist) are the engine's, by tables in
 * spells/data/SpellTables.h (Spells::SummonsBeforeCaster, Spells::SummonedPetAssists). What the form does when it ends
 * is not here.
 */

namespace Paladin
{
    /// Registers the form's apply and pre-hit rows (86698), the check-proc row of 86701 and the on-proc rows of
    /// 86701 and 86703 on `registry`; answers 5, the rows registered.
    uint32 RegisterAncientKings(SpellHandlerRegistry& registry);

    /// Whether an event of an attack by the paladin or his guardian gives a stack of Ancient Power: it dealt damage
    /// (`damage`, after the victim's absorbs). An event of no damage, whatever it was (a cast end, a spell that deals
    /// none, a hit an absorb took whole), gives none: in the retail 4.3.4 sniff (build 15595, 2012-05-28) a Crusader
    /// Strike, a Judgement of Truth and a guardian swing that an absorb took whole gave no stack in the window where
    /// the other nine attacks each gave one.
    bool AncientPowerFollows(uint32 damage);

    /// Whether an event of `procSpellId` may give a stack: every spell may but Consecration's tick (81297), whose hits
    /// start procs and which no stack counts; 0 (a white swing, which has no spell) may.
    bool AncientPowerCountsSpell(uint32 procSpellId);
}

#endif
