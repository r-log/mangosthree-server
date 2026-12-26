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

#include "spells/classes/deathknight/DeathKnight.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "Utilities/Timer.h"

#include <functional>

namespace DeathKnight
{
    // Each mechanic file's registration, DeathKnight::Register<Mechanic> (DeathKnightScriptFiles.inc,
    // src/game/CMakeLists.txt).
#define CLASS_SCRIPT_FILE(mechanic) uint32 Register##mechanic(SpellHandlerRegistry& registry);
#include "DeathKnightScriptFiles.inc"
#undef CLASS_SCRIPT_FILE
}

std::vector<DeathKnight::ScriptFile> const& DeathKnight::ScriptFiles()
{
    static std::vector<ScriptFile> const files =
    {
#define CLASS_SCRIPT_FILE(mechanic) { #mechanic, &DeathKnight::Register##mechanic },
#include "DeathKnightScriptFiles.inc"
#undef CLASS_SCRIPT_FILE
    };
    return files;
}

uint32 RegisterDeathKnightScripts(SpellHandlerRegistry& registry)
{
    return DeathKnight::RegisterFiles(registry, DeathKnight::ScriptFiles());
}

bool DeathKnight::IsOffHandStrike(SpellEntry const& spell)
{
    return spell.HasAttribute(SPELL_ATTR_EX3_REQ_OFFHAND);
}

uint32 DeathKnight::HeldRank(Unit const& unit, std::initializer_list<uint32> ranks)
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

int32 DeathKnight::HeldRankAmount(Unit const& unit, std::initializer_list<uint32> ranks, SpellEffectIndex eff)
{
    uint32 const rank = HeldRank(unit, ranks);
    SpellAuraHolder* holder = rank ? unit.Auras().GetSpellAuraHolder(rank) : NULL;
    return holder ? AuraHandle(*holder).Amount(eff) : 0;
}

bool DeathKnight::LandedMeleeAttack(uint32 procFlag, uint32 procEx, bool isSpell, uint32 damage, uint32 absorbed)
{
    return (procFlag & (PROC_FLAG_SUCCESSFUL_MELEE_HIT | PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT)) != 0 &&
           (procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0 &&
           (!isSpell || damage + absorbed > 0);
}

bool DeathKnight::FallsBelow(uint32 health, uint32 maxHealth, uint32 damage, uint32 percent)
{
    uint64 const line = uint64(maxHealth) * percent;
    return uint64(health) * 100 >= line && damage < health && uint64(health - damage) * 100 < line;
}

bool DeathKnight::OpensGate(int32& word, uint32 now, uint32 gapMs)
{
    if (word && getMSTimeDiff(uint32(word), now) < gapMs)
    {
        return false;
    }
    word = int32(now ? now : 1);
    return true;
}

bool DeathKnight::StartsOnceEvery(SpellCooldownMgr& store, uint32 spell, time_t now, uint32 seconds,
                                  std::function<void()> const& start)
{
    if (store.HasSpellCooldown(spell, now))
    {
        return false;
    }
    start();
    store.AddSpellCooldown(spell, 0, now + time_t(seconds));
    return true;
}
