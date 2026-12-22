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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_EXORCISM_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_EXORCISM_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file Exorcism.h
 * @brief Exorcism (879, Holy) and its glyph (54934): the leaves of Exorcism.cpp.
 *
 * The client's text reads "Causes ${(m1 + M1) / 2 + 0.344 x the greater of spell power and attack power} Holy damage
 * plus (with the glyph) ${(m1 + M1) / 2 x 0.0688} every $t2 sec for $d to an enemy target. If the target is Undead or
 * Demon, it will always critically hit." The effect holds no coefficient, so Exorcism.cpp adds the 0.344 share to the
 * value of effect 0 itself (an effect-value row); the done percents the engine takes afterwards are unchanged.
 *
 * The glyph's own text reads "Your Exorcism causes an additional 20% of its damage over 6 sec" (54934's first effect
 * holds the 20). Exorcism's second effect, the damage over time (3 ticks of 2 s), is therefore the glyph's: a pre-hit
 * row takes it off every hit of a caster who holds no 54934, and an after-hit row sets the amount of a tick of the
 * holder it leaves: the hit's damage with its absorbed and resisted parts, that percent, divided by the ticks.
 *
 * Against an Undead or a Demon the hit is a crit whatever the roll: a crit-chance row answers 100 for the hit (the
 * client's text names the hit; a tick of the glyph's damage over time keeps the chance it rolls).
 *
 * Exorcism is one of the seven attacks Divine Purpose names: an after-cast row rolls the talent once for a cast that
 * landed on an enemy (Paladin::RollDivinePurpose).
 */

namespace Paladin
{
    /// Registers Exorcism's effect-value, pre-hit, after-hit, crit-chance and after-cast rows (all on 879) on
    /// `registry`; answers 5, the rows registered.
    uint32 RegisterExorcism(SpellHandlerRegistry& registry);

    /// The power share Exorcism's first effect adds to its value: 0.344 of the greater of `attackPower` and
    /// `spellPower` (a spell power below 0 counts as 0), cut to a whole number.
    int32 ExorcismPowerShare(float attackPower, int32 spellPower);

    /// The amount of one tick of the glyph's damage over time: `percent` of a hit of `hit` (the damage dealt with its
    /// absorbed and resisted parts), divided by `ticks`, whole numbers cut as the engine cuts them. 0 for `ticks` of 0
    /// or less.
    int32 ExorcismGlyphTick(uint32 hit, int32 percent, int32 ticks);

    /// Whether Exorcism crits whatever its roll against a victim whose creature type mask is `creatureTypeMask`: a
    /// Demon or an Undead.
    bool ExorcismAlwaysCrits(uint32 creatureTypeMask);
}

#endif
