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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_GROUNDINGTOTEM_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_GROUNDINGTOTEM_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file GroundingTotem.h
 * @brief Grounding Totem (creature entry 5925) and Glyph of Grounding Totem (55441): which of the totem's two spells it
 * casts and what the reflect does to the totem: the leaves of GroundingTotem.cpp.
 *
 * The totem's template carries two spells (creature_template_spells): the magnet 8178, which draws a harmful spell cast
 * on a party member to the totem and ends the totem, and the reflect 89523 (a reflect aura of the party, one charge),
 * which Totem::Summon casts at the totem itself as its second spell. The client's text of Grounding Totem (8177)
 * names the glyph: "$?s55441[reflect one harmful spell cast on a nearby party member back at the caster][redirect one
 * harmful spell cast on a nearby party member to itself], destroying the totem". GroundingTotem.cpp registers a
 * check-cast row on each of the two spells so that the totem casts the one the glyph names and not the other, and an
 * on-proc row on the reflect that destroys the totem when its charge is spent.
 */

namespace Shaman
{
    /// Registers Grounding Totem's rows on `registry`: a check-cast row on 8178 and on 89523 and an on-proc row on 89523;
    /// answers 3, the rows registered.
    uint32 RegisterGroundingTotem(SpellHandlerRegistry& registry);

    /// Whether the cast of `spellId` (8178, the magnet, or 89523, the reflect) by a caster of creature entry
    /// `casterEntry` is refused: a Grounding Totem casts the magnet unless its owner holds the glyph
    /// (`ownerHoldsGlyph`) and the reflect only when he does; a caster of any other entry, and any other spell, is
    /// never refused.
    bool GroundingRefused(uint32 spellId, uint32 casterEntry, bool ownerHoldsGlyph);

    /// Whether a proc of the reflect's holder spends the reflect: its extra proc flags (PROC_EX_*) name a reflect. A
    /// harmful spell the holder's owner took that was not reflected spends nothing and ends no totem.
    bool GroundingReflectSpent(uint32 procEx);
}

#endif
