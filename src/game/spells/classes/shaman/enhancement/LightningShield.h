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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_LIGHTNINGSHIELD_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_LIGHTNINGSHIELD_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file LightningShield.h
 * @brief Lightning Shield (324) and Glyph of Lightning Shield (55448): the charge the glyph keeps: the leaves of
 * LightningShield.cpp.
 *
 * LightningShield.cpp registers an on-proc row on 324 effect 0. Lightning Shield holds three charges and its proc
 * trigger (26364) is the damage; the engine drops one charge after each proc that succeeded. The glyph's text reads
 * "Your Lightning Shield ... keeps 3 charges": the row gives the shield one charge before the engine takes one, so a
 * shield of a shaman with the glyph holds 3 charges after every proc and ends with its duration alone.
 */

namespace Shaman
{
    /// Registers Lightning Shield's on-proc row on `registry`; answers 1, the rows registered.
    uint32 RegisterLightningShield(SpellHandlerRegistry& registry);

    /// The charges a Lightning Shield of `charges` holds when its proc starts, as the glyph leaves them: one more than it
    /// holds when `glyph` (the shaman has Glyph of Lightning Shield) and it holds 1 to 3, so that the engine's drop
    /// after the proc leaves it as it was; `charges` itself for a shield with no glyph, with none (0 is a holder with
    /// no charges) and with more than 3.
    uint32 LightningShieldChargesAtProc(bool glyph, uint32 charges);
}

#endif
