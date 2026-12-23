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

#include "spells/classes/warrior/protection/ImpendingVictory.h"
#include "spells/classes/warrior/protection/Devastate.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 80128, 80129: the ranks of Impending Victory.
    uint32 const IMPENDING_VICTORY_RANKS[] = { Warrior::IMPENDING_VICTORY_RANK_1, Warrior::IMPENDING_VICTORY_RANK_2 };

    /// 80128, 80129, the check of the proc: only an event of Devastate against a target at 20 percent of its health or
    /// less goes on to the engine's own tests (the proc flags); every other event is refused. The engine has drawn the
    /// rank's chance before this check runs, for a refused event too. The proc is made before the hit's damage is
    /// dealt, so the target's health is the one the hit finds.
    SpellHandlerOutcome<bool> ImpendingVictoryCheckProc(CheckProcContext& ctx)
    {
        bool const devastate = ctx.procSpell && ctx.procSpell->ID == Warrior::DEVASTATE;
        if (devastate && ctx.victim && Warrior::ImpendingVictoryOpens(ctx.victim->GetHealth(), ctx.victim->GetMaxHealth()))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Warrior::RegisterImpendingVictory(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, IMPENDING_VICTORY_RANKS, &ImpendingVictoryCheckProc);
}

bool Warrior::ImpendingVictoryOpens(uint32 health, uint32 maxHealth)
{
    return maxHealth > 0 && int64(health) * 100 <= int64(maxHealth) * IMPENDING_VICTORY_HEALTH_PERCENT;
}
