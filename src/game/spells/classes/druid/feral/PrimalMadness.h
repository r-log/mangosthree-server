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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_PRIMALMADNESS_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_PRIMALMADNESS_H

#include "data/dbc/SharedDefines.h"
#include "spells/classes/druid/Druid.h"

/**
 * @file PrimalMadness.h
 * @brief Primal Madness (80316, 80317): what PrimalMadness.cpp registers and the leaves it reckons with.
 *
 * While Tiger's Fury (5217) or Berserk (50334) stands, the druid holds one energy buff (80879 or 80886) that raises
 * his maximum energy, and he gets as much energy when it comes; when the last of the two ends both go down again. A
 * buff he cancels takes its energy at once (Aura::HandleAuraModIncreaseEnergy). In Bear Form Berserk gives him rage at
 * once through the talent's own proc.
 */

namespace Druid
{
    /// The energy buff of the talent rank `rank` (80316 -> 80879, 80317 -> 80886); 0 for any other id.
    uint32 PrimalMadnessBuff(uint32 rank);
    /// `energy` less `amount`, not below 0.
    uint32 EnergyAfterMadness(uint32 energy, int32 amount);
    /// Whether the talent's proc gives rage for `procSpell` cast in `form`: Berserk in Bear Form alone.
    bool PrimalMadnessRages(uint32 procSpell, ShapeshiftForm form);
    /// Registers Primal Madness's rows on `registry`; answers 6, the rows registered.
    uint32 RegisterPrimalMadness(SpellHandlerRegistry& registry);
}

#endif
