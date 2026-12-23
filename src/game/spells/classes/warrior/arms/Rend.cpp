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

#include "spells/classes/warrior/arms/Rend.h"
#include "entities/Unit.h"
#include "spells/classes/warrior/arms/BloodFrenzy.h"
#include "entities/Unit.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The text's 0.25 of the weapon term a tick, and the 14 attack power a second its speed is divided by.
    double const TICK_SHARE = 0.25;
    double const ATTACK_POWER_PER_SECOND = 14.0;

    /// 94009 (Rend's bleed), its first effect: the base amount plus the weapon term the client's text gives at the
    /// caster's main hand and attack power. The unhasted base attack time is what Unit::GetAttackTime answers.
    SpellHandlerOutcome<void> RendAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0 && ctx.caster)
        {
            ctx.amount += Warrior::RendTickBonus(ctx.caster->GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE),
                                                 ctx.caster->GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE),
                                                 ctx.caster->GetTotalAttackPowerValue(BASE_ATTACK),
                                                 ctx.caster->GetAttackTime(BASE_ATTACK));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 94009, its removal: when the warrior holds no other bleed on the unit (Deep Wounds' 12721), his Blood Frenzy
    /// debuffs on it go (Warrior::EndBloodFrenzyAfterLastBleed). The removal's boosts run after it.
    SpellHandlerOutcome<void> RendRemoved(AuraRemoveContext& ctx)
    {
        Warrior::EndBloodFrenzyAfterLastBleed(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterRend(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<AuraAmountHook>(registry, REND_BLEED, &RendAmount) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, REND_BLEED, &RendRemoved) ? 1 : 0;
    return rows;
}

int32 Warrior::RendTickBonus(float minDamage, float maxDamage, float attackPower, uint32 weaponSpeedMs)
{
    double const weaponTerm = (double(minDamage) + double(maxDamage)) / 2.0 +
                              double(attackPower) * double(weaponSpeedMs) / (ATTACK_POWER_PER_SECOND * 1000.0);
    return int32(TICK_SHARE * weaponTerm);
}
