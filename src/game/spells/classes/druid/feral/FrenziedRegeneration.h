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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FRENZIEDREGENERATION_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FRENZIEDREGENERATION_H

#include "spells/classes/druid/Druid.h"

/**
 * @file FrenziedRegeneration.h
 * @brief Frenzied Regeneration (22842): more maximum health, health lifted to it, and rage turned into health once a
 * second unless Glyph of Frenzied Regeneration (54810) is held. Mass Regeneration (105737), the raid's share of the
 * tier 13 set, adds and lifts health by the same rows.
 */

namespace Druid
{
    uint32 RegisterFrenziedRegeneration(SpellHandlerRegistry& registry);

    /// The flat bonus that adds `percent` percent of `maxHealth` once the health multiplier `totalPct`, which
    /// `maxHealth` holds already, has raised it; rounded to the nearest.
    int32 AddedMaximumHealth(uint32 maxHealth, int32 percent, float totalPct);

    /// What one tick heals: `hundredths` hundredths of a percent of `maxHealth` for each point of rage, from
    /// `rageTenths` tenths of a point, at most 100 of them.
    int32 FrenziedHeal(uint32 maxHealth, uint32 rageTenths, int32 hundredths);

    /// The larger of `health` and `percent` percent of `maxHealth`.
    uint32 HealthLiftedTo(uint32 health, uint32 maxHealth, int32 percent);
}

#endif
