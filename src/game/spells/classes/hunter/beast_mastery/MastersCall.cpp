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

#include "spells/classes/hunter/beast_mastery/MastersCall.h"
#include "data/dbc/DBCStructure.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const MASTERS_CALL = 53271;
    uint32 const PET_IMMUNITY = 62305;                  ///< the pet's own freedom from roots and snares

    SpellHandlerOutcome<void> MastersCallEffect(DummyEffectContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            Pet* pet = ctx.caster.GetPet();
            if (pet && ctx.target)
            {
                pet->CastSpell(ctx.target, ctx.spell.CalculateSimpleValue(ctx.effIndex), true);
            }
        }
        else if (ctx.target)
        {
            // the second effect's target is the pet
            ctx.target->CastSpell(ctx.target, PET_IMMUNITY, true);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Hunter::RegisterMastersCall(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, MASTERS_CALL, &MastersCallEffect) ? 1 : 0;
}
