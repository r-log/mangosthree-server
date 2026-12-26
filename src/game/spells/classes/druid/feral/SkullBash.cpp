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

#include "spells/classes/druid/feral/SkullBash.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const SKULL_BASH_SPELLS[] = { 80964, 80965 };
    uint32 const SKULL_BASH_CHARGE = 93983;
    uint32 const SKULL_BASH_INTERRUPT = 93985;
    uint32 const BRUTAL_IMPACT_RANK_1 = 16940;
    uint32 const BRUTAL_IMPACT_RANK_2 = 16941;

    /// A root refuses the whole bash, as it refuses a charge, so nothing is spent and no cooldown starts: the client
    /// marks both bashes with AttributesEx7 0x40000, as it marks Charge, and since a hotfix of January 2011 a bash
    /// that does not land does not interrupt.
    SpellHandlerOutcome<SpellCastResult> SkullBashCheck(CheckCastContext& ctx)
    {
        if (ctx.caster.Blocked(Motion::ReasonRooted))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_ROOTED);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// The effect runs only for a bash that hit, so a dodged or missed one neither charges nor interrupts. The
    /// interrupt goes with the start of the charge, not with its arrival (the retail 4.3.4 sniff shows both casts in
    /// the same millisecond).
    SpellHandlerOutcome<void> SkullBashEffect(DummyEffectContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0 && ctx.target)
        {
            ctx.CastTriggered(*ctx.target, SKULL_BASH_CHARGE);
            ctx.CastTriggered(*ctx.target, SKULL_BASH_INTERRUPT);
            uint32 const cost = Druid::BrutalImpactCost(
                Druid::HeldRank(ctx.caster, { BRUTAL_IMPACT_RANK_2, BRUTAL_IMPACT_RANK_1 }));
            if (cost)
            {
                ctx.CastTriggered(*ctx.target, cost);
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Druid::RegisterSkullBash(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckCastHook>(registry, SKULL_BASH_SPELLS, &SkullBashCheck);
    rows += RegisterRanks<DummyEffectHook>(registry, SKULL_BASH_SPELLS, &SkullBashEffect);
    return rows;
}

uint32 Druid::BrutalImpactCost(uint32 rank)
{
    if (rank == BRUTAL_IMPACT_RANK_1)
    {
        return 82364;
    }
    return rank == BRUTAL_IMPACT_RANK_2 ? 82365 : 0;
}
