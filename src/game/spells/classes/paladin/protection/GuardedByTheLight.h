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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_GUARDEDBYTHELIGHT_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_GUARDEDBYTHELIGHT_H

#include "spells/classes/paladin/Paladin.h"

struct AfterHitContext;

/**
 * @file GuardedByTheLight.h
 * @brief Guarded by the Light (the Protection talent, ranks 85639 and 85646): the leaves Word of Glory calls.
 *
 * Rank 2's text reads "Increases your Word of Glory by $s1% when used to heal yourself. In addition, any overhealing
 * will create a protective shield equal to the amount of overhealing that lasts for $88063d." The shield (88063, 6 s)
 * belongs to rank 2 alone, and only the direct heal's waste feeds it here, not a tick of the glyph's heal over time.
 * Each rank holds its percent (5, 10) as the amount of its one dummy effect. Word of Glory's done row
 * (holy/WordOfGlory.cpp) multiplies a heal on the paladin himself, a tick of the glyph's heal over time included, by
 * GuardedByTheLightFactor, so the talent adds to the glyphs' summed percent as Selfless Healer does and does not
 * multiply it. Word of Glory's after-hit row calls GuardedShieldFromHeal: a direct heal on the paladin that healed
 * less than it was worth casts the shield for what was wasted, added to what is left of his own shield.
 */

namespace Paladin
{
    /// Guarded by the Light, rank 1 (5 percent) and rank 2 (10 percent, with the shield), the higher first.
    inline constexpr uint32 GUARDED_BY_THE_LIGHT_RANKS[] = { 85646, 85639 };

    /// The rank that gives the shield.
    inline constexpr uint32 GUARDED_BY_THE_LIGHT_SHIELD_RANK = 85646;

    /// The shield the wasted part of Word of Glory becomes: an absorb aura of all schools for 6 s.
    inline constexpr uint32 GUARDED_SHIELD = 88063;

    /// Registers nothing: the talent's rows are Word of Glory's, which calls the leaves below; answers 0.
    uint32 RegisterGuardedByTheLight(SpellHandlerRegistry& registry);

    /// The percent of the paladin's heal on himself the talent adds: the amount of the rank he holds (5, 10), the
    /// higher rank first; 0 for a paladin with neither.
    int32 GuardedByTheLightPercent(Unit const& paladin);

    /// What Word of Glory's done row multiplies the done total of a heal on the paladin by: `percent` added to the
    /// spell modifiers' sum `summedModifier` over that sum alone, as SelflessHealerFactor reckons it.
    float GuardedByTheLightFactor(int32 percent, float summedModifier);

    /// The base points of the shield: `wasted` (the part of the direct heal that found no room) added to `left` (the
    /// amount of the paladin's own standing shield, 0 when he has none), the sum held at INT32_MAX and nowhere else.
    int32 GuardedShield(uint32 wasted, int32 left);

    /// Word of Glory's after-hit row: when the heal was dealt to the paladin himself, he holds rank 2 and the heal
    /// wasted something, he casts GUARDED_SHIELD at himself triggered, for GuardedShield of the wasted part and his own
    /// standing shield. The new holder takes the old one's place, so the 6 s start anew.
    void GuardedShieldFromHeal(AfterHitContext& ctx);
}

#endif
