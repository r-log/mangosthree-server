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

#include "spells/classes/warrior/arms/Retaliation.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 20230 (Retaliation), the proc of its one effect: an attacker behind the warrior is not answered and the proc
    /// fails, so the aura keeps its charge; an attacker in front is answered with 20240, triggered by the aura.
    ProcOutcome RetaliationProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        Unit* const attacker = ctx.victim;
        if (!attacker || !ctx.caster.Where().HasInArc(attacker->Where(), M_PI_F))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(ctx.CastTriggered(*attacker, Warrior::RETALIATION_STRIKE)
                                       ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }

    /// 20230 (Retaliation), after the cast: Disciplines Excluded on the warrior, triggered.
    SpellHandlerOutcome<void> RetaliationAfterCast(AfterCastContext& ctx)
    {
        ctx.CastTriggered(ctx.caster, Warrior::DISCIPLINES_EXCLUDED);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterRetaliation(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<OnProcHook>(registry, RETALIATION, &RetaliationProc) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, RETALIATION, &RetaliationAfterCast) ? 1 : 0;
    return rows;
}
