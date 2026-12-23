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

#include "spells/classes/warlock/destruction/NetherProtection.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Nether Protection's two ranks: the first effect holds the percent of the damage the buff takes off.
    uint32 const NETHER_PROTECTION[] = { 30299, 30301 };

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 30299, 30301: the check-proc row: only a hit that the warlock's absorbs took part of (CheckProcContext::absorbed:
    /// the part of the hit the owner's absorbs took, a Shadow Ward's, a Nether Ward's, a Power Word: Shield's or any other)
    /// reaches the talent's effects; every other event is refused for the whole holder. Continue otherwise, so that the
    /// engine's own rules (the row's hit kinds, its chance) decide the rest.
    SpellHandlerOutcome<bool> NetherProtectionCheck(CheckProcContext& ctx)
    {
        return Warlock::NetherProtectionTakes(ctx.absorbed) ? SpellHandlerOutcome<bool>::Continue()
                                                            : SpellHandlerOutcome<bool>::Return(false);
    }

    /// 30299, 30301: the on-proc row of the talent's first effect: the warlock casts the buff of the first school of the
    /// hit's spell at himself, triggered by the aura, with the talent's amount as a damage reduction (-15 or -30 percent
    /// for 12 seconds). CANT_TRIGGER for an effect but the first, for an event with no spell and for a spell of physical
    /// first school (a melee hit and its like give no buff); OK once the buff is cast, FAILED when the cast was not made.
    ProcOutcome NetherProtectionProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.procSpell)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        uint32 const buff = Warlock::NetherProtectionBuff(ctx.procSpell->SchoolMask);
        if (!buff)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { -ctx.triggerAmount, 0, 0 };
        return ProcOutcome::Return(ctx.CastTriggered(ctx.caster, buff, basePoints) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warlock::RegisterNetherProtection(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, NETHER_PROTECTION, &NetherProtectionCheck) +
           RegisterRanks<OnProcHook>(registry, NETHER_PROTECTION, &NetherProtectionProc);
}

uint32 Warlock::NetherProtectionBuff(uint32 schoolMask)
{
    switch (GetFirstSchoolInMask(SpellSchoolMask(schoolMask)))
    {
        case SPELL_SCHOOL_HOLY:     return 54370;
        case SPELL_SCHOOL_FIRE:     return 54371;
        case SPELL_SCHOOL_FROST:    return 54372;
        case SPELL_SCHOOL_ARCANE:   return 54373;
        case SPELL_SCHOOL_SHADOW:   return 54374;
        case SPELL_SCHOOL_NATURE:   return 54375;
        case SPELL_SCHOOL_NORMAL:
        default:                    return 0;
    }
}

bool Warlock::NetherProtectionTakes(uint32 absorbed)
{
    return absorbed > 0;
}
