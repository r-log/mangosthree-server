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

/**
 * @file Fervor.cpp
 * @brief The focus Fervor gives the hunter's pet.
 */

#include "spells/classes/hunter/beast_mastery/Fervor.h"
#include "data/dbc/DBCStructure.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const FERVOR = 82726;
    uint32 const FERVOR_PET = 82728;                    ///< the pet's 50 focus

    /// 82728 carries the same cooldown as Fervor, which paces the two already: the cast keeps no cooldown of its own.
    SpellHandlerOutcome<void> FeedPet(AfterCastContext& ctx)
    {
        Pet* pet = ctx.caster.GetPet();
        if (pet && pet->IsAlive())
        {
            ctx.CastTriggeredKeepingCooldowns(*pet, FERVOR_PET);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::RegisterFervor(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterCastHook>(registry, FERVOR, &FeedPet) ? 1 : 0;
}
