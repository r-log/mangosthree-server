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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_HANDOFSALVATION_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_HANDOFSALVATION_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file HandOfSalvation.h
 * @brief Hand of Salvation (1038) with Glyph of Salvation (63225): the leaves of HandOfSalvation.cpp.
 *
 * Hand of Salvation's first effect (aura 227) casts 53055 every second, which takes 2% of the target's threat off each
 * time; its second (aura 103, a total-threat modifier of 0 points) is the amount the client's tooltip reads: "Reduces
 * total threat by 53055s1% each second" while it holds 0, "Threat temporarily reduced" when it holds more. Glyph of
 * Salvation's text reads "Hand of Salvation no longer permanently reduces threat over time but instead reduces all
 * threat as long as Hand of Salvation lasts". HandOfSalvation.cpp registers an aura-apply row and an aura-amount row on
 * 1038: for a paladin who holds the glyph, the periodic effect is taken off the holder before the target holds it, and
 * the second effect's amount is a reduction of all threat (a total-threat modifier below zero holds that much of the
 * target's threat off each enemy while the holder lasts, and gives it back when it ends).
 */

namespace Paladin
{
    /// Registers Hand of Salvation's aura-apply and aura-amount rows on `registry`; answers 2, the rows registered.
    uint32 RegisterHandOfSalvation(SpellHandlerRegistry& registry);

    /// Glyph of Salvation, the aura a paladin holds with the glyph set.
    inline constexpr uint32 GLYPH_OF_SALVATION = 63225;

    /// The threat reduction that is all of a unit's threat, as the amount of Hand of Salvation's second effect: a
    /// total-threat modifier of -THREAT_ALL holds that many points of the target's threat off each enemy, above any
    /// threat a unit holds.
    inline constexpr int32 THREAT_ALL = 1000000000;

    /// What Hand of Salvation's second effect's amount is for a paladin who holds the glyph (`glyph`): the reduction of
    /// all threat, -THREAT_ALL; `amount`, the effect's own, for one who does not.
    int32 SalvationThreatAmount(bool glyph, int32 amount);
}

#endif
