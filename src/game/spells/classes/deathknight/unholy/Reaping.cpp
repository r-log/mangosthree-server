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

#include "spells/classes/deathknight/unholy/Reaping.h"
#include "spells/classes/deathknight/blood/DeathEater.h"
#include "data/dbc/DBCEnums.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/RuneService.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <iterator>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 56835: only a landed Blood Strike, Pestilence or Festering Strike. The answer is final: the passive has no world
    /// row.
    SpellHandlerOutcome<bool> ReapingCheckProc(CheckProcContext& ctx)
    {
        bool const landed = (ctx.procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0;
        bool const ours = ctx.procSpell &&
            std::find(std::begin(DeathKnight::REAPING_ABILITIES), std::end(DeathKnight::REAPING_ABILITIES),
                      ctx.procSpell->ID) != std::end(DeathKnight::REAPING_ABILITIES);
        return SpellHandlerOutcome<bool>::Return(landed && ours);
    }

    /// 56835: the ability paid before it hit, so its spent runes are known. A Pestilence that hits several targets
    /// converts at the first; the rest find nothing left to convert.
    ProcOutcome ReapingProc(OnProcContext& ctx)
    {
        uint32 const turned =
            Runes::ConvertSpent(ctx.caster, (1u << RUNE_BLOOD) | (1u << RUNE_UNHOLY) | (1u << RUNE_FROST));
        DeathKnight::GainedDeathRunes(ctx.caster, turned);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 DeathKnight::RegisterReaping(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, REAPING, &ReapingCheckProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, REAPING, &ReapingProc) ? 1 : 0;
    return rows;
}
