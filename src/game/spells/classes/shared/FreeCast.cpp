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


#include "spells/classes/shared/FreeCast.h"
#include "data/dbc/DBCStructure.h"

bool Shared::FreeCastSpendsOn(SpellEntry const* procSpell)
{
    if (!procSpell)
    {
        return true;
    }
    // A spell with no power and no rune cost was not the one the buff made free (Death Coil's own bolts 47632 and 47633
    // have Death Coil's class mask and would take a second charge).
    return procSpell->GetSpellClassOptions() != NULL && (procSpell->PowerDisplayID != 0 || procSpell->RuneCostID != 0);
}

uint32 Shared::RegisterFreeCast(SpellHandlerRegistry& /*registry*/)
{
    return 0;
}
