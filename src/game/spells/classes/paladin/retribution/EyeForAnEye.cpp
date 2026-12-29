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

#include "spells/classes/paladin/retribution/EyeForAnEye.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <cstdint>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Eye for an Eye, ranks 1 and 2: the first effect holds the percent of the damage taken (30).
    uint32 const EYE_FOR_AN_EYE_RANKS[] = { 9799, 25988 };

    /// The hit Eye for an Eye casts at the attacker: Holy damage of the base points the row gives it.
    uint32 const EYE_FOR_AN_EYE_HIT = 25997;

    /// 9799, 25988 effect 0: casts 25997 at the attacker (the other unit of the event, whose own hit this is) for the
    /// aura's percent of the damage taken, at most half the paladin's maximum health. No attacker, a hit of a point or
    /// less than a point (a base point of 0 would keep the spell's own value) and an attacker that is dead (the cast
    /// refuses it) fail the proc; so does every other effect of the aura.
    ProcOutcome EyeForAnEyeProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] =
        {
            Paladin::EyeForAnEyeDamage(ctx.damage, ctx.triggerAmount, ctx.caster.GetMaxHealth()), 0, 0
        };
        if (basePoints[0] <= 0 || !ctx.CastTriggered(*ctx.victim, EYE_FOR_AN_EYE_HIT, basePoints))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// 9799, 25988: "all magical attacks against you". The proc mask of a hit by a spell of no damage class is the
    /// harmful magic one too, so the class of the hit's spell is asked here.
    SpellHandlerOutcome<bool> EyeForAnEyeCheckProc(CheckProcContext& ctx)
    {
        if (ctx.procSpell && ctx.procSpell->GetDmgClass() != SPELL_DAMAGE_CLASS_MAGIC)
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

uint32 Paladin::RegisterEyeForAnEye(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, EYE_FOR_AN_EYE_RANKS, &EyeForAnEyeProc) +
           RegisterRanks<CheckProcHook>(registry, EYE_FOR_AN_EYE_RANKS, &EyeForAnEyeCheckProc);
}

int32 Paladin::EyeForAnEyeDamage(uint32 damage, int32 percent, uint32 maxHealth)
{
    if (damage == 0 || percent <= 0)
    {
        return 0;
    }
    int64_t const share = int64_t(damage) * int64_t(percent) / 100;
    int64_t const cap = int64_t(maxHealth / 2);
    return int32(std::min(std::min(share, cap), int64_t(INT32_MAX)));
}
