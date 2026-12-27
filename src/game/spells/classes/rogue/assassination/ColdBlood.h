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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_ASSASSINATION_COLDBLOOD_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_ASSASSINATION_COLDBLOOD_H

#include "spells/classes/rogue/Rogue.h"

class Unit;

/**
 * @file ColdBlood.h
 * @brief Cold Blood (14177) and Deadly Momentum (84590): what uses up a buff that makes the next ability critical.
 */

namespace Rogue
{
    /// What an event of the rogue does with such a buff.
    enum class NextCritUse { Keep, Spend, EngineDecides };

    /// `ability`: the event has a spell; `onList`: the spell has the buff's family and is on its mask; `mutilateHand`:
    /// 5374 or 27576; `flies`: the spell has a speed; `castEnd`: the event is the cast's end, not a hit that landed.
    NextCritUse NextCritUsedBy(bool ability, bool onList, bool mutilateHand, bool flies, bool castEnd);

    /// Cold Blood and Deadly Momentum off `rogue`: a Mutilate that landed has used them.
    void SpendNextCrit(Unit& rogue);

    /// The check-proc rows of the two buffs and Mutilate's after-cast row; answers 3.
    uint32 RegisterColdBlood(SpellHandlerRegistry& registry);
}

#endif
