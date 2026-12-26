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
 * @file WildGrowth.cpp
 * @brief Wild Growth: whom it heals, and how its ticks fall.
 */

#include "spells/classes/druid/restoration/WildGrowth.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <algorithm>

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    uint32 const WILD_GROWTH = 48438;
    uint32 const TREE_OF_LIFE = 33891;
    uint32 const TIER_10_TWO = 70658;

    /// The targets Tree of Life adds: Wild Growth's text gives the number, no effect holds it.
    uint32 const TREE_EXTRA_TARGETS = 2;

    /// The most hurt group members near the cast's unit target, himself when it has none. Effect 2 holds their number,
    /// the glyph's modifier included.
    Outcome WildGrowthTargets(SelectTargetsContext& ctx)
    {
        Unit& center = ctx.castTarget ? *ctx.castTarget : ctx.caster;
        int32 const held = ctx.caster.Combat().CalculateSpellDamage(&center, &ctx.spell, EFFECT_INDEX_2);
        uint32 count = held > 0 ? uint32(held) : 0;
        if (ctx.caster.Auras().HasAura(TREE_OF_LIFE))
        {
            count += TREE_EXTRA_TARGETS;
        }
        ctx.GroupByHealthNear(center, count);
        return Outcome::Return();
    }

    /// Only the spell's own part of a tick falls, spell power's share is flat: the part is what is left of the aura's
    /// amount without that share, kept on the aura for its ticks. A loaded aura keeps none and ticks flat.
    Outcome KeepBasePart(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading() && ctx.caster && ctx.aura.HasEffect(EFFECT_INDEX_0))
        {
            int32 const power = ctx.caster->Combat().SpellHealingBonusDone(&ctx.target, &ctx.spell, 0, DOT);
            ctx.aura.ScriptWord(EFFECT_INDEX_0) = std::max(ctx.aura.Amount(EFFECT_INDEX_0) - power, 0);
        }
        return Outcome::Continue();
    }

    Outcome FallingTick(PeriodicTickContext& ctx)
    {
        int32 const period = ctx.aura.Period(EFFECT_INDEX_0);
        if (ctx.effIndex == EFFECT_INDEX_0 && period > 0)
        {
            int32 const slower = ctx.caster
                ? Druid::HeldRankAmount(*ctx.caster, { TIER_10_TWO }, EFFECT_INDEX_0) : 0;
            int32 const offset = Druid::WildGrowthOffset(ctx.aura.ScriptWord(EFFECT_INDEX_0),
                                                         Druid::WildGrowthTicks(ctx.aura.MaxDuration(), period),
                                                         ctx.aura.Ticks(EFFECT_INDEX_0), slower);
            ctx.amount = uint32(std::max(int32(ctx.amount) + offset, 0));
        }
        return Outcome::Continue();
    }
}

uint32 Druid::RegisterWildGrowth(SpellHandlerRegistry& registry)
{
    registry.Register<SelectTargetsHook>(WILD_GROWTH, &WildGrowthTargets);
    registry.Register<AuraApplyHook>(WILD_GROWTH, &KeepBasePart);
    registry.Register<PeriodicTickHook>(WILD_GROWTH, &FallingTick);
    return 3;
}

uint32 Druid::WildGrowthTicks(int32 duration, int32 period)
{
    return duration > 0 && period > 0 ? uint32((int64(duration) + period - 1) / period) : 0;
}

int32 Druid::WildGrowthOffset(int32 basePart, uint32 ticks, uint32 tick, int32 slowerPercent)
{
    if (ticks < 2 || !tick)
    {
        return 0;
    }
    int64 const steps = int64(ticks) - 1;
    int64 const taken = int64(std::min(tick, ticks)) - 1;
    // basePart x (0.4 - 0.8 x (100 - slowerPercent) / 100 x taken / steps), in five-hundredths
    int64 const parts = 200 * steps - 4 * (100 - int64(slowerPercent)) * taken;
    return int32(int64(basePart) * parts / (500 * steps));
}
