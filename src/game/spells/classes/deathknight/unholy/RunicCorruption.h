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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_RUNICCORRUPTION_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_RUNICCORRUPTION_H

#include "spells/classes/deathknight/DeathKnight.h"

struct OnProcContext;

/**
 * @file RunicCorruption.h
 * @brief Runic Corruption: the leaf Runic Empowerment calls in place of readying a rune.
 *
 * Runic Corruption is a talent of the Unholy tree (tab 400: 51459 and 51462, 50 and 100 percent). A proc of Runic
 * Empowerment then speeds the recharge of all runes by the rank's percent for 3 s (51460) instead; a proc while the
 * buff is held adds 3 s to it.
 */

namespace DeathKnight
{
    /// The file holds no row: answers 0.
    uint32 RegisterRunicCorruption(SpellHandlerRegistry& registry);

    /// For a proc of Runic Empowerment whose holder has a rank of the talent: casts the buff at him, or adds its time
    /// to the buff he holds. False, and nothing done, for a death knight without the talent.
    bool QuickenRunes(OnProcContext& ctx);

    /// The buff's base points for a rank of `percent`: the haste the runes read, and the same off the attack-speed
    /// haste beside it, so that the swing timer is left as it was.
    void RunicCorruptionPoints(int32 percent, int32 (&points)[3]);

    /// The talent's ranks, the higher first, and the buff.
    uint32 const RUNIC_CORRUPTION_RANKS[] = { 51462, 51459 };
    uint32 const RUNIC_CORRUPTION_BUFF = 51460;
    /// The time a proc gives the buff (51460's duration), and adds to it.
    int32 const RUNIC_CORRUPTION_MS = 3000;
}

#endif
