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

#include "spells/classes/warlock/affliction/Nightfall.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Nightfall's two ranks and Glyph of Corruption.
    uint32 const NIGHTFALL[] = { 18094, 18095, 56218 };

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 18094, 18095, 56218: the on-proc row of the aura's effect: the warlock casts Shadow Trance at himself, triggered by
    /// the aura. OK once it is cast.
    ProcOutcome NightfallProc(OnProcContext& ctx)
    {
        uint32 const trance = Warlock::NightfallTrance(ctx.spell.ID);
        if (ctx.effIndex != EFFECT_INDEX_0 || !trance)
        {
            return ProcOutcome::Continue();
        }
        return ProcOutcome::Return(ctx.CastTriggered(ctx.caster, trance) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warlock::RegisterNightfall(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, NIGHTFALL, &NightfallProc);
}

uint32 Warlock::NightfallTrance(uint32 auraSpellId)
{
    switch (auraSpellId)
    {
        case 18094:
        case 18095:
        case 56218:
            return 17941;
        default:
            return 0;
    }
}
