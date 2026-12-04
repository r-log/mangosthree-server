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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_RESURGENCE_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_RESURGENCE_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file Resurgence.h
 * @brief Resurgence (16180, 16196): the mana a critical heal returns with Water Shield up: the leaves of Resurgence.cpp.
 *
 * The talent's effect 0 holds 50 or 100 (its rank) and its proc mask, widened by the database, admits the critical hits
 * of Healing Wave, Healing Surge, Chain Heal, Riptide, Greater Healing Wave and Unleash Life. The proc row casts the
 * energize 101033, whose value the client scales to 2,292 mana at level 85; a row on 101033's effect value scales that
 * by the rank and by the heal's share (the 4.2.0 text: the full amount for Healing Wave and Greater Healing Wave, three
 * fifths for Healing Surge, Riptide and Unleash Life, a third for Chain Heal). The proc row hands the factor to the
 * value row through the talent's own script word: rank percent times the share in thousandths.
 */

namespace Shaman
{
    /// Registers Resurgence's on-proc rows (16180, 16196) and the effect-value row on 101033 on `registry`; answers 3,
    /// the rows registered.
    uint32 RegisterResurgence(SpellHandlerRegistry& registry);

    /// The share, in thousandths, of the energize a critical `healSpellId` returns: 1000 for Healing Wave (331) and
    /// Greater Healing Wave (77472), 600 for Healing Surge (8004), Riptide (61295) and Unleash Life (73685), 333 for
    /// Chain Heal (1064), the 4.2.0 text's amounts; 0 for any other spell.
    int32 ResurgenceFactor(uint32 healSpellId);

    /// The mana the energize returns: `scaledValue` (101033's value at the caster's level) times `word` (the rank's
    /// percent times the share in thousandths) over 100,000, rounded down; `scaledValue` itself for a word of 0 or less
    /// (an energize cast by something other than the talent), and 0 for a value of 0 or less.
    int32 ResurgenceMana(int32 scaledValue, int32 word);
}

#endif
