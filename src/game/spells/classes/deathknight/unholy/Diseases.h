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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DISEASES_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DISEASES_H

#include "spells/classes/deathknight/DeathKnight.h"

class Unit;

/**
 * @file Diseases.h
 * @brief The death knight's own diseases on a target, and the strikes that hit harder for each of them.
 *
 * A disease of the knight's own is an aura holder of dispel type disease whose caster is the knight. Burning Blood
 * (98957, the tier 12 two pieces bonus) is none, but a target that holds the knight's counts as having at least two for
 * his strikes (blood/BloodSetBonuses.h). Blood Strike (45902, off hand 66215), Obliterate (49020, off hand 66198),
 * Heart Strike (55050) and Blood-Caked Strike (50463, off hand 61895) hit harder for each of them, and Diseases.cpp
 * registers a done-damage row on each that multiplies the whole hit. Blood Strike, Obliterate and Heart Strike carry
 * the share in one of their effects: Blood Strike's in tenths of a percent (divisor 10), Obliterate's twice the share
 * (divisor 2), Heart Strike's the whole share (divisor 1). Blood-Caked Strike's effect holds its weapon percent, to
 * which each disease adds 12.5 points. The death knight's tier 8 four pieces bonus (64736) raises each disease's share
 * of Blood Strike, Heart Strike, Obliterate and Scourge Strike by its own percent, not Blood-Caked Strike's. Scourge
 * Strike's disease part is a spell of its own (ScourgeStrike.h). Obliterate's two rows also take Merciless Combat
 * (frost/MercilessCombat.h), since a key holds one row.
 */

namespace DeathKnight
{
    /// Registers the done-damage rows of the seven strikes on `registry`; answers the rows registered.
    uint32 RegisterDiseases(SpellHandlerRegistry& registry);

    /// The percent the tier 8 four pieces bonus raises each disease's share by; 0 without it.
    int32 TierEightRaise(Unit const& knight);

    /// The diseases of `knight`'s own that his strikes count on `target`: each spell once, and at least two while the
    /// target holds his Burning Blood.
    uint32 OwnDiseases(Unit const& knight, Unit const& target);

    /// Whether `target` holds `knight`'s own Blood Plague or Frost Fever; no other disease counts.
    bool HasOwnPlagueOrFever(Unit const& knight, Unit const& target);

    /// The multiplier of a strike for `count` diseases, each adding `value` / `divisor` percent, that share raised by
    /// `raise` percent.
    float DiseaseStrikeMultiplier(uint32 count, int32 value, float divisor, int32 raise = 0);

    /// The multiplier of Blood-Caked Strike's weapon percent `value` for `count` diseases, each adding 12.5 points.
    float BloodCakedMultiplier(uint32 count, int32 value);
}

#endif
