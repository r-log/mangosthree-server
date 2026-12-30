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

#ifndef MANGOS_SPELL_SPECIALIZATION_RECIPES_H
#define MANGOS_SPELL_SPECIALIZATION_RECIPES_H

#include "Platform/Define.h"

/**
 * @file SpecializationRecipes.h
 * @brief The recipes only one of Engineering's specializations makes. One unlearned keeps them known and is refused
 * their cast until it is held again.
 */
namespace SpecializationRecipes
{
    constexpr uint32 kGnomish = 20219;                      ///< Gnomish Engineer
    constexpr uint32 kGoblin = 20222;                       ///< Goblin Engineer

    /// The Engineering specialization a recipe belongs to, 0 for a recipe of every engineer. The client says so with
    /// the required spell of what the recipe makes, or of the schematic that teaches it (23078, 23096); two pets are
    /// taught by trainers to one side only, and the rest stand in the recipe tables of the 2012 wiki pages of the two.
    inline uint32 Of(uint32 spellId)
    {
        switch (spellId)
        {
            // the client's: transporter, trinkets, helmets, goggles, charge, robot
            case 23489: case 36955: case 30569: case 30574: case 30575: case 56473: case 95705:
            case 23096: case 23129:
            // the trainers' of 2012: De-Weaponized Mechanical Companion
            case 84413:
            // the wiki's
            case 12895: case 12897: case 12899: case 12902: case 12903: case 12905: case 12906: case 12907: case 12759:
            case 30568: case 30570:
                return kGnomish;
            // the client's
            case 23486: case 36954: case 30563: case 30565: case 30566: case 56514: case 95707: case 23078:
            // the trainers' of 2012: Personal World Destroyer
            case 84412:
            // the wiki's
            case 8895: case 12715: case 12716: case 12717: case 12718: case 12754: case 12755: case 12758: case 12760:
            case 12908: case 30558: case 30560:
                return kGoblin;
            default:
                return 0;
        }
    }
}

#endif
