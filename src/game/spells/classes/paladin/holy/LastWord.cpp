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

#include "spells/classes/paladin/holy/LastWord.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    uint32 const WORD_OF_GLORY = 85673;

    /// The talent's two ranks in the 4.3.4 client data.
    uint32 const LAST_WORD_RANKS[] = { 20234, 20235 };

    /// 85673, the direct heal (a tick of its heal over time rolls as HEAL with the periodic marker and is left alone):
    /// the caster's rank adds its amount to the chance against a target whose health is 35 percent of its maximum or
    /// less, read from the health it holds as the heal rolls.
    SpellHandlerOutcome<void> LastWordCrit(CritChanceContext& ctx)
    {
        if (ctx.damageType != HEAL)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 amount = 0;
        for (uint32 rank : LAST_WORD_RANKS)
        {
            if (SpellAuraHolder* holder = ctx.caster.Auras().GetSpellAuraHolder(rank))
            {
                amount = std::max(amount, AuraHandle(*holder).Amount(EFFECT_INDEX_0));
            }
        }
        ctx.critChance += float(Paladin::LastWordBonus(ctx.victim.GetHealth(), ctx.victim.GetMaxHealth(), amount,
                                                       ctx.periodic));
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterLastWord(SpellHandlerRegistry& registry)
{
    return RegisterScript<CritChanceHook>(registry, WORD_OF_GLORY, &LastWordCrit) ? 1 : 0;
}

int32 Paladin::LastWordBonus(uint32 health, uint32 maxHealth, int32 amount, bool periodic)
{
    if (periodic)
    {
        return 0;
    }
    bool const healthless = maxHealth > 0 && uint64(health) * 100 <= uint64(maxHealth) * 35;
    return healthless && amount > 0 ? amount : 0;
}
