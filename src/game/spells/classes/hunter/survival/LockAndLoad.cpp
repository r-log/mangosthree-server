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

#include "spells/classes/hunter/survival/LockAndLoad.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const LOCK_AND_LOAD_RANKS[] = { 56342, 56343 };
    uint32 const TNT_RANKS[] = { 56333, 56336 };
    uint32 const FREEZING_TRAP_HIT = 3355;
    uint32 const MARKER = 67544;
    uint32 const LOCK_AND_LOAD = 56453;
    uint32 const EXPLOSIVE_SHOT = 53301;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// One proc of either talent, past its source's own test: the pause, the talent's roll, the buff.
    ProcOutcome Load(OnProcContext& ctx)
    {
        if (ctx.caster.Auras().HasAura(MARKER) ||
            !Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), ctx.spell.ID, float(ctx.triggerAmount)))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        // 56453 has a cooldown of 22 s in the client, and a triggered cast on cooldown is refused
        ctx.caster.Casting().RemoveSpellCooldown(LOCK_AND_LOAD, false);
        ctx.CastTriggeredFrom(ctx.caster, ctx.caster, MARKER);
        ctx.CastTriggeredFrom(ctx.caster, ctx.caster, LOCK_AND_LOAD);
        ctx.caster.Casting().RemoveSpellCooldown(EXPLOSIVE_SHOT, true);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// Effect 0 of the talent is the proc; the dummy of 56342's other effect is read by nothing.
    ProcOutcome LockAndLoadProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        if (!ctx.procSpell || !Hunter::TrapCaught(ctx.procSpell->ID == FREEZING_TRAP_HIT, ctx.procEx))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return Load(ctx);
    }

    /// The row of T.N.T. names the ticks, so each event that reaches it is one.
    ProcOutcome TntProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        return Load(ctx);
    }
}

bool Hunter::TrapCaught(bool freezingTrap, uint32 procEx)
{
    return !freezingTrap || (procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0;
}

uint32 Hunter::RegisterLockAndLoad(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<OnProcHook>(registry, LOCK_AND_LOAD_RANKS, &LockAndLoadProc);
    rows += RegisterRanks<OnProcHook>(registry, TNT_RANKS, &TntProc);
    return rows;
}
