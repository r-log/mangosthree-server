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

#include "spells/classes/paladin/holy/HolyJudgement.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Enlightened Judgements' two ranks (heal 87188, 87189) and Judgements of the Pure's three (haste 53655, 53656,
    /// 53657).
    uint32 const JUDGEMENT_TALENT_RANKS[] = { 53556, 53557, 53671, 53673, 54151 };

    /// Judgement.
    uint32 const JUDGEMENT = 20271;

    /// The five ranks, the check: the Judgement's own hit, once, and nothing else.
    SpellHandlerOutcome<bool> JudgementCheckProc(CheckProcContext& ctx)
    {
        bool const hit = (ctx.procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0;
        uint32 const spellId = ctx.procSpell ? ctx.procSpell->ID : 0;
        return SpellHandlerOutcome<bool>::Return(Paladin::JudgementLanded(spellId, hit));
    }
}

bool Paladin::JudgementLanded(uint32 procSpell, bool hit)
{
    return hit && procSpell == JUDGEMENT;
}

uint32 Paladin::RegisterHolyJudgement(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, JUDGEMENT_TALENT_RANKS, &JudgementCheckProc);
}
