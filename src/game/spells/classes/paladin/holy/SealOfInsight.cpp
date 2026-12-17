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

#include "spells/classes/paladin/holy/SealOfInsight.h"
#include "entities/Unit.h"

namespace
{
    /// The proc the seal casts: a heal and an energize of mana.
    uint32 const SEAL_OF_INSIGHT_PROC = 20167;

    /// 20167 effect 1, the energize: the percent it holds, taken of the caster's base mana.
    SpellHandlerOutcome<void> SealOfInsightValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.value = Paladin::SealOfInsightMana(ctx.caster.GetCreateMana(), ctx.value);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterSealOfInsight(SpellHandlerRegistry& registry)
{
    return RegisterScript<EffectValueHook>(registry, SEAL_OF_INSIGHT_PROC, &SealOfInsightValue) ? 1 : 0;
}

int32 Paladin::SealOfInsightMana(uint32 baseMana, int32 percent)
{
    return int32((int64(baseMana) * percent + 50) / 100);
}
