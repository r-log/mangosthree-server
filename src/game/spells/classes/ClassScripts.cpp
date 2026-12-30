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

#include "spells/classes/ClassScripts.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "Utilities/Timer.h"

#include <functional>

uint32 ClassScripts::RegisterFiles(SpellHandlerRegistry& registry, std::vector<ScriptFile> const& files)
{
    uint32 registered = 0;
    for (ScriptFile const& file : files)
    {
        registered += file.registerRows(registry);
    }
    return registered;
}

uint32 ClassScripts::HeldRank(Unit const& unit, std::initializer_list<uint32> ranks)
{
    for (uint32 rank : ranks)
    {
        if (unit.Auras().HasAura(rank))
        {
            return rank;
        }
    }
    return 0;
}

int32 ClassScripts::HeldRankAmount(Unit const& unit, std::initializer_list<uint32> ranks, SpellEffectIndex eff)
{
    uint32 const rank = HeldRank(unit, ranks);
    SpellAuraHolder* holder = rank ? unit.Auras().GetSpellAuraHolder(rank) : NULL;
    return holder ? AuraHandle(*holder).Amount(eff) : 0;
}

bool ClassScripts::OpensGate(int32& word, uint32 now, uint32 gapMs)
{
    if (word && getMSTimeDiff(uint32(word), now) < gapMs)
    {
        return false;
    }
    word = int32(now ? now : 1);
    return true;
}

bool ClassScripts::FallsBelow(uint32 health, uint32 maxHealth, uint32 damage, uint32 percent)
{
    uint64 const line = uint64(maxHealth) * percent;
    return uint64(health) * 100 >= line && damage < health && uint64(health - damage) * 100 < line;
}

bool ClassScripts::StartsOnceEvery(SpellCooldownMgr& store, uint32 spell, int64 nowMs, uint32 seconds,
                                   std::function<void()> const& start)
{
    if (store.HasSpellCooldown(spell, nowMs))
    {
        return false;
    }
    start();
    store.AddSpellCooldown(spell, 0, nowMs + int64(seconds) * IN_MILLISECONDS);
    return true;
}
