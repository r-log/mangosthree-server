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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_COMBAT_SAVAGECOMBAT_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_COMBAT_SAVAGECOMBAT_H

#include "spells/classes/rogue/Rogue.h"

/**
 * @file SavageCombat.h
 * @brief Savage Combat (51682, 58413): a target takes more physical damage while one of the rogue's lasting poisons is
 * on it. Each rogue's debuff stands on its own, so that it lasts while any of them has a poison there; its percent
 * counts once (Spells::TakenPercentCountsOnce).
 */

namespace Rogue
{
    uint32 const SAVAGE_COMBAT_WEAK = 58684;        ///< 2%, of rank 51682
    uint32 const SAVAGE_COMBAT_STRONG = 58683;      ///< 4%, of rank 58413

    /// Whether `spellId` is a poison that stays on its target: 2818, 3409, 5760, 13218.
    bool IsLastingPoison(uint32 spellId);

    /// Registers the talent ranks' proc check (51682, 58413), the stronger debuff's apply (58683), the four lasting
    /// poisons' removal and the apply of the three that one rogue takes from another; answers 10.
    uint32 RegisterSavageCombat(SpellHandlerRegistry& registry);
}

#endif
