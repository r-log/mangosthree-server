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

#include "spells/classes/deathknight/blood/BloodCakedBlade.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const BLOOD_CAKED_BLADE_RANKS[] = { 49219, 49627, 49628 };
    uint32 const BLOOD_CAKED_STRIKE = 50463;
    uint32 const BLOOD_CAKED_STRIKE_OFF_HAND = 61895;

    /// A landed white swing casts the strike of its hand at the unit it hit. The cast is triggered by the aura, so it
    /// starts no proc itself (assumed).
    ProcOutcome BloodCakedBladeProc(OnProcContext& ctx)
    {
        if (ctx.procSpell || !ctx.victim ||
            !DeathKnight::LandedMeleeAttack(ctx.procFlag, ctx.procEx, false, ctx.damage, ctx.absorbed))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        bool const offHand = (ctx.procFlag & PROC_FLAG_SUCCESSFUL_OFFHAND_HIT) != 0;
        if (!ctx.CastTriggered(*ctx.victim, offHand ? BLOOD_CAKED_STRIKE_OFF_HAND : BLOOD_CAKED_STRIKE))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 DeathKnight::RegisterBloodCakedBlade(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, BLOOD_CAKED_BLADE_RANKS, &BloodCakedBladeProc);
}
