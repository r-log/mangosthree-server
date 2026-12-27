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
 * @file SteadyShot.cpp
 * @brief Steady Shot: its focus, and its count for Improved Steady Shot.
 */

#include "spells/classes/hunter/marksmanship/SteadyShot.h"
#include "spells/classes/hunter/marksmanship/ShotFocus.h"
#include "spells/classes/hunter/marksmanship/ImprovedSteadyShot.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"

#include <cmath>

namespace
{
    uint32 const STEADY_SHOT = 56641;
    uint32 const TERMINATION_1 = 83489;
    uint32 const TERMINATION_2 = 83490;

    /// The focus comes when the cast goes off, before the arrow lands (the retail 4.3.4 order), so a miss pays too.
    SpellHandlerOutcome<void> Launched(LaunchContext& ctx)
    {
        Hunter::CountSteadyShot(ctx);
        int32 const own = Hunter::ShotFocusOf(ctx.caster, Hunter::STEADY_SHOT_FOCUS, ctx.target);
        int32 const focus = Hunter::ShotFocusFor(ctx.caster, ctx.target, own);
        int32 basePoints[MAX_EFFECT_INDEX] = { focus, 0, 0 };
        ctx.CastTriggered(ctx.caster, Hunter::STEADY_SHOT_FOCUS, basePoints);
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Hunter::ShotFocus(int32 base, int32 termination, uint32 healthPercent, uint32 threshold)
{
    return healthPercent <= threshold ? base + termination : base;
}

int32 Hunter::ShotFocusOf(Unit const& hunter, uint32 energize, Unit const* target)
{
    SpellEntry const* spell = sSpellStore.LookupEntry(energize);
    if (!spell)
    {
        return 0;
    }
    int32 const base = spell->CalculateSimpleValue(EFFECT_INDEX_0);
    uint32 const held = HeldRank(hunter, { TERMINATION_2, TERMINATION_1 });
    SpellEntry const* talent = held ? sSpellStore.LookupEntry(held) : NULL;
    if (!talent || !target)
    {
        return base;
    }
    // The rank holds its focus in the first effect and the health percent in the second, which applies no aura.
    return ShotFocus(base, talent->CalculateSimpleValue(EFFECT_INDEX_0),
                     uint32(std::ceil(target->GetHealthPercent())),
                     uint32(talent->CalculateSimpleValue(EFFECT_INDEX_1)));
}

uint32 Hunter::RegisterSteadyShot(SpellHandlerRegistry& registry)
{
    return RegisterScript<LaunchHook>(registry, STEADY_SHOT, &Launched) ? 1 : 0;
}
