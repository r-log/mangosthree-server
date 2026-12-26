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
 * @file LunarShower.cpp
 * @brief The stacks and the Eclipse energy of Lunar Shower.
 */

#include "spells/classes/druid/balance/LunarShower.h"
#include "spells/classes/druid/balance/Eclipse.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const MOONFIRE = 8921;
    uint32 const SUNFIRE = 93402;
    uint32 const TALENT_RANKS[] = { 33603, 33604, 33605 };
    uint32 const STACKS[] = { 81006, 81191, 81192 };    ///< the buff of each rank
    uint32 const NUKE_ENERGY = 89265;

    /// The talent's own class mask names Starfire: the script names the spells instead.
    SpellHandlerOutcome<bool> ByMoonfireOrSunfire(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell && Druid::FeedsLunarShower(ctx.procSpell->ID));
    }

    /// The energy goes at the cast, before the hit (the retail 4.3.4 order), so a miss gives it too. A stack held now
    /// is from an earlier cast. The amount is in the first rank alone, and every rank's text names it.
    SpellHandlerOutcome<void> Launched(LaunchContext& ctx)
    {
        Unit& druid = ctx.caster;
        SpellEntry const* talent = sSpellStore.LookupEntry(TALENT_RANKS[0]);
        bool stacked = false;
        for (uint32 stack : STACKS)
        {
            stacked = stacked || druid.Auras().HasAura(stack);
        }
        if (talent && stacked && Druid::HasEclipseBar(druid))
        {
            int32 const energy = druid.Combat().CalculateSpellDamage(&druid, talent, EFFECT_INDEX_2);
            int32 basePoints[MAX_EFFECT_INDEX] = { energy * Druid::EclipseWayOf(druid), 0, 0 };
            ctx.CastTriggered(druid, NUKE_ENERGY, basePoints);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Druid::FeedsLunarShower(uint32 spellId)
{
    return spellId == MOONFIRE || spellId == SUNFIRE;
}

uint32 Druid::RegisterLunarShower(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, TALENT_RANKS, &ByMoonfireOrSunfire);
    rows += RegisterScript<LaunchHook>(registry, MOONFIRE, &Launched) ? 1 : 0;
    rows += RegisterScript<LaunchHook>(registry, SUNFIRE, &Launched) ? 1 : 0;
    return rows;
}
