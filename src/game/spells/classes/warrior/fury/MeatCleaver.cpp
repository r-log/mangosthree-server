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

#include "spells/classes/warrior/fury/MeatCleaver.h"
#include "Time/GameTime.h"
#include "data/dbc/DBCStructure.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const MEAT_CLEAVER_RANKS[] = { Warrior::MEAT_CLEAVER_RANK_1, Warrior::MEAT_CLEAVER_RANK_2 };

    /// The script words of the aura's holder: the passes counted in the server update, and that update.
    SpellEffectIndex const SEEN_PASSES_WORD = EFFECT_INDEX_0;
    SpellEffectIndex const LAST_UPDATE_WORD = EFFECT_INDEX_1;

    /// 12329, 12950, the proc of the first effect: the first hit of each pass in a server update goes on (the handler
    /// casts the buff, one stack), every other hit of that pass in the update fails, whatever order the hits of the
    /// two hands come in. The off-hand hit (44949) is a pass of its own. A proc with no spell is not one of Cleave or
    /// Whirlwind, and fails.
    ProcOutcome MeatCleaverProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.procSpell ||
            !Warrior::MeatCleaverFirstOfPass(ctx.aura.ScriptWord(SEEN_PASSES_WORD), ctx.aura.ScriptWord(LAST_UPDATE_WORD),
                                             ctx.procSpell->ID, int32(GameTime::GetGameTimeMS())))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Continue();
    }
}

bool Warrior::MeatCleaverFirstOfPass(int32& seenPasses, int32& lastUpdate, uint32 spellId, int32 update)
{
    int32 const pass = spellId == 845 ? 0x1 : spellId == 1680 ? 0x2 : spellId == 44949 ? 0x4 : 0x8;
    if (lastUpdate != update)
    {
        seenPasses = 0;
        lastUpdate = update;
    }
    if (seenPasses & pass)
    {
        return false;
    }
    seenPasses |= pass;
    return true;
}

uint32 Warrior::RegisterMeatCleaver(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, MEAT_CLEAVER_RANKS, &MeatCleaverProc);
}
