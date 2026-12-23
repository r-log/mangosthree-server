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

#ifndef MANGOSSERVER_SPELLS_DATA_TABLES_CASTRULETABLES_H
#define MANGOSSERVER_SPELLS_DATA_TABLES_CASTRULETABLES_H

#include "Platform/Define.h"

/**
 * @file CastRuleTables.h
 * @brief How a cast is read: the overload copies, what an interrupt stops, and the speed buff marker.
 */

/// Whether a triggered overload spell ignores the cast time it carries from the spell that triggered it, or a triggered
/// copy whose scaling row repeats the cast time of the spell it copies.
bool IsOverloadIgnoringCastTime(uint32 spellId);

struct SpellEntry;

/// The marker a speed buff puts on its holder for as long as it lasts, which the client names as the aura that
/// excludes the caster from such a buff: Run Speed Marker 96223.
uint32 SpeedBuffMarker();

/// Whether `spell`'s aura restrictions exclude the caster on the speed-buff marker (its SpellAuraRestrictions row's
/// ExcludeCasterAuraSpell is SpeedBuffMarker()), so the buff carries it. A spell with no restrictions row answers
/// false, but for Body and Soul's second rank (65081), which retail marks though its data names no marker.
bool CarriesSpeedBuffMarker(SpellEntry const& spell);

namespace Spells
{
    /// Whether an interrupt stops a cast of the given prevention type and attribute Ex7 word. The 4.3.4 client's test
    /// (CGUnit_C::ProcessCastNotInterruptible) shows a cast as interruptible when its prevention type holds the silence
    /// bit (0x1; the data also holds 3 and 7) or it holds Ex7 0x2000 (a cast it never shows with the shield), and reads
    /// no interrupt flag of the spell: neither does this.
    bool InterruptStopsCast(uint32 preventionType, uint32 attributesEx7);
}

#endif
