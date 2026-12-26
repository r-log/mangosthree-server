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


#include "spells/classes/druid/feral/PrimalMadness.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    uint32 const TALENT_RANK_1 = 80316;
    uint32 const TALENT_RANK_2 = 80317;
    uint32 const BUFF_RANK_1 = 80879;
    uint32 const BUFF_RANK_2 = 80886;
    uint32 const TIGERS_FURY = 5217;
    uint32 const BERSERK = 50334;

    /// The first of the two cooldowns to come puts the buff on; the second finds it held.
    SpellHandlerOutcome<void> MadnessBegins(AuraApplyContext& ctx)
    {
        if (!ctx.real || ctx.target.IsLoading())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const buff = Druid::PrimalMadnessBuff(Druid::HeldRank(ctx.target, { TALENT_RANK_2, TALENT_RANK_1 }));
        if (buff && !ctx.target.Auras().HasAura(buff))
        {
            uint32 const before = ctx.target.GetPower(POWER_ENERGY);
            // cast by the cooldown's aura, so that the buff starts no procs of its own
            ctx.CastTriggeredByAura(ctx.target, ctx.target, buff, EFFECT_INDEX_0);
            int32 const amount = Druid::HeldRankAmount(ctx.target, { buff }, EFFECT_INDEX_0);
            ctx.target.SetPower(POWER_ENERGY, before + amount);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The last of the two to end takes the buff off, and the energy it gave.
    SpellHandlerOutcome<void> MadnessEnds(AuraRemoveContext& ctx)
    {
        uint32 const other = ctx.spell.ID == TIGERS_FURY ? BERSERK : TIGERS_FURY;
        uint32 const buff = Druid::HeldRank(ctx.target, { BUFF_RANK_2, BUFF_RANK_1 });
        if (buff && !ctx.target.IsLoading() && !ctx.target.Auras().HasAura(other))
        {
            int32 const amount = Druid::HeldRankAmount(ctx.target, { buff }, EFFECT_INDEX_0);
            // read before the buff goes: the lower maximum cuts the energy, and the amount would come off twice
            uint32 const before = ctx.target.GetPower(POWER_ENERGY);
            ctx.RemoveAura(ctx.target, buff);
            ctx.target.SetPower(POWER_ENERGY, Druid::EnergyAfterMadness(before, amount));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The talent's proc effect names no spell: left to its event mask, a direct heal would start it and Berserk, which
    /// deals and heals nothing, would not. The script's yes lets the hit through and drops the cast's end.
    SpellHandlerOutcome<bool> BerserkInBearForm(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(
            ctx.procSpell && Druid::PrimalMadnessRages(ctx.procSpell->ID, ctx.owner.GetShapeshiftForm()));
    }
}

uint32 Druid::PrimalMadnessBuff(uint32 rank)
{
    return rank == TALENT_RANK_1 ? BUFF_RANK_1 : rank == TALENT_RANK_2 ? BUFF_RANK_2 : 0;
}

uint32 Druid::EnergyAfterMadness(uint32 energy, int32 amount)
{
    return energy - std::min(energy, uint32(std::max(amount, 0)));
}

bool Druid::PrimalMadnessRages(uint32 procSpell, ShapeshiftForm form)
{
    return procSpell == BERSERK && form == FORM_BEAR;
}

uint32 Druid::RegisterPrimalMadness(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    for (uint32 cooldown : { TIGERS_FURY, BERSERK })
    {
        rows += RegisterScript<AuraApplyHook>(registry, cooldown, &MadnessBegins) ? 1 : 0;
        rows += RegisterScript<AuraRemoveHook>(registry, cooldown, &MadnessEnds) ? 1 : 0;
    }
    for (uint32 rank : { TALENT_RANK_1, TALENT_RANK_2 })
    {
        rows += RegisterScript<CheckProcHook>(registry, rank, &BerserkInBearForm) ? 1 : 0;
    }
    return rows;
}
