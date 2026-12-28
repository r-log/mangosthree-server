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

#include "spells/classes/warlock/demonology/FelSynergy.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Fel Synergy's two ranks.
    uint32 const FEL_SYNERGY[] = { 47230, 47231 };

    /// Fel Synergy's heal: a heal of the caster's pet (the spell's target mode is the pet).
    uint32 const FEL_SYNERGY_HEAL = 54181;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 47230, 47231: the on-proc row of the talent's first effect: the warlock casts the heal (54181) at himself, triggered
    /// by the aura, with the share of the damage as its value (Warlock::FelSynergyHeal); the heal finds his pet by the
    /// spell's own target mode. FAILED for a warlock who has no pet, as the engine answered, and when the cast is not
    /// made; OK once it is.
    ProcOutcome FelSynergyProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        if (ctx.caster.GetPetGuid().IsEmpty())
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { Warlock::FelSynergyHeal(int32(ctx.damage), ctx.triggerAmount), 0, 0 };
        // a hit absorbed whole brings no damage, and a base point of 0 would keep the heal's own value
        if (basePoints[0] <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(ctx.CastTriggered(ctx.caster, FEL_SYNERGY_HEAL, basePoints) ? SPELL_AURA_PROC_OK
                                                                                                : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warlock::RegisterFelSynergy(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, FEL_SYNERGY, &FelSynergyProc);
}

int32 Warlock::FelSynergyHeal(int32 damage, int32 percent)
{
    return int32(int64(damage) * int64(percent) / 100);
}
