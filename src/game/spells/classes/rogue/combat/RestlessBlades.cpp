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

#include "spells/classes/rogue/combat/RestlessBlades.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const RESTLESS_BLADES_RANKS[] = { 79095, 79096 };
    uint32 const EVISCERATE = 2098;
    uint32 const DEADLY_THROW = 26679;
    uint32 const ENVENOM = 32645;
    /// Adrenaline Rush, Killing Spree, Redirect and Sprint.
    uint32 const SHORTENED[] = { 13750, 51690, 73981, 2983 };

    /// Rupture's ticks carry the periodic flags, which the talent's proc flags lack, so only its application comes
    /// here.
    SpellHandlerOutcome<bool> RestlessCheck(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell && Rogue::IsDamagingFinisher(ctx.procSpell->ID));
    }

    /// The talent's amount is the milliseconds for each combo point; a finisher's points are still there at its hit.
    ProcOutcome RestlessProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        uint32 const cut = Rogue::RestlessCut(ctx.triggerAmount, Spells::ComboPointsOf(ctx.caster));
        for (uint32 spell : SHORTENED)
        {
            ctx.ShortenCooldown(spell, cut);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

bool Rogue::IsDamagingFinisher(uint32 spellId)
{
    return spellId == RUPTURE || spellId == EVISCERATE || spellId == DEADLY_THROW || spellId == ENVENOM;
}

uint32 Rogue::RestlessCut(int32 perPoint, uint32 points)
{
    return perPoint > 0 ? uint32(perPoint) * points : 0;
}

uint32 Rogue::RegisterRestlessBlades(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, RESTLESS_BLADES_RANKS, &RestlessCheck);
    rows += RegisterRanks<OnProcHook>(registry, RESTLESS_BLADES_RANKS, &RestlessProc);
    return rows;
}
