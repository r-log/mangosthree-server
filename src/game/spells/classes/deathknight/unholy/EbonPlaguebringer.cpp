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

#include "spells/classes/deathknight/unholy/EbonPlaguebringer.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const EBON_PLAGUEBRINGER_RANKS[] = { 51099, 51160 };
    uint32 const EBON_PLAGUE = 65142;
    /// Plague Strike, Icy Touch, Chains of Ice and Outbreak.
    uint32 const PLAGUE_BRINGERS[] = { 45462, 45477, 45524, 77575 };

    /// 51099, 51160: only the four abilities, landed.
    SpellHandlerOutcome<bool> EbonPlaguebringerCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(DeathKnight::PutsEbonPlague(
            ctx.procSpell ? ctx.procSpell->ID : 0, ctx.victim != NULL, ctx.procEx));
    }

    /// 51099, 51160: Ebon Plague on the target, the rank's number in its first effect. The talent's aura triggers the
    /// cast, so the plague starts no procs.
    SpellHandlerOutcome<SpellAuraProcResult> EbonPlaguebringerProc(OnProcContext& ctx)
    {
        int32 points[MAX_EFFECT_INDEX] = { ctx.triggerAmount, 0, 0 };
        bool const cast = ctx.victim && ctx.CastTriggered(*ctx.victim, EBON_PLAGUE, points);
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(cast ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }

    /// 65142: the second effect would trigger a spell that does not exist.
    SpellHandlerOutcome<void> EbonPlagueHit(PreHitContext& ctx)
    {
        ctx.SkipEffect(EFFECT_INDEX_1);
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool DeathKnight::PutsEbonPlague(uint32 procSpell, bool victim, uint32 procEx)
{
    if (!victim || !(procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)))
    {
        return false;
    }
    for (uint32 id : PLAGUE_BRINGERS)
    {
        if (procSpell == id)
        {
            return true;
        }
    }
    return false;
}

uint32 DeathKnight::RegisterEbonPlaguebringer(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, EBON_PLAGUEBRINGER_RANKS, &EbonPlaguebringerCheckProc);
    rows += RegisterRanks<OnProcHook>(registry, EBON_PLAGUEBRINGER_RANKS, &EbonPlaguebringerProc);
    rows += RegisterScript<PreHitHook>(registry, EBON_PLAGUE, &EbonPlagueHit) ? 1 : 0;
    return rows;
}
