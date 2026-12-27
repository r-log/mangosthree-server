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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_MISDIRECTION_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_MISDIRECTION_H

#include "spells/classes/hunter/Hunter.h"
#include "entities/unit/UnitDefines.h"

/**
 * @file Misdirection.h
 * @brief Misdirection (34477), its buff (35079) and its glyph (56829): what Misdirection.cpp registers.
 *
 * The cast names the friend and the fade time (Spell::EffectRedirectThreat); nothing is moved until the hunter's next
 * attack that deals damage or is absorbed, which starts the redirect and the 4 s buff. The redirect ends with the
 * buff. With the glyph, on his pet, Misdirection is ready again once that attack has landed.
 */

namespace Hunter
{
    /// Whether the removal of a Misdirection readies the spell again: the glyph is held, the friend is the hunter's
    /// pet, and the attack it waited for has landed (the aura's charge spent: the default removal mode with nothing
    /// waiting).
    bool GlyphReadiesMisdirection(AuraRemoveMode mode, bool waits, bool onPet, bool glyphed);

    /// Registers the aura-apply, proc and aura-remove rows of 34477 and the aura-remove row of 35079 on `registry`;
    /// answers 4, the rows registered.
    uint32 RegisterMisdirection(SpellHandlerRegistry& registry);
}

#endif
