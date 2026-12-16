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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_EARTHSHIELD_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_EARTHSHIELD_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file EarthShield.h
 * @brief Earth Shield (974): the amount one charge heals for, and the heal a charge casts: the leaves of EarthShield.cpp.
 *
 * EarthShield.cpp registers an aura-amount row and an on-proc row on 974. The amount is fixed when the shield is cast:
 * the client's base (effect 0, scaled by level: 1,416 at level 85) plus the shaman's Nature healing power times
 * Earth Shield's coefficient (the 4.3 theorycraft's 0.1949 per charge, "the spell power at the time it is cast"), then
 * his healing-done percents (Improved Shields' third among them) and Glyph of Earth Shield's percent (63279 effect 0:
 * 20); neither Deep Healing nor the holder's healing taken is in it (the retail 4.3.4 sniff, build 15595: the same
 * amount on holders at different health, the holder's bonus only in the heals). Each charge casts the heal 379 at the
 * holder with that amount, as the shaman's heal, and that heal takes the holder's healing-taken percents once. The
 * engine adds no spell power share of its own to 974 (its effects are a dummy and a pushback aura, no heal or damage
 * effect), so the share is the row's.
 */

namespace Shaman
{
    /// Registers Earth Shield's aura-amount row and on-proc row on `registry`; answers 2, the rows registered.
    uint32 RegisterEarthShield(SpellHandlerRegistry& registry);

    /// The theorycraft's coefficient of Nature healing power per charge: 0.1949. A ruling, not a client number: the
    /// 4.3 theorycraft's coefficient table (medium evidence).
    float EarthShieldCoefficient();

    /// The spell power share of a charge: `healingPower` times `coefficient`, rounded down; 0 for a power of 0 or less.
    int32 EarthShieldShare(int32 healingPower, float coefficient);

    /// The amount a charge heals for: `amount` (the shield's amount after the done percents) raised by
    /// `glyphPercent` (Glyph of Earth Shield's effect 0 amount, 20; 0 without the glyph), rounded down; 0 for an
    /// amount of 0 or less.
    int32 EarthShieldGlyphed(int32 amount, int32 glyphPercent);
}

#endif
