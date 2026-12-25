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

#include "spells/classes/deathknight/frost/ChainsOfIce.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// A unit that was hit takes Frost Fever, before the immunities of single effects, so a target immune to snares
    /// takes it too. With Chilblains it is also rooted, for the rank's time. Without the glyph the damage effect does
    /// not hit.
    SpellHandlerOutcome<void> ChainsOfIceHit(PreHitContext& ctx)
    {
        ctx.CastTriggered(ctx.target, DeathKnight::FROST_FEVER);
        if (ctx.caster.Auras().HasAura(DeathKnight::CHILBLAINS_RANK_2))
        {
            ctx.CastTriggered(ctx.target, DeathKnight::CHILBLAINS_ROOT_2);
        }
        else if (ctx.caster.Auras().HasAura(DeathKnight::CHILBLAINS_RANK_1))
        {
            ctx.CastTriggered(ctx.target, DeathKnight::CHILBLAINS_ROOT_1);
        }
        if (!ctx.caster.Auras().HasAura(DeathKnight::GLYPH_OF_CHAINS_OF_ICE))
        {
            ctx.SkipEffect(EFFECT_INDEX_2);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 45524 effect 2 with the glyph: the attack power share is added to the glyph's value.
    SpellHandlerOutcome<void> ChainsOfIceDamage(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_2 && ctx.caster.Auras().HasAura(DeathKnight::GLYPH_OF_CHAINS_OF_ICE))
        {
            ctx.value += DeathKnight::ChainsOfIceAttackPowerShare(ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterChainsOfIce(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<PreHitHook>(registry, CHAINS_OF_ICE, &ChainsOfIceHit) ? 1 : 0;
    rows += RegisterScript<EffectValueHook>(registry, CHAINS_OF_ICE, &ChainsOfIceDamage) ? 1 : 0;
    return rows;
}

int32 DeathKnight::ChainsOfIceAttackPowerShare(float attackPower)
{
    return int32(0.08f * attackPower);
}
