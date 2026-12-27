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

#include "spells/classes/hunter/survival/ThrillOfTheHunt.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const THRILL_RANKS[] = { 34497, 34498, 34499 };
    uint32 const FOCUS_BACK = 34720;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The end of a shot's cast is the one event a use: the row names the shots, the engine rolls the chance.
    ProcOutcome ThrillOfTheHuntProc(OnProcContext& ctx)
    {
        if (!ctx.procSpell || !(ctx.procEx & PROC_EX_CAST_END))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        // the shot's own base cost, not what he paid for it
        int32 const refund = Hunter::ThrillRefund(ctx.procSpell->GetManaCost(), ctx.triggerAmount);
        if (refund <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { refund, 0, 0 };
        ctx.CastTriggered(ctx.caster, FOCUS_BACK, basePoints);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

int32 Hunter::ThrillRefund(uint32 baseCost, int32 percent)
{
    return int32(baseCost) * percent / 100;
}

uint32 Hunter::RegisterThrillOfTheHunt(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, THRILL_RANKS, &ThrillOfTheHuntProc);
}
