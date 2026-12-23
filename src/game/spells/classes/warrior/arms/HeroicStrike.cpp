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

#include "spells/classes/warrior/arms/HeroicStrike.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The text's flat 8 and its 60 percent of attack power.
    int32 const BASE_DAMAGE = 8;
    int32 const ATTACK_POWER_PERCENT = 60;

    /// 78 (Heroic Strike), its first effect: the damage the client's text gives at the caster's attack power.
    SpellHandlerOutcome<void> HeroicStrikeEffect(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.value = Warrior::HeroicStrikeValue(ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterHeroicStrike(SpellHandlerRegistry& registry)
{
    return RegisterScript<EffectValueHook>(registry, HEROIC_STRIKE, &HeroicStrikeEffect);
}

int32 Warrior::HeroicStrikeValue(float attackPower)
{
    return int32(double(BASE_DAMAGE) + double(attackPower) * ATTACK_POWER_PERCENT / 100.0);
}
