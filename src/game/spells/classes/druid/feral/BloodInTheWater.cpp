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

#include "spells/classes/druid/feral/BloodInTheWater.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const RIP = 1079;
    uint32 const FEROCIOUS_BITE = 22568;
    /// The talent's ranks: effect 0 of each is the health the target may hold at most, in percent.
    uint32 const BLOOD_IN_THE_WATER_2 = 80319;
    uint32 const BLOOD_IN_THE_WATER_1 = 80318;
    /// Tier 13, two pieces: effect 1 holds the health limit that takes the talent's place.
    uint32 const SET_TIER_13_TWO = 105725;

    int32 HealthLimit(Unit& druid, uint32 rank)
    {
        SpellEntry const* set = sSpellStore.LookupEntry(SET_TIER_13_TWO);
        if (set && druid.Auras().HasAura(SET_TIER_13_TWO))
        {
            return druid.Combat().CalculateSpellDamage(&druid, set, EFFECT_INDEX_1);
        }
        return Druid::HeldRankAmount(druid, { rank }, EFFECT_INDEX_0);
    }

    /// Before the bite's damage, so the health is that which the bite found; a bite that is avoided hits no unit and
    /// never comes here. The druid's own Rip gets its whole duration again: its tick amount and the tick that is due
    /// stay, and Glyph of Bloodletting counts from nothing.
    SpellHandlerOutcome<void> RenewRip(PreHitContext& ctx)
    {
        uint32 const rank = Druid::HeldRank(ctx.caster, { BLOOD_IN_THE_WATER_2, BLOOD_IN_THE_WATER_1 });
        if (!rank || !Druid::RipRenewalReaches(ctx.target.GetHealth(), ctx.target.GetMaxHealth(),
                                               HealthLimit(ctx.caster, rank)))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellAuraHolder* rip = ctx.target.Auras().GetSpellAuraHolder(RIP, ctx.caster.GetObjectGuid());
        if (rip && Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), rank, float(Druid::RipRenewalChance(rank))))
        {
            // not AuraHandle::Refresh, which would reckon the tick anew
            AuraHandle held(*rip);
            held.RestartDuration();
            held.ScriptWord(EFFECT_INDEX_0) = 0;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Druid::RipRenewalChance(uint32 rank)
{
    return rank == BLOOD_IN_THE_WATER_2 ? 100 : rank == BLOOD_IN_THE_WATER_1 ? 50 : 0;
}

bool Druid::RipRenewalReaches(uint32 health, uint32 maxHealth, int32 percent)
{
    return maxHealth && uint64(health) * 100 <= uint64(maxHealth) * uint64(percent);
}

uint32 Druid::RegisterBloodInTheWater(SpellHandlerRegistry& registry)
{
    return RegisterScript<PreHitHook>(registry, FEROCIOUS_BITE, &RenewRip) ? 1 : 0;
}
