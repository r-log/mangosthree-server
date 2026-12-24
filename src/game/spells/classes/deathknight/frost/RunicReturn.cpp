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

#include "spells/classes/deathknight/frost/RunicReturn.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 61257: a snare or root that lands on the death knight casts Runic Return (61258) at him. The row answers every
    /// proc of the passive: FAILED for an event it does not take or a cast refused.
    ProcOutcome RunicReturnProc(OnProcContext& ctx)
    {
        uint32 const mechanics = ctx.procSpell ? GetAllSpellMechanicMask(ctx.procSpell) : 0;
        if (!DeathKnight::RunicReturnAnswers(ctx.procSpell != NULL, ctx.procEx, ctx.victim == &ctx.caster, mechanics) ||
            !ctx.CastTriggered(ctx.caster, DeathKnight::RUNIC_RETURN_POWER))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

bool DeathKnight::RunicReturnAnswers(bool bySpell, uint32 procEx, bool own, uint32 mechanicMask)
{
    return bySpell && (procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0 && !own &&
           (mechanicMask & IMMUNE_TO_ROOT_AND_SNARE_MASK) != 0;
}

uint32 DeathKnight::RegisterRunicReturn(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, RUNIC_RETURN_PASSIVE, &RunicReturnProc) ? 1 : 0;
}
