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

#include "spells/classes/warlock/destruction/Incinerate.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Incinerate.
    uint32 const INCINERATE[] = { 29722 };

    /// Immolate, whoever cast it: the text reads "if the target is affected by an Immolate spell".
    uint32 const IMMOLATE = 348;

    /// The extra damage is a sixth of the effect's value, the text's "$/6;s1".
    int32 const BONUS_DIVISOR = 6;

    /// 29722: Incinerate's first effect. A target that holds Immolate takes its sixth more (Warlock::IncinerateValue).
    SpellHandlerOutcome<void> IncinerateEffect(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0 && ctx.target)
        {
            ctx.value = Warlock::IncinerateValue(ctx.value, ctx.target->Auras().HasAura(IMMOLATE));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterIncinerate(SpellHandlerRegistry& registry)
{
    return RegisterRanks<EffectValueHook>(registry, INCINERATE, &IncinerateEffect);
}

int32 Warlock::IncinerateValue(int32 value, bool immolated)
{
    return immolated && value > 0 ? value + value / BONUS_DIVISOR : value;
}
