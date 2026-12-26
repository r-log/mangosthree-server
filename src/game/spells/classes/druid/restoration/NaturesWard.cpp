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

#include "spells/classes/druid/restoration/NaturesWard.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const NATURES_WARD_RANKS[] = { 33881, 33882 };
    uint32 const REJUVENATION = 774;

    /// The client's proc (any damage taken starts it) never runs.
    SpellHandlerOutcome<bool> NoOwnProc(CheckProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<bool>::Return(false);
    }

    /// Runs before the health falls, on what the absorbs left. The health share is the second effect of rank 1; the
    /// text of both ranks names it and rank 2 has none. 45281 is not cast: it would make his next own Rejuvenation free.
    /// The Rejuvenation is cast at once, so its instant part comes before the blow or tick takes the health.
    SpellHandlerOutcome<void> WardTaken(DamageTakenContext& ctx)
    {
        Unit& druid = ctx.victim;
        SpellEntry const* const first = sSpellStore.LookupEntry(NATURES_WARD_RANKS[0]);
        if (!first || &ctx.attacker == &druid ||
            !Druid::WardCalls(druid.GetHealth(), druid.GetMaxHealth(), ctx.damage,
                              first->CalculateSimpleValue(EFFECT_INDEX_1)) ||
            druid.Auras().GetSpellAuraHolder(REJUVENATION, druid.GetObjectGuid()))
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        if (Combat::ProcChanceLands(druid.GetObjectGuid(), ctx.spell.ID, float(ctx.aura.Amount(EFFECT_INDEX_0))))
        {
            ctx.CastTriggeredFrom(druid, druid, REJUVENATION);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Druid::WardCalls(uint32 health, uint32 maxHealth, uint32 damage, int32 percent)
{
    return percent > 0 && damage < health && uint64(health - damage) * 100 <= uint64(maxHealth) * uint32(percent);
}

uint32 Druid::RegisterNaturesWard(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, NATURES_WARD_RANKS, &NoOwnProc);
    rows += RegisterRanks<DamageTakenHook>(registry, NATURES_WARD_RANKS, &WardTaken);
    return rows;
}
