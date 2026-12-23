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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_BANEOFHAVOC_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_BANEOFHAVOC_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file BaneOfHavoc.h
 * @brief Bane of Havoc (80240): the leaves of BaneOfHavoc.cpp.
 *
 * The client's text of Bane of Havoc reads "Banes the target for $80240d, causing $80240s1% of all damage done by the
 * Warlock to other targets to also be dealt to the baned target. Only one target can have Bane of Havoc at a time": the
 * bane's aura (80240) is a dummy aura on the target whose first effect holds the percent (15) and whose attributes make
 * it a single-target spell, so that the warlock's tracked single-target list names its one target. The client's data
 * holds the rest as three spells that no script of the server cast before: the tracker (85466, a dummy aura of 300
 * seconds on the warlock whose proc flags take every damage he deals, melee, spell and periodic), the copy (85455, fire
 * damage of no base points, range 50,000 yards, which cannot be missed, cannot crit and carries the client's own
 * no-damage-modifier attribute) and 85468 and 101553, a 30-second tracker and a copy aimed at the caster, which no
 * script casts. BaneOfHavoc.cpp registers three rows: the apply and the removal of the bane, which put the tracker on
 * the warlock and take it off him, and the tracker's on-proc row, which casts the copy at the baned unit for each damage
 * event of the warlock that Warlock::HavocCopies lets through, with the share Warlock::HavocShare makes of it.
 *
 * What is copied was measured on dummies and bosses from October 2010 to July 2011: the damage the warlock deals to
 * units other than the baned one, a direct hit, a tick of a damage over time (each tick), each unit an area spell
 * strikes, the burn of Hellfire on himself (the part he took, not the part an absorb took), and the damage of Burning
 * Embers; not a melee or ranged weapon hit (an event without a spell is not copied; a wand's Shoot is a spell and is),
 * not the damage of his demons, not the copy, not the explosion of Seed of Corruption (27285) and not the tick of
 * Hellfire at the units around him (5857). The copy is the
 * percent of the primary's final damage, its crit and the reductions of the primary's victim included, so that it takes
 * no damage-done bonus of its own and cannot be a second roll of a crit (the data's attributes: it cannot crit, and the
 * done-side table DamageTables.cpp keeps it from the bonus), and it is mitigated by the baned unit's own taken side, its
 * resistance and its absorbs, as fire damage. The tracker holder's ProcChance of 100, the world's proc row (every school,
 * no class mask) and the flags of the data make the engine's own roll pass for each of those events.
 */

namespace Warlock
{
    /// Registers Bane of Havoc's rows on `registry`: the aura-apply and aura-remove rows of 80240 and the on-proc row of
    /// 85466; answers 3, the rows registered.
    uint32 RegisterBaneOfHavoc(SpellHandlerRegistry& registry);

    /// The share of `damage` the copy is for `percent` percent: `damage` x `percent` / 100, the fraction cut off; 0 for a
    /// damage or a percent of 0 or less; at most INT32_MAX. The base points of the copy's one effect.
    int32 HavocShare(int32 damage, int32 percent);

    /// Whether a damage event of the warlock is copied: it has a spell (`procSpellId` is not 0: a melee swing has none),
    /// a victim (`hasVictim`), dealt `damage` above 0, its spell is none of the spells whose damage is not copied (the copy
    /// itself, 85455; Seed of Corruption's explosion, 27285; the tick of Hellfire at the units around the warlock, 5857),
    /// and its victim is not the baned unit (`victimIsBaned`). The warlock's burn of himself (1949) is copied.
    bool HavocCopies(uint32 procSpellId, bool hasVictim, int32 damage, bool victimIsBaned);
}

#endif
