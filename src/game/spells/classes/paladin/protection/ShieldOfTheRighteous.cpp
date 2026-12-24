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

#include "spells/classes/paladin/protection/ShieldOfTheRighteous.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Shield of the Righteous: a holy strike that spends all the Holy Power the paladin has.
    uint32 const SHIELD_OF_THE_RIGHTEOUS = 53600;

    /// The damage multiples for 1, 2 and 3 Holy Power spent, from the spell text's $m1-1, $m1*3-3 and
    /// $m1*6-6 (1, 3 and 6 times the base value less its excess).
    float const MULTIPLE_BY_HOLY_POWER[] = { 1.0f, 3.0f, 6.0f };

    /// 53600 effect 0: the cast's word takes the Holy Power the cast spent; the value stays as it is.
    SpellHandlerOutcome<void> ShieldOfTheRighteousValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.SetCastWord(int32(ctx.UsedHolyPower()));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 53600's done step: the done total takes the multiple of the Holy Power in the cast's word.
    SpellHandlerOutcome<void> ShieldOfTheRighteousDone(DamageDoneContext& ctx)
    {
        ctx.doneTotalMod *= Paladin::ShieldOfTheRighteousMultiplier(ctx.CastWord());
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 53600 as it goes off, after the cost is taken and before its hit: the cast uses up the caster's Divine Purpose,
    /// which made it free and counted as 3 Holy Power. The talent's text does not name this spell among the casts that
    /// roll it, so no roll follows.
    SpellHandlerOutcome<void> ShieldOfTheRighteousLaunch(LaunchContext& ctx)
    {
        Paladin::SpendDivinePurpose(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterShieldOfTheRighteous(SpellHandlerRegistry& registry)
{
    uint32 rows =
        RegisterScript<EffectValueHook>(registry, SHIELD_OF_THE_RIGHTEOUS, &ShieldOfTheRighteousValue) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, SHIELD_OF_THE_RIGHTEOUS, &ShieldOfTheRighteousDone) ? 1 : 0;
    rows += RegisterScript<LaunchHook>(registry, SHIELD_OF_THE_RIGHTEOUS, &ShieldOfTheRighteousLaunch) ? 1 : 0;
    return rows;
}

float Paladin::ShieldOfTheRighteousMultiplier(int32 usedHolyPower)
{
    if (usedHolyPower < 1 || usedHolyPower > int32(sizeof(MULTIPLE_BY_HOLY_POWER) / sizeof(MULTIPLE_BY_HOLY_POWER[0])))
    {
        return 1.0f;
    }
    return MULTIPLE_BY_HOLY_POWER[usedHolyPower - 1];
}
