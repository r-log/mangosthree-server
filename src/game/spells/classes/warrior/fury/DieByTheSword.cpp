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

#include "spells/classes/warrior/fury/DieByTheSword.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const DIE_BY_THE_SWORD_RANKS[] = { Warrior::DIE_BY_THE_SWORD_RANK_1, Warrior::DIE_BY_THE_SWORD_RANK_2 };

    /// 81913, 81914, the check-proc row: a hit he takes that carries damage and leaves him at 20 percent of his maximum
    /// health or less goes on to the engine's own test (the world's row decides the school and the 120 s cooldown, and
    /// holds no chance of its own: the chance is the spell's own 100), while he holds neither buff; every other event
    /// is refused. The proc is made before the hit's damage is dealt, so his health is still the one the hit finds.
    SpellHandlerOutcome<bool> DieByTheSwordCheckProc(CheckProcContext& ctx)
    {
        bool const buffed = ctx.owner.Auras().HasAura(Warrior::DIE_BY_THE_SWORD_BUFF_RANK_1) ||
                            ctx.owner.Auras().HasAura(Warrior::DIE_BY_THE_SWORD_BUFF_RANK_2);
        bool const taken = (ctx.procFlag & Warrior::DIE_BY_THE_SWORD_TAKEN_HITS) != 0;
        if (!buffed && taken && ctx.damage &&
            Warrior::BroughtToTwentyPercent(ctx.owner.GetHealth(), ctx.owner.GetMaxHealth(), ctx.damage))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Warrior::RegisterDieByTheSword(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, DIE_BY_THE_SWORD_RANKS, &DieByTheSwordCheckProc);
}

bool Warrior::BroughtToTwentyPercent(uint32 health, uint32 maxHealth, uint32 damage)
{
    return int64(health) - int64(damage) <= int64(maxHealth) * DIE_BY_THE_SWORD_PERCENT / 100;
}
