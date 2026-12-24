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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_LIGHTOFDAWN_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_LIGHTOFDAWN_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file LightOfDawn.h
 * @brief Light of Dawn (85222, Holy): the leaves of LightOfDawn.cpp.
 *
 * The client's text reads "Consumes all Holy Power to send a wave of healing energy before you, healing up to 6 (4
 * with Glyph of Light of Dawn) of the most injured targets in your party or raid within a 30 yard frontal cone for $s1
 * per charge of Holy Power". The spell has two heal effects with the same value and coefficient: the first at the
 * friends in a cone of 180 degrees in front of the paladin (target 59, SpellTargetRestrictions field 1), the second at
 * the paladin himself, which always heals him once.
 *
 * The first effect's list is cut here (SelectTargets): the units of the cone that are members of his raid or party, or
 * their pets, the living ones of the lowest health percent first, himself left out, at most 5 (3 with the glyph, whose
 * first effect holds the 2 places it takes away): with his own heal that is the 6 (4) of the text. The heal is a spell
 * heal (spells/data/tables/HealTables.cpp): spell power at its coefficient, the done percents, the glyph's +25 percent
 * (its second effect) and the crit roll. Each charge of Holy Power the cast spent heals once more, as Word of Glory's
 * do (the effect-value row writes the charges into the cast's word, the done row multiplies the done total by them).
 * The cast needs a charge of Holy Power (Divine Purpose's mask in the client's data leaves this spell out), and spends
 * Divine Purpose when the paladin holds it.
 */

namespace Paladin
{
    /// Registers Light of Dawn's select-targets row, effect-value row, done row and launch row (85222) on `registry`;
    /// answers 4, the rows registered.
    uint32 RegisterLightOfDawn(SpellHandlerRegistry& registry);

    /// The members other than the paladin whom a cast of Light of Dawn heals with its first effect: 5 (the 6 of the
    /// text with himself), less `glyphCut` (the places the glyph takes away: the amount of its first effect, 2), and
    /// never below 0.
    uint32 LightOfDawnOthers(int32 glyphCut);

    /// Whether the cast of spell can take unit for one of its places, as Spell::CheckTarget will not refuse it
    /// after the pick: the caster always; any other unit not unattackable and not unselectable (but for the caster's own
    /// pet or charm), and within the caster's line of sight unless the spell ignores it (its attribute or a disables
    /// row). Filling the places with units the check later drops would leave a place empty.
    bool LightOfDawnCanTake(Unit const& caster, Unit const& unit, SpellEntry const& spell);
}

#endif
