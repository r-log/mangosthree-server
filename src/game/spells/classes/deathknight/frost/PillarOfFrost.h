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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_PILLAROFFROST_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_PILLAROFFROST_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file PillarOfFrost.h
 * @brief Pillar of Frost and its glyph: the ids and leaves of PillarOfFrost.cpp.
 *
 * While Pillar of Frost (51271) lasts, the death knight is not knocked back, pulled or gripped: the grip bit of its
 * mechanic mask (Spells::ImmunityMaskOf) refuses Death Grip, and PillarOfFrost.cpp refuses the knock back and pull
 * effects. A move of those effects that is his own still moves him: cast by him at himself with no other original
 * caster (his boots, his launcher). One that another's aura or a game object makes him cast on himself does not.
 *
 * With Glyph of Pillar of Frost (58635) it also casts 90259, which roots him and makes him immune to loss of control,
 * and takes it off when Pillar of Frost ends. The glyph applied while Pillar of Frost is on him, as at login, casts
 * 90259 too.
 */

namespace DeathKnight
{
    /// Registers Pillar of Frost's rows on `registry`; answers 3, the rows registered.
    uint32 RegisterPillarOfFrost(SpellHandlerRegistry& registry);

    uint32 const PILLAR_OF_FROST = 51271;
    uint32 const GLYPH_OF_PILLAR_OF_FROST = 58635;
    uint32 const PILLAR_OF_FROST_GLYPHED = 90259;
}

#endif
