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

#include "spells/classes/druid/feral/RendAndTear.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const SHRED = 5221;
    uint32 const MAUL = 6807;
    uint32 const FEROCIOUS_BITE = 22568;
    /// The talent's ranks, the highest first: effect 0 is the damage, effect 1 the critical chance.
    uint32 const REND_AND_TEAR_3 = 48434;
    uint32 const REND_AND_TEAR_2 = 48433;
    uint32 const REND_AND_TEAR_1 = 48432;

    int32 Percent(Unit const& druid, SpellEffectIndex eff)
    {
        return Druid::HeldRankAmount(druid, { REND_AND_TEAR_3, REND_AND_TEAR_2, REND_AND_TEAR_1 }, eff);
    }

    /// Anyone's bleed counts: the target's bleeding state.
    SpellHandlerOutcome<void> BleedingDamage(DamageDoneContext& ctx)
    {
        ctx.doneTotalMod = Druid::RendAndTearDamage(ctx.doneTotalMod, Percent(ctx.caster, EFFECT_INDEX_0),
                                                    ctx.victim.Auras().HasAuraState(AURA_STATE_BLEEDING));
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> BleedingCrit(CritChanceContext& ctx)
    {
        if (ctx.victim.Auras().HasAuraState(AURA_STATE_BLEEDING))
        {
            ctx.critChance += float(Percent(ctx.caster, EFFECT_INDEX_1));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

float Druid::RendAndTearDamage(float multiplier, int32 percent, bool bleeding)
{
    return bleeding ? multiplier * (100.0f + float(percent)) / 100.0f : multiplier;
}

uint32 Druid::RegisterRendAndTear(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<DamageDoneHook>(registry, SHRED, &BleedingDamage) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, MAUL, &BleedingDamage) ? 1 : 0;
    rows += RegisterScript<CritChanceHook>(registry, FEROCIOUS_BITE, &BleedingCrit) ? 1 : 0;
    return rows;
}
