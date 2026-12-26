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

#include "spells/classes/druid/feral/Furor.h"
#include "Utilities/Util.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"

#include <algorithm>

namespace
{
    /// The amount of the Furor rank he holds; 0 without the talent.
    int32 FurorOf(Unit const& druid)
    {
        for (uint32 rank : Druid::FUROR_RANKS)
        {
            SpellEntry const* talent = druid.Auras().HasAura(rank) ? sSpellStore.LookupEntry(rank) : NULL;
            if (talent)
            {
                return talent->CalculateSimpleValue(EFFECT_INDEX_0);
            }
        }
        return 0;
    }
}

uint32 Druid::EnergyKept(uint32 before, int32 furor)
{
    return std::min(before, uint32(std::max(furor, 0)));
}

void Druid::FurorBefore(AuraApplyContext& ctx, ShapeshiftForm form)
{
    if (form == FORM_CAT)
    {
        // one more than the energy, so that no energy is told from nothing noted
        ctx.aura.ScriptWord(EFFECT_INDEX_0) = int32(ctx.target.GetPower(POWER_ENERGY)) + 1;
    }
}

void Druid::FurorEntered(AuraApplyContext& ctx, ShapeshiftForm form)
{
    if (form == FORM_CAT)
    {
        int32 const noted = ctx.aura.ScriptWord(EFFECT_INDEX_0);
        int32 const kept[MAX_EFFECT_INDEX] =
            { int32(EnergyKept(noted > 0 ? uint32(noted - 1) : 0, FurorOf(ctx.target))), 0, 0 };
        ctx.target.SetPower(POWER_ENERGY, 0);
        if (kept[EFFECT_INDEX_0])
        {
            ctx.CastTriggered(ctx.target, FUROR_ENERGY, kept);
        }
    }
    else if (form == FORM_BEAR)
    {
        ctx.target.SetPower(POWER_RAGE, 0);
        int32 const chance = FurorOf(ctx.target);
        if (chance && roll_chance_i(chance))
        {
            ctx.CastTriggered(ctx.target, FUROR_RAGE);
        }
    }
}

void Druid::FurorLeft(AuraRemoveContext& ctx, ShapeshiftForm form)
{
    if (form == FORM_BEAR)
    {
        ctx.target.SetPower(POWER_RAGE, 0);
    }
}

uint32 Druid::RegisterFuror(SpellHandlerRegistry& /*registry*/)
{
    return 0;
}
