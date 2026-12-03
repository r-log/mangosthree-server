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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_ELEMENTALRESISTANCETOTEM_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_ELEMENTALRESISTANCETOTEM_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file ElementalResistanceTotem.h
 * @brief Elemental Resistance (8185), the aura of Elemental Resistance Totem and of Healing Stream Totem under Glyph of
 * Healing Stream Totem: its amount by the caster's level and the totem that may cast it: the leaves of
 * ElementalResistanceTotem.cpp.
 *
 * ElementalResistanceTotem.cpp registers two rows on 8185. Its aura-amount row gives effect 0 the amount the client's
 * text of Glyph of Healing Stream Totem (55456) reckons from the caster's level, ElementalResistanceAmount, in place
 * of the effect's flat 30: 195 at level 85 for every party and raid member within 30 yards of the totem. Its check-cast
 * row refuses the cast of a Healing Stream Totem (creature entry 3527), which casts 8185 as its second spell, while its
 * owner does not hold the glyph; Elemental Resistance Totem (5927) casts 8185 as its first spell and is never refused.
 */

namespace Shaman
{
    /// Registers Elemental Resistance's rows on `registry`: its aura-amount row and its check-cast row; answers 2, the
    /// rows registered.
    uint32 RegisterElementalResistanceTotem(SpellHandlerRegistry& registry);

    /// The resistance of Elemental Resistance for a caster of level `level`, as the text of Glyph of Healing Stream Totem
    /// reckons it: the level up to 70; the level and five for each level above 70 up to 80; and seven for each level
    /// above 80 besides. 195 at level 85.
    int32 ElementalResistanceAmount(uint32 level);

    /// Whether the cast of Elemental Resistance by a caster of creature entry `casterEntry` is refused: the cast of a
    /// Healing Stream Totem whose owner does not hold the glyph (`ownerHoldsGlyph`).
    bool ElementalResistanceRefused(uint32 casterEntry, bool ownerHoldsGlyph);
}

#endif
