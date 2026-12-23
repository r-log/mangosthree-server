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

#include "spells/classes/warlock/demonology/SoulHarvest.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Soul Harvest and its twin row: the same channel, 9 s of ticks every second, effect 0 a dummy tick and effect 1
    /// the health tick.
    uint32 const SOUL_HARVEST_IDS[] = { 79268, 101976 };

    /// Soul Harvest's shard: an energize of one Soul Shard, which the aura's text names ("$101977m1").
    uint32 const SOUL_HARVEST_SHARD = 101977;

    /// The shards a channel gives and the ticks between them: the text's "3 soul shards over 9 sec" with the aura's
    /// tick every second, so every third tick gives one. The data holds neither number: the third effect the text
    /// names is empty in the client's data.
    int32 const SOUL_HARVEST_SHARDS = 3;
    int32 const SOUL_HARVEST_TICKS_PER_SHARD = 3;

    /// 79268, 101976: Soul Harvest's tick. Effect 0, the dummy tick, counts itself in the holder's script word, and
    /// the warlock casts the shard at himself, triggered, by the spell that ticks (the cast carries no triggering
    /// aura, so it is the warlock's own as AfterCastContext::CastTriggeredAt's is), on the ticks
    /// Warlock::SoulHarvestGivesShard names; the tick is the script's (Return). Effect 1, the health tick, is the
    /// engine's (Continue). With no caster nothing is counted.
    SpellHandlerOutcome<void> SoulHarvestTick(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32& ticks = ctx.aura.ScriptWord(EFFECT_INDEX_0);
        ++ticks;
        if (Warlock::SoulHarvestGivesShard(ticks))
        {
            ctx.caster->CastSpell(ctx.caster, SOUL_HARVEST_SHARD, true, NULL, NULL, ObjectGuid(), &ctx.spell);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Warlock::RegisterSoulHarvest(SpellHandlerRegistry& registry)
{
    return RegisterRanks<PeriodicTickHook>(registry, SOUL_HARVEST_IDS, &SoulHarvestTick);
}

bool Warlock::SoulHarvestGivesShard(int32 tick)
{
    return tick > 0 && tick <= SOUL_HARVEST_SHARDS * SOUL_HARVEST_TICKS_PER_SHARD &&
           tick % SOUL_HARVEST_TICKS_PER_SHARD == 0;
}
