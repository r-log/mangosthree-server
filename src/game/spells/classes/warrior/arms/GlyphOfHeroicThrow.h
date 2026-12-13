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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_GLYPHOFHEROICTHROW_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_GLYPHOFHEROICTHROW_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file GlyphOfHeroicThrow.h
 * @brief Glyph of Heroic Throw: the leaf of GlyphOfHeroicThrow.cpp.
 *
 * The glyph's aura (58357) triggers Sunder Armor's debuff (58567) from a spell of its class mask. The client's text
 * says Heroic Throw "applies Sunder Armor to the target"; the mask also fits Heroic Strike and twenty creature
 * strikes, so GlyphOfHeroicThrow.cpp registers one check-proc row that lets the glyph proc from Heroic Throw alone.
 */

namespace Warrior
{
    /// Registers the glyph's row on `registry`; answers 1, the rows registered.
    uint32 RegisterGlyphOfHeroicThrow(SpellHandlerRegistry& registry);

    /// Glyph of Heroic Throw.
    uint32 const GLYPH_OF_HEROIC_THROW = 58357;

    /// Heroic Throw.
    uint32 const HEROIC_THROW = 57755;

    /// Whether an event of `spellId` may start the glyph: only Heroic Throw.
    bool GlyphOfHeroicThrowProcsFrom(uint32 spellId);
}

#endif
