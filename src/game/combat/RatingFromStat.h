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

#ifndef MANGOSSERVER_COMBAT_RATINGFROMSTAT_H
#define MANGOSSERVER_COMBAT_RATINGFROMSTAT_H

#include "Platform/Define.h"

/**
 * The rating a "rating from stat" aura (aura 220) gives for the Spirit its holder gained, as a leaf with no player.
 *
 * The 4.3.4 texts of every Spirit-to-hit talent say "spell hit rating equal to N% of any Spirit gained from items or
 * effects": the Spirit above what the level's class and race give (Unit::GetCreateStat), not the character's whole Spirit.
 * Aura 220 spells of the client data (Spell.dbc, SpellEffect.dbc), the stat in the effect's second misc value:
 *   30672, 30673, 30674  Elemental Precision (shaman), effect 1, 33 / 66 / 100 percent, spell hit, Spirit
 *   33592, 33596         Balance of Power (druid), effect 1, 50 / 100 percent, spell hit, Spirit
 *   53556, 53557         Enlightened Judgements (paladin), effect 2, 50 / 100 percent, melee, ranged and spell hit, Spirit
 *   47573, 47577         Twisted Faith (shadow priest), effect 0, 50 / 100 percent, spell hit, Spirit
 *   49410                Forceful Deflection (death knight), effect 0, 27 percent, parry, Strength: "of your total
 *                        Strength", so it keeps the whole stat and does not use this rule
 * Player::UpdateRating applies this rule to the Spirit holders (misc value B 4) and the whole stat to the others.
 */
namespace Combat
{
    /**
     * @brief The rating a percent of the stat gained gives.
     *
     * @param total The holder's total value of the stat (Unit::GetStat).
     * @param base The value the level's class and race give (Unit::GetCreateStat).
     * @param percent The aura's amount, a percent of the gain.
     * @return (total - base) * percent / 100, cut toward zero as the rating sum cuts it; 0 when the stat stands at or
     *         below its base: nothing was gained, and a lowered stat takes no rating the holder has from elsewhere.
     */
    inline int32 RatingFromGainedStat(float total, float base, int32 percent)
    {
        return total > base ? int32((total - base) * percent / 100.0f) : 0;
    }
}

#endif // MANGOSSERVER_COMBAT_RATINGFROMSTAT_H
