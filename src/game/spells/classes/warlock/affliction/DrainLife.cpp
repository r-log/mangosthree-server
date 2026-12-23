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

#include "spells/classes/warlock/affliction/DrainLife.h"
#include "spells/classes/warlock/affliction/DeathsEmbrace.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Drain Life, and Drain Life under Soulburn: two channels with the same first effect, a periodic damage.
    uint32 const DRAIN_LIFE[] = { 689, 89420 };

    /// The heal each tick gives: a heal of a percent of the target's maximum health (its first effect, 2), aimed at the
    /// warlock ("Health Energize" in the client's data).
    uint32 const DRAIN_LIFE_HEAL = 89653;

    /// The percent the heal's first effect holds in the client's data; 0 for a heal the data lacks.
    int32 HealPercent()
    {
        SpellEntry const* heal = sSpellStore.LookupEntry(DRAIN_LIFE_HEAL);
        return heal ? heal->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
    }

    /// 689, 89420: Drain Life's tick. For a tick of the damage effect that deals damage, the warlock casts the heal at
    /// himself, triggered by the channel's spell (Warlock::DrainLifeHeals); the tick itself is the engine's. While he
    /// himself is at or below the percent of his health Death's Embrace names, with the talent, the heal is cast with
    /// the percent of Warlock::DrainLifeHealPercent in place of the heal's own (Death's Embrace's 1, 2 or 3 more).
    SpellHandlerOutcome<void> DrainLifeTicked(PeriodicTickContext& ctx)
    {
        if (Warlock::DrainLifeHeals(ctx.effIndex, ctx.dummy, ctx.amount, ctx.caster != NULL))
        {
            Unit& warlock = *ctx.caster;
            int32 const extra = Warlock::DeathsEmbraceHealExtra(Warlock::DeathsEmbraceRank(warlock), warlock.GetHealth(), warlock.GetMaxHealth());
            if (extra > 0)
            {
                int32 const percent = Warlock::DrainLifeHealPercent(HealPercent(), extra);
                warlock.CastCustomSpell(&warlock, DRAIN_LIFE_HEAL, &percent, NULL, NULL, true, NULL, NULL, ObjectGuid(), &ctx.spell);
            }
            else
            {
                warlock.CastSpell(&warlock, DRAIN_LIFE_HEAL, true, NULL, NULL, ObjectGuid(), &ctx.spell);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterDrainLife(SpellHandlerRegistry& registry)
{
    return RegisterRanks<PeriodicTickHook>(registry, DRAIN_LIFE, &DrainLifeTicked);
}

bool Warlock::DrainLifeHeals(SpellEffectIndex effect, bool dummyTick, uint32 amount, bool casterFound)
{
    return effect == EFFECT_INDEX_0 && !dummyTick && amount > 0 && casterFound;
}

int32 Warlock::DrainLifeHealPercent(int32 basePercent, int32 extraPercent)
{
    return extraPercent > 0 ? basePercent + extraPercent : basePercent;
}
