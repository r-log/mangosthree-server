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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_POLYMORPH_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_POLYMORPH_H

#include "spells/classes/mage/Mage.h"
#include "spells/hooks/AuraHandle.h"

/**
 * @file Polymorph.h
 * @brief The leaves Polymorph.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// The stun Improved Polymorph puts on the target of a mage's Polymorph removed in `mode`: the second rank's
    /// (83047, 3 s) for a caster who knows that rank (`knowsRankTwo`), else the first rank's (83046, 1.5 s) for one who
    /// knows that (`knowsRankOne`); 0 unless damage broke the Polymorph (AURA_REMOVE_BY_DAMAGE), 0 for a caster who
    /// knows neither, and 0 while the target holds Improved Polymorph Marker (87515, `targetMarked`). Defined in
    /// Polymorph.cpp.
    uint32 ImprovedPolymorphStun(AuraRemoveMode mode, bool knowsRankOne, bool knowsRankTwo, bool targetMarked);

    /// Whether Glyph of Polymorph takes an aura of `auraType` off the target a mage's Polymorph lands on: only when the
    /// Polymorph's caster holds the glyph (`casterHoldsGlyph`), and only a damage over time aura, whoever cast it:
    /// SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_PERIODIC_LEECH or SPELL_AURA_PERIODIC_DAMAGE_PERCENT. Defined in
    /// Polymorph.cpp.
    bool GlyphOfPolymorphRemoves(uint32 auraType, bool casterHoldsGlyph);
}

#endif
