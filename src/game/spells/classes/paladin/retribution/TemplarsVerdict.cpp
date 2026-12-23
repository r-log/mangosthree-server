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

#include "spells/classes/paladin/retribution/TemplarsVerdict.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Templar's Verdict: an instant weapon attack for the Holy Power the paladin has.
    uint32 const TEMPLARS_VERDICT = 85256;

    /// The weapon damage percent for 1, 2 and 3 Holy Power spent, the three values of the spell's 4.3.4 tooltip: "1
    /// Holy Power: 30% Weapon Damage, 2 Holy Power: 90% Weapon Damage, 3 Holy Power: 235% Weapon Damage". The tooltip
    /// names them through description variables; the effect's own base points hold the first of them.
    int32 const PERCENT_BY_HOLY_POWER[] = { 30, 90, 235 };

    /// 85256 effect 0, the weapon-percent effect: its value is the percent of the Holy Power the cast spent. The weapon
    /// damage effect reads it through Spell::EffectWeaponDmg; the other effects (the spell has none) and the other
    /// calls of the row keep the value they were given.
    SpellHandlerOutcome<void> TemplarsVerdictValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.value = Paladin::TemplarsVerdictPercent(ctx.UsedHolyPower(), ctx.value);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85256 as it goes off, after the cost is taken and before its hit: the cast uses up the caster's Divine Purpose,
    /// which made it free and counted as 3 Holy Power.
    SpellHandlerOutcome<void> TemplarsVerdictLaunch(LaunchContext& ctx)
    {
        Paladin::SpendDivinePurpose(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85256 at the cast's end: the roll of Divine Purpose, once for a cast that landed on an enemy. A Divine Purpose
    /// it rolls comes after the launch's spend and stands for the next spender.
    SpellHandlerOutcome<void> TemplarsVerdictAfterCast(AfterCastContext& ctx)
    {
        Paladin::RollDivinePurpose(ctx, true);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterTemplarsVerdict(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<EffectValueHook>(registry, TEMPLARS_VERDICT, &TemplarsVerdictValue) ? 1 : 0;
    rows += RegisterScript<LaunchHook>(registry, TEMPLARS_VERDICT, &TemplarsVerdictLaunch) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, TEMPLARS_VERDICT, &TemplarsVerdictAfterCast) ? 1 : 0;
    return rows;
}

int32 Paladin::TemplarsVerdictPercent(uint32 usedHolyPower, int32 effectValue)
{
    if (usedHolyPower == 0 || usedHolyPower > sizeof(PERCENT_BY_HOLY_POWER) / sizeof(PERCENT_BY_HOLY_POWER[0]))
    {
        return effectValue;
    }
    return PERCENT_BY_HOLY_POWER[usedHolyPower - 1];
}
