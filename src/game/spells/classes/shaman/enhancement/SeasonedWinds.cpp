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

#include "spells/classes/shaman/enhancement/SeasonedWinds.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Seasoned Winds, ranks 1 and 2 (the talent holds no amount: effect 0 is a dummy).
    uint32 const SEASONED_WINDS_RANK_ONE = 16086;
    uint32 const SEASONED_WINDS_RANK_TWO = 16544;
    /// Wind Shear: the interrupt the talent reads.
    uint32 const WIND_SHEAR = 57994;

    /// The five resistance spells, one for each magical school.
    uint32 const RESISTANCE_SPELLS[] = { 97618, 97619, 97620, 97621, 97622 };

    /// The effect 0 of each resistance spell: the amount is the talent's, by the shaman's level and rank.
    SpellHandlerOutcome<void> ResistanceAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        bool const rankTwo = ctx.caster && ctx.caster->Auras().HasAura(SEASONED_WINDS_RANK_TWO);
        bool const rankOne = ctx.caster && ctx.caster->Auras().HasAura(SEASONED_WINDS_RANK_ONE);
        ctx.amount = rankTwo || rankOne ? Shaman::SeasonedWindsAmount(ctx.caster->getLevel(), rankTwo) : 0;
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 57994: before the interrupt lands, the shaman who holds a rank casts the resistance of each school the hit's
    /// cast is about to interrupt at himself, one for each school bit.
    SpellHandlerOutcome<void> WindShearHit(PreHitContext& ctx)
    {
        if (!ctx.caster.Auras().HasAura(SEASONED_WINDS_RANK_ONE) && !ctx.caster.Auras().HasAura(SEASONED_WINDS_RANK_TWO))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const schools = ctx.InterruptibleSchools();
        for (uint32 bit = 1; bit != 0 && bit <= schools; bit <<= 1)
        {
            uint32 const spell = (schools & bit) ? Shaman::SeasonedWindsSpell(bit) : 0;
            if (spell)
            {
                ctx.CastTriggered(ctx.caster, spell);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterSeasonedWinds(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<PreHitHook>(registry, WIND_SHEAR, &WindShearHit) ? 1 : 0;
    for (uint32 spell : RESISTANCE_SPELLS)
    {
        rows += RegisterScript<AuraAmountHook>(registry, spell, &ResistanceAmount) ? 1 : 0;
    }
    return rows;
}

int32 Shaman::SeasonedWindsAmount(uint32 level, bool rankTwo)
{
    int32 const l = int32(level);
    int32 full = l;
    if (l > 80)
    {
        full = l + 5 * (l - 70) + 7 * (l - 80);
    }
    else if (l > 70)
    {
        full = l + 5 * (l - 70);
    }
    return rankTwo ? full : full / 2;
}

uint32 Shaman::SeasonedWindsSpell(uint32 school)
{
    for (uint32 id : RESISTANCE_SPELLS)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(id);
        if (spell && school && uint32(spell->GetEffectMiscValue(EFFECT_INDEX_0)) == school)
        {
            return id;
        }
    }
    return 0;
}
