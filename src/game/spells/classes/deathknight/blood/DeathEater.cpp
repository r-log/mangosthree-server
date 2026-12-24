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

#include "spells/classes/deathknight/blood/DeathEater.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/RuneService.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 45529: a stack when Blood Tap's rune became a death rune, none when it took no rune or one that was a death
    /// rune already: the death runes are counted before the aura is applied and compared after.
    SpellHandlerOutcome<void> BloodTapApply(AuraApplyContext& ctx)
    {
        int32& before = ctx.aura.ScriptWord(EFFECT_INDEX_1);
        int32 const held = int32(Runes::DeathRunes(ctx.target));
        if (!ctx.real)
        {
            before = held;
        }
        else if (held > before)
        {
            DeathKnight::GrantDeathEater(ctx.target, 1);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 51124: the Killing Machine talent triggered.
    SpellHandlerOutcome<void> KillingMachineApply(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            DeathKnight::GrantDeathEater(ctx.target, 1);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

void DeathKnight::GrantDeathEater(Unit& knight, uint32 count)
{
    if (!knight.Auras().HasAura(DEATH_EATER_BONUS))
    {
        return;
    }
    for (uint32 i = 0; i < count; ++i)
    {
        knight.CastSpell(&knight, DEATH_EATER, true);
    }
}

uint32 DeathKnight::RegisterDeathEater(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, BLOOD_TAP, &BloodTapApply) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, KILLING_MACHINE_BUFF, &KillingMachineApply) ? 1 : 0;
    return rows;
}
