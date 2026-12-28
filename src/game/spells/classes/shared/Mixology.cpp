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

#include "spells/classes/shared/Mixology.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/Register.h"
#include "spells/pipeline/SpellRules.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStructure.h"

namespace
{
    /// 80 more of a flask's primary stat.
    SpellHandlerOutcome<void> PrimaryStatFlask(AuraAmountContext& ctx)
    {
        if (DrinksOwnMixture(ctx.target, ctx.spell))
        {
            ctx.amount += 80;
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Flask of Steelskin: 120 more Stamina.
    SpellHandlerOutcome<void> StaminaFlask(AuraAmountContext& ctx)
    {
        if (DrinksOwnMixture(ctx.target, ctx.spell))
        {
            ctx.amount += 120;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shared::RegisterMixology(SpellHandlerRegistry& registry)
{
    RegisterScript<AuraAmountHook>(registry, 79469, &StaminaFlask);       // Steelskin
    RegisterScript<AuraAmountHook>(registry, 79470, &PrimaryStatFlask);   // the Draconic Mind
    RegisterScript<AuraAmountHook>(registry, 79471, &PrimaryStatFlask);   // the Winds
    RegisterScript<AuraAmountHook>(registry, 79472, &PrimaryStatFlask);   // Titanic Strength
    RegisterScript<AuraAmountHook>(registry, 94160, &PrimaryStatFlask);   // Flowing Water
    RegisterScript<AuraAmountHook>(registry, 92729, &StaminaFlask);       // Flask of Battle: Steelskin
    RegisterScript<AuraAmountHook>(registry, 92725, &PrimaryStatFlask);   // Flask of Battle: the Winds
    RegisterScript<AuraAmountHook>(registry, 92730, &PrimaryStatFlask);   // Flask of Battle: the Draconic Mind
    RegisterScript<AuraAmountHook>(registry, 92731, &PrimaryStatFlask);   // Flask of Battle: Titanic Strength
    return 9;
}
