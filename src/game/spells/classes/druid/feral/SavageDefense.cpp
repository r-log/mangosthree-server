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

#include "spells/classes/druid/feral/SavageDefense.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    constexpr uint32 SAVAGE_DEFENSE = 62600;
    constexpr uint32 SAVAGE_DEFENSE_SHIELD = 62606;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The passive's first effect: the shield is its percent of his attack power. The world database's row holds the
    /// chance; the client data holds the passive in Bear Form only.
    ProcOutcome RaiseShield(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        int32 const absorb =
            int32(ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK) * float(ctx.triggerAmount) / 100.0f);
        if (SpellAuraHolder* held = ctx.caster.Auras().GetSpellAuraHolder(SAVAGE_DEFENSE_SHIELD))
        {
            if (!Druid::ReplacesShield(absorb, AuraHandle(*held).Amount(EFFECT_INDEX_0)))
            {
                return ProcOutcome::Return(SPELL_AURA_PROC_OK);
            }
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { absorb, 0, 0 };
        ctx.CastTriggeredFrom(ctx.caster, ctx.caster, SAVAGE_DEFENSE_SHIELD, basePoints);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Druid::RegisterSavageDefense(SpellHandlerRegistry& registry)
{
    uint32 const ids[] = { SAVAGE_DEFENSE };
    return RegisterRanks<OnProcHook>(registry, ids, &RaiseShield);
}

bool Druid::ReplacesShield(int32 newAbsorb, int32 restOfOld)
{
    return newAbsorb >= restOfOld;
}
