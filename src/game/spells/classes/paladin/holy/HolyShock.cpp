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

#include "spells/classes/paladin/holy/HolyShock.h"
#include "entities/unit/Unit.h"
#include "spells/classes/paladin/holy/Daybreak.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Holy Shock: its one effect is the dummy that sends the cast on.
    uint32 const HOLY_SHOCK_CAST = 20473;

    /// 20473, the dummy effect: the paladin casts the heal at a friend and the damage at any other unit, triggered by
    /// Holy Shock. A cast with no unit target casts nothing.
    SpellHandlerOutcome<void> HolyShockDummy(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.target)
        {
            return SpellHandlerOutcome<void>::Return();
        }
        ctx.CastTriggered(*ctx.target, Paladin::HolyShockSpellAt(ctx.caster.IsFriendlyTo(ctx.target)));
        return SpellHandlerOutcome<void>::Return();
    }

    /// 25912, each effect value: the first effect (the damage) is reached only for a unit the strike hit, and writes 1
    /// into the cast's word; the second (the Holy Power, aimed at the paladin) reads it.
    SpellHandlerOutcome<void> HolyShockStrikeValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.SetCastWord(1);
        }
        else if (ctx.effIndex == EFFECT_INDEX_1)
        {
            ctx.value = Paladin::HolyShockPowerValue(ctx.value, ctx.CastWord());
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 20473, once the cast is over: the one after-cast body of Holy Shock. Daybreak is spent first; a talent that reads
    /// the finished cast adds its call below it.
    SpellHandlerOutcome<void> HolyShockAfterCast(AfterCastContext& ctx)
    {
        Paladin::SpendDaybreak(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterHolyShock(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<DummyEffectHook>(registry, HOLY_SHOCK_CAST, &HolyShockDummy) ? 1 : 0;
    rows += RegisterScript<EffectValueHook>(registry, HOLY_SHOCK_STRIKE, &HolyShockStrikeValue) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, HOLY_SHOCK_CAST, &HolyShockAfterCast) ? 1 : 0;
    return rows;
}

int32 Paladin::HolyShockPowerValue(int32 value, int32 hitWord)
{
    return hitWord == 0 ? -1 : value;
}

uint32 Paladin::HolyShockSpellAt(bool friendly)
{
    return friendly ? HOLY_SHOCK_HEAL : HOLY_SHOCK_STRIKE;
}
