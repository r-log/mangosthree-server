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

#include "spells/classes/deathknight/unholy/DeathCoil.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    /// A friend is healed when he is undead and gets nothing otherwise; anyone else is damaged. The damage is cast
    /// triggered with no triggering aura.
    Outcome CastCoil(DummyEffectContext& ctx, int32 healHalves)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return Outcome::Continue();
        }
        Unit* target = ctx.target;
        if (!target)
        {
            return Outcome::Return();
        }

        if (!ctx.caster.IsFriendlyTo(target))
        {
            int32 const points[MAX_EFFECT_INDEX] = { ctx.value, 0, 0 };
            ctx.CastTriggered(*target, DeathKnight::DEATH_COIL_DAMAGE, points);
        }
        else if (target->GetCreatureType() == CREATURE_TYPE_UNDEAD)
        {
            int32 const points[MAX_EFFECT_INDEX] = { DeathKnight::DeathCoilHeal(ctx.value, healHalves), 0, 0 };
            ctx.CastTriggered(*target, DeathKnight::DEATH_COIL_HEAL, points);
        }
        return Outcome::Return();
    }

    Outcome DeathCoilDummy(DummyEffectContext& ctx)
    {
        return CastCoil(ctx, 7);
    }

    Outcome StartingZoneDeathCoilDummy(DummyEffectContext& ctx)
    {
        return CastCoil(ctx, 3);
    }

    /// The relic's bonus is part of the damage effect's value, so the percent modifiers apply to it.
    Outcome DeathCoilRelic(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            if (SpellAuraHolder* relic = ctx.caster.Auras().GetSpellAuraHolder(DeathKnight::DEATH_KNIGHT_T8_RELIC))
            {
                ctx.value += AuraHandle(*relic).Amount(EFFECT_INDEX_1);
            }
        }
        return Outcome::Continue();
    }
}

int32 DeathKnight::DeathCoilHeal(int32 value, int32 halves)
{
    return value * halves / 2;
}

uint32 DeathKnight::RegisterDeathCoil(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<DummyEffectHook>(registry, DEATH_COIL, &DeathCoilDummy) ? 1 : 0;
    rows += RegisterRanks<DummyEffectHook>(registry, DEATH_COIL_STARTING_ZONE, &StartingZoneDeathCoilDummy);
    rows += RegisterScript<EffectValueHook>(registry, DEATH_COIL_DAMAGE, &DeathCoilRelic) ? 1 : 0;
    return rows;
}
