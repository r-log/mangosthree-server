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
#include "spells/classes/warrior/arms/ArmsShared.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const MEAT_CLEAVER_RANKS[] = { Warrior::MEAT_CLEAVER_RANK_1, Warrior::MEAT_CLEAVER_RANK_2 };

    /// The script words of the aura's holder: the last proc spell and the server update it came in.
    SpellEffectIndex const LAST_SPELL_WORD = EFFECT_INDEX_0;
    SpellEffectIndex const LAST_UPDATE_WORD = EFFECT_INDEX_1;

    /// 12329, 12950, the proc of the first effect: the first hit of each spell in a server update goes on (the
    /// handler casts the buff, one stack), every other hit of that spell in the update fails. The hit's own spell is
    /// the key, not Whirlwind's (CastKeyOf): the off-hand hit is a pass of its own. A proc with no spell is not one
    /// of Cleave or Whirlwind, and fails.
    ProcOutcome MeatCleaverProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.procSpell ||
            !Warrior::FirstOfCast(ctx.aura.ScriptWord(LAST_SPELL_WORD), ctx.aura.ScriptWord(LAST_UPDATE_WORD), ctx.procSpell->ID,
                                  int32(GameTime::GetGameTimeMS())))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Continue();
    }
}

uint32 Warrior::RegisterMeatCleaver(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, MEAT_CLEAVER_RANKS, &MeatCleaverProc);
}
