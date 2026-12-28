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
#include "combat/GrayLevel.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/UnitCasting.h"
#include "spells/pipeline/Spell.h"
#include "spells/hooks/AuraRemoveHook.h"

namespace Warlock
{
    // Each mechanic file's registration, Warlock::Register<Mechanic> (WarlockScriptFiles.inc, src/game/CMakeLists.txt).
#define CLASS_SCRIPT_FILE(mechanic) uint32 Register##mechanic(SpellHandlerRegistry& registry);
#include "WarlockScriptFiles.inc"
#undef CLASS_SCRIPT_FILE
}

std::vector<Warlock::ScriptFile> const& Warlock::ScriptFiles()
{
    static std::vector<ScriptFile> const files =
    {
#define CLASS_SCRIPT_FILE(mechanic) { #mechanic, &Warlock::Register##mechanic },
#include "WarlockScriptFiles.inc"
#undef CLASS_SCRIPT_FILE
    };
    return files;
}

uint32 RegisterWarlockScripts(SpellHandlerRegistry& registry)
{
    return Warlock::RegisterFiles(registry, Warlock::ScriptFiles());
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
    bool const yieldsReward = MaNGOS::XP::YieldsExperienceOrHonor(ctx.caster->getLevel(), ctx.target.getLevel(),
                                                                  ctx.target.GrantsXPAtKill());
    return KillPays(ctx.mode, true, yieldsReward);
}

bool Warlock::CastHadTime(Unit const& caster, SpellEntry const& spell)
{
    Spell const* cast = caster.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
    return cast && cast->m_spellInfo->ID == spell.ID && cast->GetCastTime() > 0;
}
