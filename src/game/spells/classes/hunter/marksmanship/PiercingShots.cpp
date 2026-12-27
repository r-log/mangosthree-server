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
 * @file PiercingShots.cpp
 * @brief Piercing Shots: critical Aimed, Steady and Chimera Shots cause a bleed (63468) of a share of the whole hit.
 */

#include "spells/classes/hunter/marksmanship/PiercingShots.h"
#include "spells/classes/hunter/Hunter.h"
#include "combat/SpellBonus.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const PIERCING_SHOTS[] = { 53234, 53237, 53238 };
    uint32 const PIERCING_SHOTS_BLEED = 63468;
    uint32 const AIMED_SHOT = 19434;
    uint32 const AIMED_SHOT_FIRE = 82928;
    uint32 const STEADY_SHOT = 56641;
    uint32 const CHIMERA_SHOT = 53209;

    /// The ticks of the bleed: its duration over its effect's period; 0 when the spell store has no 63468 or its effect
    /// no period.
    uint32 BleedTicks()
    {
        SpellEntry const* bleed = sSpellStore.LookupEntry(PIERCING_SHOTS_BLEED);
        SpellEffectEntry const* effect = bleed ? bleed->GetSpellEffect(EFFECT_INDEX_0) : NULL;
        int32 const duration = bleed ? GetSpellDuration(bleed) : 0;
        if (!effect || !effect->EffectAuraPeriod || duration <= 0)
        {
            return 0;
        }
        return uint32(duration) / effect->EffectAuraPeriod;
    }

    /// Only a critical of the named shots starts the bleed. A fully absorbed critical has no damage and counts too.
    SpellHandlerOutcome<bool> PiercingShotsAsk(CheckProcContext& ctx)
    {
        uint32 const shot = ctx.procSpell ? ctx.procSpell->ID : 0;
        return SpellHandlerOutcome<bool>::Return(
            (ctx.procEx & PROC_EX_CRITICAL_HIT) &&
            (shot == AIMED_SHOT || shot == AIMED_SHOT_FIRE || shot == STEADY_SHOT || shot == CHIMERA_SHOT));
    }

    /// The talent's percent of the hit as the bleed. A share below one point a tick banks nothing.
    SpellHandlerOutcome<SpellAuraProcResult> PiercingShotsProc(OnProcContext& ctx)
    {
        int32 const tick = Hunter::PiercingShotsTick(ctx.damage, ctx.absorbed, ctx.triggerAmount, BleedTicks());
        if (!ctx.victim || !ctx.victim->IsAlive() || tick < 1)
        {
            return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { tick, 0, 0 };
        ctx.CastTriggered(*ctx.victim, PIERCING_SHOTS_BLEED, basePoints);
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }

    /// The bleed's tick takes the target's bleed bonus. It takes no other damage-taken percent: the hit it is a share
    /// of already did (Spells::ShareTakesNoTakenStep).
    SpellHandlerOutcome<void> PiercingShotsTaken(PeriodicTickContext& ctx)
    {
        float const bonus = ctx.target.Auras().GetTotalAuraMultiplierByMiscValueForMask(
            SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT, 1u << (MECHANIC_BLEED - 1));
        ctx.amount = uint32(ctx.amount * bonus);
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Hunter::PiercingShotsTick(uint32 damage, uint32 absorbed, int32 percent, uint32 ticks)
{
    return percent > 0 ? Combat::DotShareTick(float(damage) + float(absorbed), uint32(percent), ticks) : 0;
}

uint32 Hunter::RegisterPiercingShots(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, PIERCING_SHOTS, &PiercingShotsAsk);
    rows += RegisterRanks<OnProcHook>(registry, PIERCING_SHOTS, &PiercingShotsProc);
    rows += RegisterScript<PeriodicTickHook>(registry, PIERCING_SHOTS_BLEED, &PiercingShotsTaken) ? 1 : 0;
    return rows;
}
