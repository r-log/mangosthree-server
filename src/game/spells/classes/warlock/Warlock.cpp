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

#include "spells/classes/warlock/Warlock.h"
#include "entities/Unit.h"

namespace Warlock
{
    // Each mechanic file's registration, Warlock::Register<Mechanic> (WarlockScriptFiles.inc, src/game/CMakeLists.txt).
#define WARLOCK_SCRIPT_FILE(mechanic) uint32 Register##mechanic(SpellHandlerRegistry& registry);
#include "WarlockScriptFiles.inc"
#undef WARLOCK_SCRIPT_FILE
}

std::vector<Warlock::ScriptFile> const& Warlock::ScriptFiles()
{
    static std::vector<ScriptFile> const files =
    {
#define WARLOCK_SCRIPT_FILE(mechanic) { #mechanic, &Warlock::Register##mechanic },
#include "WarlockScriptFiles.inc"
#undef WARLOCK_SCRIPT_FILE
    };
    return files;
}

uint32 Warlock::RegisterFiles(SpellHandlerRegistry& registry, std::vector<ScriptFile> const& files)
{
    uint32 registered = 0;
    for (ScriptFile const& file : files)
    {
        registered += file.registerRows(registry);
    }
    return registered;
}

uint32 RegisterWarlockScripts(SpellHandlerRegistry& registry)
{
    return Warlock::RegisterFiles(registry, Warlock::ScriptFiles());
}

uint32 Warlock::GrayLevelOf(uint32 level)
{
    if (level <= 5)
    {
        return 0;
    }
    if (level <= 39)
    {
        return level - 5 - level / 10;
    }
    if (level <= 59)
    {
        return level - 1 - level / 5;
    }
    return level - 9;
}

bool Warlock::YieldsExperienceOrHonor(uint32 killerLevel, uint32 victimLevel, bool victimGrantsExperience)
{
    return victimLevel > GrayLevelOf(killerLevel) && victimGrantsExperience;
}

bool Warlock::KillPays(AuraRemoveMode mode, bool killerIsPlayer, bool killYieldsReward)
{
    return mode == AURA_REMOVE_BY_DEATH && killerIsPlayer && killYieldsReward;
}

bool Warlock::KillPaysAtRemoval(AuraRemoveContext const& ctx)
{
    if (ctx.mode != AURA_REMOVE_BY_DEATH || !ctx.caster || ctx.caster->GetTypeId() != TYPEID_PLAYER)
    {
        return false;
    }
    bool const yieldsReward = YieldsExperienceOrHonor(ctx.caster->getLevel(), ctx.target.getLevel(),
                                                      ctx.target.GrantsXPAtKill());
    return KillPays(ctx.mode, true, yieldsReward);
}
