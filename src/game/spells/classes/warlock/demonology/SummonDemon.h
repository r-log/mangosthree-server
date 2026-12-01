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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SUMMONDEMON_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SUMMONDEMON_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file SummonDemon.h
 * @brief The five demon summons (Summon Imp 688, Voidwalker 697, Succubus 712, Felhunter 691 and Felguard 30146) and
 * the Soulburn and the Demonic Rebirth they use up: the leaves of SummonDemon.cpp.
 *
 * The client's text of each reads "Soulburn: Instant cast": Soulburn's first effect takes the whole cast time off the
 * summon, and the summon uses Soulburn up. Demonic Rebirth's buff (88448) cuts the cast time of the next summon in the
 * same way. SummonDemon.cpp registers five rows, the cast-start rows of the five ids: a cast the warlock begins uses
 * his Soulburn up (Warlock::ConsumeSoulburn) and his Demonic Rebirth up (Warlock::ConsumeDemonicRebirth). The cast's
 * time is reckoned before the row runs, so a summon begun under Soulburn is instant, a summon begun under Demonic
 * Rebirth is shorter, and the next one takes its whole time.
 */

namespace Warlock
{
    /// Registers the summons' rows on `registry`: the cast-start rows of 688, 697, 712, 691 and 30146; answers 5, the
    /// rows registered.
    uint32 RegisterSummonDemon(SpellHandlerRegistry& registry);
}

#endif
