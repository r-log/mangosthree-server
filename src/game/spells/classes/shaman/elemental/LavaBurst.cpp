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

#include "spells/classes/shaman/elemental/LavaBurst.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Lava Burst and the copy the Elemental overload casts.
    uint32 const LAVA_BURST_SPELLS[] = { 51505, 77451 };
    /// Flame Shock: the aura the victim must hold, cast by the shaman, for a sure crit.
    uint32 const FLAME_SHOCK = 8050;
    /// A sure crit, in percent.
    float const SURE_CRIT = 100.0f;

    /// 51505 and 77451: a hit on a victim holding the shaman's Flame Shock crits for certain.
    SpellHandlerOutcome<void> LavaBurstCrit(CritChanceContext& ctx)
    {
        if (ctx.damageType != SPELL_DIRECT_DAMAGE)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (Shaman::LavaBurstCrits(ctx.victim.Auras().GetSpellAuraHolder(FLAME_SHOCK, ctx.caster.GetObjectGuid()) != NULL))
        {
            ctx.critChance = SURE_CRIT;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterLavaBurst(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CritChanceHook>(registry, LAVA_BURST_SPELLS, &LavaBurstCrit);
}

bool Shaman::LavaBurstCrits(bool flameShocked)
{
    return flameShocked;
}
