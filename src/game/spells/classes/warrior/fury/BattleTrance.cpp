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

#include "spells/classes/warrior/fury/BattleTrance.h"
#include "spells/classes/warrior/fury/Bloodsurge.h"
#include "spells/classes/warrior/fury/Slam.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// 12964, the check-proc row: Slam's four hits never spend the charge (they cost nothing; the cast that paid for
    /// Slam spent it at its own cast end), and Slam's cast does not while Bloodsurge's buff is on him (Bloodsurge made
    /// that Slam free; the check pass of a cast end runs before any charge of it drops, so the buff is still on him).
    /// Every other event goes on to the engine's own mask test, which this row only narrows.
    SpellHandlerOutcome<bool> BattleTranceCheckProc(CheckProcContext& ctx)
    {
        uint32 const spellId = ctx.procSpell ? ctx.procSpell->ID : 0;
        bool const freeByBloodsurge = spellId == Warrior::SLAM && ctx.owner.Auras().HasAura(Warrior::BLOODSURGE_BUFF);
        if (Warrior::BattleTranceSpendsFrom(spellId, freeByBloodsurge))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Warrior::RegisterBattleTrance(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, BATTLE_TRANCE_BUFF, &BattleTranceCheckProc) ? 1 : 0;
}

bool Warrior::BattleTranceSpendsFrom(uint32 spellId, bool freeByBloodsurge)
{
    if (spellId == SLAM_HIT || spellId == SLAM_HIT_BLOODSURGE || spellId == SLAM_OFF_HIT || spellId == SLAM_OFF_HIT_BLOODSURGE)
    {
        return false;
    }
    return !(spellId == SLAM && freeByBloodsurge);
}
