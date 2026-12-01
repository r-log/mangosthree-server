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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_HANDOFGULDAN_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_HANDOFGULDAN_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file HandOfGuldan.h
 * @brief Hand of Gul'dan's meteor (creature 46157) and Aura of Foreboding: the leaves of HandOfGuldan.cpp.
 *
 * Hand of Gul'dan (71521) triggers 86041, which summons the meteor as a wild summon at its target: a temporary summon of
 * the warlock, of faction 35 and with no owner, that did nothing. The client's text of the curse (86000) reads "any
 * enemy within 4 yards is cursed for 15 sec"; its text of Aura of Foreboding reads "When your Hand of Gul'dan lands, all
 * enemies within 4 yards will be rooted for 2/3 sec and stunned for the same duration if they are still within the Curse
 * of Gul'dan aura 6 sec afterward".
 * HandOfGuldan.cpp registers the name HandOfGuldanAI in the creature AI registry (creature_template 46157's AIName, the
 * world update 22.16.027). On its first update the meteor's AI gives the meteor its summoner as its owner, which a wild
 * summon leaves unset, and the owner's faction, so that the area spells it casts find the warlock's enemies and not the
 * warlock, his party and his pets; casts the curse (86000, an area aura of the enemies within 4 yards, 15 s) at itself;
 * and, for a warlock who holds Aura of Foreboding, casts the root at itself and, 6 s on, the stun: both are areas of
 * the enemies around their caster, so the stun takes exactly those still within 4 yards of the meteor. The hit roll of
 * the stun is the meteor's: the meteor shares the hit its owner holds (Combat::OwnerShareOf).
 * A hostile hit of the meteor's puts it in combat, and a temporary summon in combat starts its lifetime over
 * (TemporarySummon::Update), so the AI ends the meteor's combat at the end of each update: the meteor lasts the 15 s of
 * its summon.
 */

namespace Warlock
{
    /// Registers the creature AI HandOfGuldanAI; answers 0, the rows registered (the AI binds by the world's AIName, no
    /// spell key).
    uint32 RegisterHandOfGuldan(SpellHandlerRegistry& registry);

    /// What the meteor's AI answers to the selector for creature `entry`: PERMIT_BASE_SPECIAL for the meteor (46157),
    /// PERMIT_BASE_NO for any other creature.
    int MeteorAIPermit(uint32 entry);

    /// The root and the stun of Aura of Foreboding for the rank the warlock holds: rank 1 (89604) 93974 and 93975, rank 2
    /// (89605) 93987 and 93986. Both are 0 for rank 0 and for a rank above 2: nothing is cast.
    void ForebodingSpells(uint32 rank, uint32& root, uint32& stun);

    /// The rank of Aura of Foreboding a warlock holds: 2 when he holds the aura of 89605, else 1 when he holds the aura of
    /// 89604, else 0.
    uint32 ForebodingRank(bool holdsRank1, bool holdsRank2);
}

#endif
