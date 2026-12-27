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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_IMPROVEDSERPENTSTING_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_IMPROVEDSERPENTSTING_H

#include "spells/classes/hunter/Hunter.h"

/**
 * @file ImprovedSerpentSting.h
 * @brief Improved Serpent Sting (19464, 82834): a sting hits at once when it is put on.
 *
 * Every Serpent Sting of his that is put on a unit (1978, and Serpent Spread's 88453 and 88466) casts 83077 with the
 * talent's percent (15 / 30) of the damage of a full 15 s sting. The hit is dealt before the sting's aura is on, so
 * it takes no Noxious Stings of the sting it comes with. It takes no done bonus of its own
 * (Spells::DamageTakesNoDoneBonus): the tick it is reckoned from holds the bonus. A sting that is only lengthened is
 * not put on and hits nothing. ImprovedSerpentSting.cpp registers three pre-hit rows.
 */

namespace Hunter
{
    /// The instant hit of a sting whose tick is `tick`: `percent` percent of `ticks` ticks, truncated; 0 when any is
    /// not above 0, at most INT32_MAX.
    int32 ImprovedStingHit(int32 tick, int32 ticks, int32 percent);
    /// Registers the pre-hit rows of the three Serpent Stings on `registry`; answers the rows registered.
    uint32 RegisterImprovedSerpentSting(SpellHandlerRegistry& registry);
}

#endif
