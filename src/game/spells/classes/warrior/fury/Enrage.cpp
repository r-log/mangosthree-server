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

#include "spells/classes/warrior/fury/Enrage.h"
#include "spells/classes/warrior/fury/DeathWish.h"
#include "spells/classes/warrior/fury/EnragedRegeneration.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const ENRAGE_RANKS[] = { Warrior::ENRAGE_RANK_1, Warrior::ENRAGE_RANK_2, Warrior::ENRAGE_RANK_3 };

    /// 12317, 13045, 13046, the check of the proc: refused while its owner holds Death Wish or Enraged Regeneration;
    /// every other event passes with Continue, so the engine's own mask and hit-kind tests still decide.
    SpellHandlerOutcome<bool> EnrageCheckProc(CheckProcContext& ctx)
    {
        if (!Warrior::EnrageProcAllowed(ctx.owner.Auras().HasAura(Warrior::DEATH_WISH), Warrior::NewEnrageBlocked(ctx.owner)))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

uint32 Warrior::RegisterEnrage(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, ENRAGE_RANKS, &EnrageCheckProc);
}

bool Warrior::EnrageProcAllowed(bool deathWish, bool regeneration)
{
    return !deathWish && !regeneration;
}
