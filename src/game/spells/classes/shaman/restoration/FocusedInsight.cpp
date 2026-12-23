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

#include "spells/classes/shaman/restoration/FocusedInsight.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <cstdint>

namespace
{
    /// The three shocks: Earth Shock, Flame Shock, Frost Shock.
    uint32 const SHOCKS[] = { 8042, 8050, 8056 };
    /// Focused Insight's ranks, the best first: effect 0 holds the cost percent, effect 1 the healing percent.
    uint32 const RANKS_BEST_FIRST[] = { 77796, 77795, 77794 };
    /// The buff the shock leaves on the shaman: three effects that hold 0 in the client's data (the cost cut, the heal
    /// percent, Riptide's periodic percent), set by the cast.
    uint32 const FOCUSED_INSIGHT_BUFF = 77800;

    /// 8042, 8050, 8056: the shock has finished, hit or miss. A shaman who holds a rank leaves the buff on himself, its
    /// cost cut a rank percent of what the shock cost him and its healing percents the rank's.
    SpellHandlerOutcome<void> ShockCast(AfterCastContext& ctx)
    {
        // "After casting any Shock spell": a shock another spell casts (Lava Lash's Flame Shock spread) is no cast of his
        if (ctx.triggered)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        for (uint32 rankId : RANKS_BEST_FIRST)
        {
            if (!ctx.caster.Auras().GetSpellAuraHolder(rankId))
            {
                continue;
            }
            SpellEntry const* rank = sSpellStore.LookupEntry(rankId);
            if (!rank)
            {
                break;
            }
            int32 const cut = Shaman::FocusedInsightCut(ctx.PowerCost(), rank->CalculateSimpleValue(EFFECT_INDEX_0));
            int32 const percent = rank->CalculateSimpleValue(EFFECT_INDEX_1);
            int32 const points[MAX_EFFECT_INDEX] = { -cut, percent, percent };
            ctx.CastTriggered(ctx.caster, FOCUSED_INSIGHT_BUFF, points);
            break;
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 77800, at every proc event: the engine's cast-end rule spends the buff's charge at a spell its masks name, but it
    /// lets a spell with no class options through (a potion, an enchant proc, a trinket), so only the heals the buff's
    /// masks name reach the engine's check, and every other spell answers Return(false), never true.
    SpellHandlerOutcome<bool> BuffCheck(CheckProcContext& ctx)
    {
        if (ctx.procSpell && Shaman::FocusedInsightHeal(ctx.procSpell->ID))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Shaman::RegisterFocusedInsight(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<AfterCastHook>(registry, SHOCKS, &ShockCast);
    rows += RegisterScript<CheckProcHook>(registry, FOCUSED_INSIGHT_BUFF, &BuffCheck) ? 1 : 0;
    return rows;
}

bool Shaman::FocusedInsightHeal(uint32 spellId)
{
    switch (spellId)
    {
        case 331:       // Healing Wave
        case 8004:      // Healing Surge
        case 1064:      // Chain Heal
        case 61295:     // Riptide
        case 77472:     // Greater Healing Wave
        case 73920:     // Healing Rain's cast
            return true;
        default:
            return false;
    }
}

int32 Shaman::FocusedInsightCut(uint32 cost, int32 rankPercent)
{
    int64_t const cut = rankPercent > 0 ? int64_t(cost) * rankPercent / 100 : 0;
    return cut > INT32_MAX ? INT32_MAX : int32(cut);
}

int32 Shaman::FocusedInsightRainPercent(Unit const& caster)
{
    SpellAuraHolder* holder = caster.Auras().GetSpellAuraHolder(FOCUSED_INSIGHT_BUFF);
    return holder ? AuraHandle(*holder).Amount(EFFECT_INDEX_1) : 0;
}
