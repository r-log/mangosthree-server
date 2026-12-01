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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_NETHERWARD_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_NETHERWARD_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file NetherWard.h
 * @brief Nether Ward (91713): the leaf of NetherWard.cpp.
 *
 * The client's Demon Armor (687) and Fel Armor (28176) each hold a third effect, an action-bar override whose class
 * mask names Shadow Ward (6229): the button of Shadow Ward becomes the spell the effect's amount names, which the data
 * sets to 6112, a spell the client's data lacks. The retail 4.3.4 sniff (build 15595, 2012-05-28), packets 19092, 25157
 * and 94159 for Fel Armor and 17654 for Demon Armor, shows that effect with the value 6229, Shadow Ward itself, for a
 * warlock without the talent. Nether Ward (the talent's passive aura, 91713) reads "Transforms your Shadow Ward into
 * Nether Ward. You must be within Demon Armor or Fel Armor in order for the transformation effect to occur": the
 * absorb it casts is 91711, which shares Shadow Ward's recovery category. NetherWard.cpp registers four rows: the
 * amount of the override effect of both armors, which is made with the aura, and the apply and the removal of the
 * talent, which set the amount of the armor the warlock already wears; the cast handler reads that amount when the
 * client casts Shadow Ward (it swaps the cast for the spell the override aura's amount names, and the amount is sent
 * to the client with the aura).
 */

namespace Warlock
{
    /// Registers Nether Ward's rows on `registry`: the aura-amount rows of 687 and 28176 and the aura-apply and
    /// aura-remove rows of 91713; answers 4, the rows registered.
    uint32 RegisterNetherWard(SpellHandlerRegistry& registry);

    /// The spell the armors' action-bar override names: Nether Ward's absorb (91711) for a warlock that holds the talent
    /// (`holdsNetherWard`), Shadow Ward (6229) for one that does not.
    int32 WardOverride(bool holdsNetherWard);
}

#endif
