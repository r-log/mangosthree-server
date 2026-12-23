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

#include "spells/classes/warrior/protection/Devastate.h"
#include "spells/classes/warrior/protection/SunderArmor.h"
#include "spells/classes/warrior/arms/ColossusSmash.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <algorithm>

namespace
{
    /// The effect of Devastate (20243) that holds the 854 of normalized weapon damage the stacks multiply.
    SpellEffectIndex const STACK_EFFECT = EFFECT_INDEX_1;

    /// The stacks the Sunder Armor effect (58567) can reach, from the client's data; 0 when the spell is missing.
    uint32 SunderStackLimit()
    {
        SpellEntry const* const sunder = sSpellStore.LookupEntry(Warrior::SUNDER_ARMOR_EFFECT);
        return sunder ? sunder->GetStackAmount() : 0;
    }

    /// The stacks of `caster`'s Sunder Armor effect on `target`; 0 for none.
    uint32 SunderStacksOn(Unit const& target, Unit const& caster)
    {
        SpellAuraHolder* const holder = target.Auras().GetSpellAuraHolder(Warrior::SUNDER_ARMOR_EFFECT, caster.GetObjectGuid());
        return holder ? AuraHandle(*holder).Stacks() : 0;
    }

    /// 20243, its second effect, as the weapon damage handler reads it for each unit it hits: the value is taken once
    /// for each Sunder Armor the caster has on the unit, up to the debuff's stack limit. The pre-hit row of 20243 has
    /// cast the hit's own Sunder Armor by then, so the stacks read include it. HandleEffects dispatches the row for
    /// this effect as well, where nothing reads the value: the row changes nothing but the value it is handed.
    SpellHandlerOutcome<void> DevastateEffect(EffectValueContext& ctx)
    {
        if (ctx.effIndex == STACK_EFFECT && ctx.target)
        {
            ctx.value = Warrior::DevastateValue(ctx.value, SunderStacksOn(*ctx.target, ctx.caster), SunderStackLimit());
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 20243, on the unit a landed hit reaches (a dodged, parried or missed one never gets here), before the hit's
    /// effects and its armor step: the caster casts the Sunder Armor effect at the target (one more stack, a refresh
    /// at the limit), so the hit's damage counts it and the armor it takes is cut by it.
    SpellHandlerOutcome<void> DevastatePreHit(PreHitContext& ctx)
    {
        ctx.CastTriggered(ctx.target, Warrior::SUNDER_ARMOR_EFFECT);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 20243, after a hit of it lands: with Glyph of Sunder Armor, the caster casts the Sunder Armor effect at the
    /// nearest other enemy within the glyph's reach of the target too.
    SpellHandlerOutcome<void> DevastateAfterHit(AfterHitContext& ctx)
    {
        if (ctx.heal)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.caster.Auras().HasAura(Warrior::GLYPH_OF_SUNDER_ARMOR))
        {
            std::list<Unit*> around;
            std::list<Unit*> taken;
            ctx.EnemiesAround(ctx.target, Warrior::SUNDER_ARMOR_REACH, around);
            if (Unit* const second = Warrior::NearestOtherEnemy(ctx.target, around, taken))
            {
                ctx.CastTriggered(*second, Warrior::SUNDER_ARMOR_EFFECT);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterDevastate(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<PreHitHook>(registry, DEVASTATE, &DevastatePreHit) ? 1 : 0;
    rows += RegisterScript<EffectValueHook>(registry, DEVASTATE, &DevastateEffect) ? 1 : 0;
    rows += RegisterScript<AfterHitHook>(registry, DEVASTATE, &DevastateAfterHit) ? 1 : 0;
    return rows;
}

int32 Warrior::DevastateValue(int32 value, uint32 stacks, uint32 limit)
{
    // no stack at all (an immune or refused Sunder Armor) still takes one application's worth, as the text gives
    uint32 const counted = std::min(std::max(stacks, 1u), limit > 0 ? limit : 1u);
    return int32(int64(value) * int64(counted));
}
