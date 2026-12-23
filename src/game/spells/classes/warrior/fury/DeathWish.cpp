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

#include "spells/classes/warrior/fury/DeathWish.h"
#include "spells/classes/warrior/fury/Enrage.h"
#include "spells/classes/warrior/fury/EnragedRegeneration.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The Enrage talent's three buffs, which Death Wish's cast ends.
    uint32 const ENRAGE_BUFFS[] = { Warrior::ENRAGE_BUFF_RANK_1, Warrior::ENRAGE_BUFF_RANK_2, Warrior::ENRAGE_BUFF_RANK_3 };

    /// 12292, the check of the cast: refused (can't do that right now) while Enraged Regeneration heals the caster.
    SpellHandlerOutcome<SpellCastResult> DeathWishCheck(CheckCastContext& ctx)
    {
        if (Warrior::NewEnrageBlocked(ctx.caster))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// 12292, at its real apply (the holder is in the unit's map and its auras are applied): the Enrage talent's buffs
    /// are taken off him. Their removal then finds Death Wish's own holder, so the Enrage state stays.
    SpellHandlerOutcome<void> DeathWishApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        for (uint32 const buff : ENRAGE_BUFFS)
        {
            ctx.RemoveAura(ctx.target, buff);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterDeathWish(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<CheckCastHook>(registry, DEATH_WISH, &DeathWishCheck) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, DEATH_WISH, &DeathWishApplied) ? 1 : 0;
    return rows;
}

bool Warrior::DeathWishEndsEnrage(uint32 spellId)
{
    for (uint32 const buff : ENRAGE_BUFFS)
    {
        if (buff == spellId)
        {
            return true;
        }
    }
    return false;
}
