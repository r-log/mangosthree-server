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

#include "spells/classes/warrior/arms/TasteForBlood.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 56636, 56637, 56638: the ranks of Taste for Blood.
    uint32 const TASTE_FOR_BLOOD_RANKS[] = { 56636, 56637, 56638 };

    /// The first effect: a tick that dealt nothing fails; every other proc goes on to the aura's own trigger spell.
    ProcOutcome TasteForBloodProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        return Warrior::TasteForBloodOpens(ctx.damage) ? ProcOutcome::Continue()
                                                       : ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warrior::RegisterTasteForBlood(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, TASTE_FOR_BLOOD_RANKS, &TasteForBloodProc);
}

bool Warrior::TasteForBloodOpens(uint32 damage)
{
    return damage != 0;
}
