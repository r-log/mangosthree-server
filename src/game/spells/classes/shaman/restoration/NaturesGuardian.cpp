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

#include "spells/classes/shaman/restoration/NaturesGuardian.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "combat/ThreatManager.h"
#include "entities/unit/UnitCombat.h"

#include <cstdint>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Nature's Guardian, ranks 1 to 3: effect 0 holds the percent and procs, effect 1 holds the threshold.
    uint32 const NATURES_GUARDIAN_RANKS[] = { 30881, 30883, 30884 };
    /// The spell the proc casts at the shaman: his maximum health up for 10 seconds.
    uint32 const NATURES_GUARDIAN_HEALTH = 31616;
    /// The share of his threat on the attacker the proc takes away, in percent: the user's ruling of 2026-12-04, from
    /// the talent's "reduced" and the published "roughly 10%".
    int32 const THREAT_CUT_PERCENT = 10;

    /// 30881, 30883, 30884 effect 0: a hit that leaves the shaman under the threshold, once the 30 second cooldown (kept
    /// on 31616) is ready, cuts the attacker's threat on him and casts 31616 at him with the rank's share of his maximum
    /// health. A hit inside the cooldown cuts nothing: the talent's cooldown closes its whole text. Anything else is a
    /// failed proc.
    ProcOutcome NaturesGuardianProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        int32 const threshold = ctx.spell.CalculateSimpleValue(EFFECT_INDEX_1);
        if (!Shaman::NaturesGuardianFires(ctx.caster.GetHealth(), ctx.damage, ctx.caster.GetMaxHealth(), threshold))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (ctx.OnCooldown(NATURES_GUARDIAN_HEALTH))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (ctx.victim && ctx.victim->IsAlive())
        {
            ctx.victim->Combat().GetThreatManager().modifyThreatPercent(&ctx.caster, -THREAT_CUT_PERCENT);
        }
        int32 const points[MAX_EFFECT_INDEX] =
            { Shaman::NaturesGuardianHealth(ctx.triggerAmount, ctx.caster.GetMaxHealth()), 0, 0 };
        bool const cast = ctx.CastTriggered(ctx.caster, NATURES_GUARDIAN_HEALTH, points);
        return ProcOutcome::Return(cast ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Shaman::RegisterNaturesGuardian(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, NATURES_GUARDIAN_RANKS, &NaturesGuardianProc);
}

bool Shaman::NaturesGuardianFires(uint32 health, uint32 damage, uint32 maxHealth, int32 threshold)
{
    if (!maxHealth)
    {
        return false;
    }
    return int64_t(health) - int64_t(damage) < int64_t(maxHealth) * threshold / 100;
}

int32 Shaman::NaturesGuardianHealth(int32 rankPercent, uint32 maxHealth)
{
    if (rankPercent <= 0)
    {
        return 0;
    }
    int64_t const amount = int64_t(maxHealth) * rankPercent / 100;
    return amount > INT32_MAX ? INT32_MAX : int32(amount);
}
