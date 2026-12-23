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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_ELEMENTALFOCUS_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_ELEMENTALFOCUS_H

#include "spells/classes/shaman/Shaman.h"

class Unit;

/**
 * @file ElementalFocus.h
 * @brief Elemental Focus (16164), the Clearcasting it gives (16246) and Elemental Oath's damage while it stands: the
 * leaves of ElementalFocus.cpp.
 *
 * Elemental Focus triggers Clearcasting on a spell crit of its row; Clearcasting holds two charges. Its first effect
 * lowers the mana cost of the spells of its mask, its second adds the Oath's percent to the shaman's Fire, Frost and
 * Nature damage, and its third the same to Earthquake. ElementalFocus.cpp registers three rows:
 *  - on Clearcasting, a check-proc row that lets a charge fall only at the cast end of a spell the cost modifier makes
 *    cheaper, one charge for each cast. It refuses the hits, and the cast ends of the spells the discount does not reduce
 *    (a spell with no class options, or with no cost, as Earthquake's tick). On the engine's own path such a cast end
 *    spends a charge through the first effect, and the hit of a spell with no damage effect (a positive aura's) another
 *    through the second. It answers Continue for what it admits, so the engine's own masks still run;
 *  - on Clearcasting, an aura-amount row that gives the second and third effects the amount of the Elemental Oath rank
 *    the shaman holds (51466, 51470): the effects hold 0 in the data, so Clearcasting raises nothing without the talent;
 *  - on Elemental Focus, a check-proc row that refuses the overload copies by id (an overload never gives Clearcasting)
 *    and lets every other event go on to the engine's row.
 */

namespace Shaman
{
    /// Registers Elemental Focus' three rows on `registry`; answers 3, the rows registered.
    uint32 RegisterElementalFocus(SpellHandlerRegistry& registry);

    /// Whether an event takes a charge of Clearcasting: it is the end of a cast (`castEnd`) of a spell the aura's cost
    /// modifier makes cheaper (`costReduced`).
    bool ClearcastingSpends(bool castEnd, bool costReduced);

    /// The percent Elemental Oath gives while Clearcasting stands: `pointsTwo` for the second rank held (`rank2`),
    /// else `pointsOne` for the first (`rank1`), else 0. The points are the ranks' own, read from the client's data by
    /// the row.
    int32 ElementalOathBonus(bool rank1, bool rank2, int32 pointsOne, int32 pointsTwo);

    /// Whether `shaman` holds the Elemental Oath rank `rank` as his own talent: a holder of it whose caster is himself. A
    /// raid member holds another shaman's rank through its raid aura (effect 0), which gives him no damage.
    bool HoldsOwnOath(Unit const& shaman, uint32 rank);

    /// Whether Elemental Focus takes an event whose spell is `procSpell`: every spell but the overload copies of
    /// Lightning Bolt (45284), Chain Lightning (45297) and Lava Burst (77451).
    bool ElementalFocusProcs(uint32 procSpell);
}

#endif
