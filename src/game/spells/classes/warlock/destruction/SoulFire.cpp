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

#include "spells/classes/warlock/destruction/SoulFire.h"
#include "spells/classes/warlock/demonology/Soulburn.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "data/dbc/DBCStructure.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const SOUL_FIRE[] = { 6353 };

    /// Empowered Imp's buff on the warlock: his next Soul Fire is instant.
    uint32 const EMPOWERED_IMP = 47283;
    uint32 const EMPOWERED_IMP_RANKS[] = { EMPOWERED_IMP };

    /// Soul Fire begins: Soulburn is used up. The cast time the warlock was told has already taken it into account.
    /// With Empowered Imp held too, that buff makes the cast instant and Soulburn stays.
    SpellHandlerOutcome<void> SoulFireBegins(CastStartContext& ctx)
    {
        if (!ctx.caster.Auras().HasAura(EMPOWERED_IMP))
        {
            Warlock::ConsumeSoulburn(ctx.caster);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 47283: a Soul Fire that took a cast time began without the buff, which landed during it: it stays for the next.
    SpellHandlerOutcome<bool> EmpoweredImpCheckProc(CheckProcContext& ctx)
    {
        if (ctx.procSpell && ctx.procSpell->ID == SOUL_FIRE[0] && Warlock::CastHadTime(ctx.owner, *ctx.procSpell))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

uint32 Warlock::RegisterSoulFire(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CastStartHook>(registry, SOUL_FIRE, &SoulFireBegins) +
           RegisterRanks<CheckProcHook>(registry, EMPOWERED_IMP_RANKS, &EmpoweredImpCheckProc);
}
