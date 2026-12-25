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

#include "spells/classes/deathknight/frost/MercilessCombat.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const ICY_TOUCH = 45477;
    uint32 const HOWLING_BLAST = 49184;
    uint32 const FROST_STRIKE = 49143;
    uint32 const FROST_STRIKE_OFF_HAND = 66196;

    SpellHandlerOutcome<void> MercilessStrike(DamageDoneContext& ctx)
    {
        DeathKnight::ApplyMercilessCombat(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }
}

float DeathKnight::MercilessCombatFactor(int32 amount, float healthPercent)
{
    return healthPercent < 35.0f ? 1.0f + float(amount) / 100.0f : 1.0f;
}

float DeathKnight::MercilessCombatMultiplier(Unit const& caster, Unit const& victim)
{
    return MercilessCombatFactor(HeldRankAmount(caster, { 49538, 49024 }, EFFECT_INDEX_0), victim.GetHealthPercent());
}

void DeathKnight::ApplyMercilessCombat(DamageDoneContext& ctx)
{
    if (ctx.damageType == SPELL_DIRECT_DAMAGE)
    {
        ctx.doneTotalMod *= MercilessCombatMultiplier(ctx.caster, ctx.victim);
    }
}

uint32 DeathKnight::RegisterMercilessCombat(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    for (uint32 spellId : { ICY_TOUCH, HOWLING_BLAST, FROST_STRIKE, FROST_STRIKE_OFF_HAND })
    {
        rows += RegisterScript<DamageDoneHook>(registry, spellId, &MercilessStrike) ? 1 : 0;
    }
    return rows;
}
