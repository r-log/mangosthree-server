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

#include "spells/classes/warrior/protection/ConcussionBlow.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The effects of Concussion Blow (12809): the school damage and the dummy that holds the percent of attack power.
    SpellEffectIndex const DAMAGE_EFFECT = EFFECT_INDEX_1;
    SpellEffectIndex const PERCENT_EFFECT = EFFECT_INDEX_2;

    /// 12809, its school damage effect: the percent the dummy effect holds (75, as a cast reckons it, spell modifiers
    /// of the effect included) of the caster's attack power is added to the value, which is 0 in the client's data.
    SpellHandlerOutcome<void> ConcussionBlowEffect(EffectValueContext& ctx)
    {
        if (ctx.effIndex == DAMAGE_EFFECT)
        {
            int32 const percent = ctx.caster.Combat().CalculateSpellDamage(ctx.target, &ctx.spell, PERCENT_EFFECT);
            ctx.value += Warrior::ConcussionBlowValue(percent, ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterConcussionBlow(SpellHandlerRegistry& registry)
{
    return RegisterScript<EffectValueHook>(registry, CONCUSSION_BLOW, &ConcussionBlowEffect) ? 1 : 0;
}

int32 Warrior::ConcussionBlowValue(int32 percent, float attackPower)
{
    if (percent <= 0 || attackPower <= 0.0f)
    {
        return 0;
    }
    return int32(float(percent) * attackPower / 100.0f);
}
