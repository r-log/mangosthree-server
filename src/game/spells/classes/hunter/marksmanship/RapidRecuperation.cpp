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
 * @file RapidRecuperation.cpp
 * @brief Rapid Recuperation: focus over time under Rapid Fire, and focus at once with each Rapid Killing.
 */

#include "spells/classes/hunter/marksmanship/RapidRecuperation.h"
#include "spells/classes/hunter/Hunter.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const RAPID_RECUPERATION[] = { 53228, 53232 };
    uint32 const RAPID_KILLING_BUFF[] = { 35098, 35099 };
    uint32 const RAPID_FIRE = 3045;
    uint32 const RAPID_RECUPERATION_FOCUS = 58883;

    /// Of the casts only Rapid Fire procs the talent; its first effect's own trigger is cast.
    SpellHandlerOutcome<bool> RapidFireOnly(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell && ctx.procSpell->ID == RAPID_FIRE);
    }

    /// Rapid Killing's buff gives the focus the talent's second effect holds; not again when a saved buff is loaded.
    SpellHandlerOutcome<void> RapidKillingFocus(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading())
        {
            int32 const focus = Hunter::HeldRankAmount(ctx.target, { 53232, 53228 }, EFFECT_INDEX_1);
            if (focus > 0)
            {
                int32 const basePoints[MAX_EFFECT_INDEX] = { focus, 0, 0 };
                ctx.CastTriggered(ctx.target, RAPID_RECUPERATION_FOCUS, basePoints);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::RegisterRapidRecuperation(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, RAPID_RECUPERATION, &RapidFireOnly);
    rows += RegisterRanks<AuraApplyHook>(registry, RAPID_KILLING_BUFF, &RapidKillingFocus);
    return rows;
}
