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

/**
 * @file NaturesGrace.cpp
 * @brief Which spells start Nature's Grace, and its minute.
 */

#include "spells/classes/druid/balance/NaturesGrace.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const NATURES_GRACE_RANKS[] = { 16880, 61345, 61346 };
    uint32 const MINUTE_MARKER = 93432;

    uint32 const MOONFIRE = 8921;
    uint32 const SUNFIRE = 93402;
    uint32 const INSECT_SWARM = 5570;
    uint32 const REGROWTH = 8936;

    /// The talent's own event mask takes every direct spell hit: the script names the spells, and the minute.
    SpellHandlerOutcome<bool> StartsNaturesGrace(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell && Druid::FeedsNaturesGrace(ctx.procSpell->ID) &&
                                                 !ctx.owner.Auras().HasAura(MINUTE_MARKER));
    }
}

bool Druid::FeedsNaturesGrace(uint32 spellId)
{
    return spellId == MOONFIRE || spellId == SUNFIRE || spellId == INSECT_SWARM || spellId == REGROWTH;
}

void Druid::NaturesGraceReady(AuraApplyContext& ctx, bool /*solar*/)
{
    if (!ctx.target.IsLoading())
    {
        ctx.target.Auras().RemoveAurasDueToSpell(MINUTE_MARKER);
    }
}

uint32 Druid::RegisterNaturesGrace(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, NATURES_GRACE_RANKS, &StartsNaturesGrace);
}
