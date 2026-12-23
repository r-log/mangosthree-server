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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULLINK_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULLINK_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file SoulLink.h
 * @brief Soul Link (19028): the leaves of SoulLink.cpp.
 *
 * The client's text of Soul Link reads "When active, $?s63312[${25}][${20}]% of all damage taken by the caster is taken
 * by your Imp, Voidwalker, Succubus, Felhunter, Felguard, or enslaved demon instead": 20 percent, and 25 with Glyph of
 * Soul Link (63312: a dummy aura whose first effect is the 5 the glyph adds). The spell itself (19028) only gives the
 * demon its pet aura 25228 (the world's `spell_pet_auras` row), which the demon casts at itself: an area aura of the
 * demon's owner (SPLIT_DAMAGE_PCT, 20, every school, 100 yards), so that the demon holds one holder of it and the warlock
 * holds one more, each with the demon as its caster; the engine's damage split
 * (UnitCombat::CalculateDamageAbsorbAndResist) takes the share from the amount of the warlock's holder when the damage
 * is dealt. SoulLink.cpp registers one row, the aura-amount row of 25228's first effect, which runs for both holders
 * when the aura is made: the amount is the data's 20 plus the glyph's amount (Warlock::SoulLinkGlyphBonus) of the glyph
 * the demon's owner holds then. A glyph put on or taken off after Soul Link is out shows at the next Soul Link.
 */

namespace Warlock
{
    /// Registers Soul Link's row on `registry`: the aura-amount row of 25228; answers 1, the rows registered.
    uint32 RegisterSoulLink(SpellHandlerRegistry& registry);

    /// The percent Glyph of Soul Link adds to the share of the warlock's damage the demon takes, from `glyphAmount`, the
    /// amount of the first effect of the glyph's aura (5): that amount, and 0 for no amount or a negative one.
    int32 SoulLinkGlyphBonus(int32 glyphAmount);
}

#endif
