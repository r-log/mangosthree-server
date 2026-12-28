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

    /// `Extra` more of each amount of an older flask or of a Cataclysm elixir.
    template <int32 Extra>
    SpellHandlerOutcome<void> MoreOfTheMixture(AuraAmountContext& ctx)
    {
        if (DrinksOwnMixture(ctx.target, ctx.spell))
        {
            ctx.amount += Extra;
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

    // The older flasks, the amounts of a 2012 theorycraft model (the normal amount, then the alchemist's)
    RegisterScript<AuraAmountHook>(registry, 53760, &MoreOfTheMixture<64>);   // Endless Rage: attack power 180, 244
    RegisterScript<AuraAmountHook>(registry, 53758, &MoreOfTheMixture<650>);  // Stoneblood: health 1300, 1950 (players' measure since 3.1)
    RegisterScript<AuraAmountHook>(registry, 53755, &MoreOfTheMixture<47>);   // the Frost Wyrm: spell power 125, 172
    RegisterScript<AuraAmountHook>(registry, 54212, &MoreOfTheMixture<47>);   // Pure Mojo: Spirit 90, 137
    RegisterScript<AuraAmountHook>(registry, 28519, &MoreOfTheMixture<47>);   // Mighty Restoration: Spirit 62, 109
    RegisterScript<AuraAmountHook>(registry, 28520, &MoreOfTheMixture<40>);   // Relentless Assault: attack power 120, 160
    RegisterScript<AuraAmountHook>(registry, 17628, &MoreOfTheMixture<23>);   // Supreme Power: spell power 70, 93
    RegisterScript<AuraAmountHook>(registry, 28521, &MoreOfTheMixture<23>);   // Blinding Light: 80, 103
    RegisterScript<AuraAmountHook>(registry, 28540, &MoreOfTheMixture<23>);   // Pure Death: 80, 103
    RegisterScript<AuraAmountHook>(registry, 17627, &MoreOfTheMixture<20>);   // Distilled Wisdom: Intellect 65, 85

    // Elixirs, the amounts of an era forum post
    RegisterScript<AuraAmountHook>(registry, 79635, &MoreOfTheMixture<40>);   // the Master: rating 225, 265
    RegisterScript<AuraAmountHook>(registry, 79631, &MoreOfTheMixture<15>);   // Prismatic: resistance
    RegisterScript<AuraAmountHook>(registry, 79480, &MoreOfTheMixture<120>);  // Deep Earth: armor

    // The other Cataclysm elixirs of 225 rating or Spirit: 40 more, by analogy with the Master's (no source names them)
    RegisterScript<AuraAmountHook>(registry, 79474, &MoreOfTheMixture<40>);   // the Naga
    RegisterScript<AuraAmountHook>(registry, 79477, &MoreOfTheMixture<40>);   // the Cobra
    RegisterScript<AuraAmountHook>(registry, 79632, &MoreOfTheMixture<40>);   // Mighty Speed
    RegisterScript<AuraAmountHook>(registry, 79481, &MoreOfTheMixture<40>);   // Impossible Accuracy
    RegisterScript<AuraAmountHook>(registry, 79468, &MoreOfTheMixture<40>);   // Ghost Elixir
    return 27;
}
