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

#include "spells/classes/druid/restoration/Rejuvenation.h"
#include "spells/classes/druid/restoration/GiftOfTheEarthmother.h"
#include "spells/classes/druid/restoration/NaturesBounty.h"
#include "combat/ForcedProcRoll.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    uint32 const REJUVENATION = 774;
    uint32 const REGROWTH = 8936;

    /// The instant heal Gift of the Earthmother and tier 8 share.
    uint32 const INSTANT_HEAL = 64801;

    uint32 const TIER_8_FOUR_PIECES = 64760;
    uint32 const TIER_13_FOUR_PIECES = 105770;

    /// Tier 13, four pieces: on the chance the bonus's effect 0 holds, the aura gains the whole ticks of its periodic
    /// effect `eff` once more.
    void Timeslip(AuraApplyContext& ctx, Unit& druid, SpellEffectIndex eff)
    {
        SpellAuraHolder* bonus = druid.Auras().GetSpellAuraHolder(TIER_13_FOUR_PIECES);
        if (bonus && Combat::ProcChanceLands(druid.GetObjectGuid(), TIER_13_FOUR_PIECES,
                                             float(AuraHandle(*bonus).Amount(EFFECT_INDEX_0))))
        {
            ctx.aura.Lengthen(Druid::TimeslipExtra(ctx.aura.MaxDuration(), ctx.aura.Period(eff)));
        }
    }

    /// The instant heal of `amount`. The amount is a share of the ticks, which hold the caster's bonuses already.
    void HealAtOnce(AuraApplyContext& ctx, Unit& druid, int32 amount)
    {
        int32 const points[MAX_EFFECT_INDEX] = { amount, 0, 0 };
        ctx.CastTriggeredByAura(druid, ctx.target, INSTANT_HEAL, EFFECT_INDEX_0, points);
    }

    Outcome RejuvenationApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real || ctx.target.IsLoading() || !ctx.caster)
        {
            return Outcome::Continue();
        }
        Unit& druid = *ctx.caster;
        Timeslip(ctx, druid, EFFECT_INDEX_0);
        int32 const period = ctx.aura.Period(EFFECT_INDEX_0);
        if (period > 0)
        {
            uint32 const ticks = Druid::TicksIn(ctx.aura.MaxDuration(), period);
            int32 const tick = ctx.aura.Amount(EFFECT_INDEX_0);
            int32 const percent = Druid::EarthmotherPercent(druid, EFFECT_INDEX_1);
            if (percent > 0)
            {
                HealAtOnce(ctx, druid, Druid::InstantPart(tick, ticks, percent));
            }
            if (druid.Auras().HasAura(TIER_8_FOUR_PIECES))
            {
                HealAtOnce(ctx, druid, tick);
            }
        }
        Druid::CountRejuvenations(druid);
        return Outcome::Continue();
    }

    Outcome RegrowthApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading() && ctx.caster)
        {
            Timeslip(ctx, *ctx.caster, EFFECT_INDEX_1);
        }
        return Outcome::Continue();
    }
}

uint32 Druid::TicksIn(int32 duration, int32 period)
{
    return duration > 0 && period > 0 ? uint32((int64(duration) + period - 1) / period) : 0;
}

int32 Druid::TimeslipExtra(int32 duration, int32 period)
{
    return duration > 0 && period > 0 ? duration / period * period : 0;
}

int32 Druid::InstantPart(int32 tick, uint32 ticks, int32 percent)
{
    return int32(int64(tick) * ticks * percent / 100);
}

uint32 Druid::RegisterRejuvenation(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, REJUVENATION, &RejuvenationApplied) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, REGROWTH, &RegrowthApplied) ? 1 : 0;
    return rows;
}
