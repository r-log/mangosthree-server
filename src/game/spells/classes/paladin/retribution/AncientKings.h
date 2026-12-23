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
#include "spells/hooks/AuraHandle.h"

/**
 * @file AncientKings.h
 * @brief The Retribution form of Guardian of Ancient Kings (86698) and its Ancient Power: the leaves of
 * AncientKings.cpp.
 *
 * The form (cast by the dispatch in protection/GuardianOfAncientKings.cpp) summons its guardian, 46506, in front of the
 * paladin and holds an aura of his: "Attacks by you and your Guardian infuse you with Ancient Power". AncientKings.cpp
 * registers nine rows, five of them for the stacks:
 *  - an apply row on the form: once the holder is on the paladin, he casts Ancient Crusader (86701) at himself, and
 *    his guardian casts its own (86703) at itself. Both are dummy auras whose client data carries the proc flags of an
 *    attack by the paladin or his guardian; the form's own effect, which triggers a spell the client's data does not
 *    hold (86760), is taken off the paladin's hit by a pre-hit row, so that no error is logged for it;
 *  - a check-proc row on 86701 that drops Consecration's tick (81297) and Ancient Fury's hits (86704): their hits
 *    start procs, but no tick and no Fury hit counts;
 *  - an on-proc row on each of 86701 and 86703: each attack that dealt damage (a white swing, a spell hit, the hit
 *    each target of an area spell takes, one stack for each) casts Ancient Power (86700, 1 percent Strength a stack,
 *    20 stacks, 30 s) on the paladin, who is the caster of every stack, the paladin's own attack through 86701 and the
 *    guardian's swing through 86703. A miss, a dodge, a hit of no damage (Judgement's own cast, the cast end of a
 *    spell) and an attack a proc made (a seal's extra hit, Hand of Light's hit: the engine lets none of them start
 *    procs) give none. Every stack is the paladin's own cast, so the two sources add to one holder, and each stack
 *    gives the 30 s again.
 * Where the guardian stands (in front of the paladin) and its stance (Assist) are the engine's, by tables in
 * spells/data/tables/SummonPetTables.h (Spells::SummonsBeforeCaster, Spells::SummonedPetAssists).
 *
 * The form ends after its 30 s, or when its guardian dies, and four more rows answer that:
 *  - a pet-death row on the form: the engine runs the summon spell's row for a guardian that dies as for any pet, and
 *    the row takes the owner's own holder of the form off as a cancel;
 *  - an aura-remove row on the form, which answers an expiry or that cancel: when the paladin is alive and in the world
 *    and holds stacks of Ancient Power, he casts Ancient Fury (86704) at once, and then, whatever removed the form (a
 *    map change and his death included, which cast nothing), his Ancient Power and his Ancient Crusader end, and the
 *    guardian's own Ancient Crusader with them. The cast is immediate, so it is dealt while his Ancient Power still
 *    stands, and its own hits, which start his procs, give no stack (the check-proc row drops them);
 *  - a target row on Ancient Fury's area: the enemies within 10 yards that count in the split (alive, seen, no
 *    critter: Paladin::CountsInSplit) are kept, the others are taken off, and the count is written to his Ancient
 *    Power, the word of its first effect;
 *  - a done row on Ancient Fury: the hit's multiplier takes the stacks over that count, so that each of them takes
 *    the base and 6.1 percent of his spell power for each stack, divided evenly (the engine multiplies the two
 *    together, so the stacks go in the multiplier and the spell's own value is the one stack's).
 */

namespace Paladin
{
    /// Registers the form's apply, pre-hit, aura-remove and pet-death rows (86698), the check-proc row of 86701, the
    /// on-proc rows of 86701 and 86703, and the target and done rows of Ancient Fury (86704) on `registry`; answers 9,
    /// the rows registered.
    uint32 RegisterAncientKings(SpellHandlerRegistry& registry);

    /// Whether an event of an attack by the paladin or his guardian gives a stack of Ancient Power: it dealt damage
    /// (`damage`, after the victim's absorbs). An event of no damage, whatever it was (a cast end, a spell that deals
    /// none, a hit an absorb took whole), gives none: in the retail 4.3.4 sniff (build 15595, 2012-05-28) a Crusader
    /// Strike, a Judgement of Truth and a guardian swing that an absorb took whole gave no stack in the window where
    /// the other nine attacks each gave one.
    bool AncientPowerFollows(uint32 damage);

    /// Whether an event of `procSpellId` may give a stack: every spell may but Consecration's tick (81297), whose hits
    /// start procs and which no stack counts, and Ancient Fury (86704), whose hits start his procs while his stacks are
    /// being read; 0 (a white swing, which has no spell) may.
    bool AncientPowerCountsSpell(uint32 procSpellId);

    /// Whether the end of the form casts Ancient Fury: the holder left for an expiry (`mode` AURA_REMOVE_BY_EXPIRE) or
    /// the cancel the guardian's death makes (AURA_REMOVE_BY_CANCEL), the paladin is `alive` and `inWorld`, and he
    /// holds `stacks` of Ancient Power above 0. Any other removal (a map change, his death) casts nothing.
    bool AncientFuryUnleashed(AuraRemoveMode mode, bool alive, bool inWorld, uint32 stacks);

    /// The multiplier Ancient Fury's hit takes: `stacks` of Ancient Power over `targets`, the units the split kept
    /// (a count below 1 is 1). 20 stacks among 3 units: 20 / 3 of the one-stack hit.
    float AncientFuryShare(uint32 stacks, int32 targets);
}

#endif
