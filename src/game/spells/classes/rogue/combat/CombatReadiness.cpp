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

#include "spells/classes/rogue/combat/CombatReadiness.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const COMBAT_READINESS = 74001;
    uint32 const COMBAT_INSIGHT = 74002;

    /// A strike that reaches the state too late for its first stack ends it; the strikes after the first one are kept
    /// alive by Combat Insight's own time. One stack a second is the proc row's cooldown.
    SpellHandlerOutcome<SpellAuraProcResult> ReadinessProc(OnProcContext& ctx)
    {
        SpellEntry const* insight = sSpellStore.LookupEntry(COMBAT_INSIGHT);
        if (insight && Rogue::ReadinessRanOut(ctx.aura.MaxDuration(), ctx.aura.Duration(), GetSpellDuration(insight),
                                              ctx.caster.Auras().HasAura(COMBAT_INSIGHT)))
        {
            ctx.aura.Expire();
            return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_FAILED);
        }
        return SpellHandlerOutcome<SpellAuraProcResult>::Continue();
    }

    /// Combat Insight running out takes the state with it.
    SpellHandlerOutcome<void> InsightRanOut(AuraRemoveContext& ctx)
    {
        if (ctx.mode == AURA_REMOVE_BY_EXPIRE)
        {
            ctx.RemoveAura(ctx.target, COMBAT_READINESS);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Rogue::RegisterCombatReadiness(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<OnProcHook>(registry, COMBAT_READINESS, &ReadinessProc) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, COMBAT_INSIGHT, &InsightRanOut) ? 1 : 0;
    return rows;
}

bool Rogue::ReadinessRanOut(int32 maxDuration, int32 duration, int32 waitMs, bool holdsInsight)
{
    return !holdsInsight && maxDuration - duration >= waitMs;
}
