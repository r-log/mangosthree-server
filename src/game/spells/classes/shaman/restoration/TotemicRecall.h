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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_TOTEMICRECALL_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_TOTEMICRECALL_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file TotemicRecall.h
 * @brief Totemic Recall (36936) and Glyph of Totemic Recall (55438): the share of the mana each recalled totem cost that
 * the shaman gets back: the leaves of TotemicRecall.cpp.
 *
 * Totemic Recall's effect 0 destroys the caster's totems, and Spell::EffectDestroyAllTotems gives back the effect's value
 * in percent of what each totem cost: the mana the cast that summoned it took, Totemic Focus applied (Totem::SummonCost).
 * The value is 25 (the client's text, $39104s2%). The glyph is a flat modifier of +50 on the second effect of 39104, the
 * energize spell that text names; the engine reads the share from 36936's effect 0 alone and applies no modifier to
 * 39104's second effect, so TotemicRecall.cpp registers an effect-value row on 36936 effect 0 that adds the glyph's
 * amount to the value: 75 for a shaman who holds the glyph.
 */

namespace Shaman
{
    /// Registers Totemic Recall's effect-value row on `registry`; answers 1, the rows registered.
    uint32 RegisterTotemicRecall(SpellHandlerRegistry& registry);

    /// The share of the mana each recalled totem cost, in percent: `baseShare` (36936 effect 0's own value, 25) plus
    /// `glyphAmount` (the amount of effect 0 of Glyph of Totemic Recall, 50) for a shaman who holds the glyph; pass 0
    /// for one who does not. The sum is held to what an int32 holds.
    int32 TotemicRecallShare(int32 baseShare, int32 glyphAmount);
}

#endif
