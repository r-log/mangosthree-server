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
 * @file SanguinaryVein.cpp
 * @brief Sanguinary Vein's second half: a tick of the rogue's own bleed does not wake the target of his own Gouge,
 * at the talent's chance (effect 1: 50 or 100). Any other damage does.
 */

#include "spells/classes/rogue/subtlety/SanguinaryVein.h"
#include "combat/ForcedProcRoll.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const GOUGE = 1776;
    uint32 const SANGUINARY_VEIN_ONE = 79146;
    uint32 const SANGUINARY_VEIN_TWO = 79147;

    /// The owner of the holder is the gouged unit, the event's other unit the one who did the damage.
    SpellHandlerOutcome<bool> GougeStays(CheckProcContext& ctx)
    {
        bool const isTick = (ctx.procFlag & PROC_FLAG_ON_TAKE_PERIODIC) != 0;
        bool const isBleed =
            ctx.procSpell && (GetAllSpellMechanicMask(ctx.procSpell) & (1u << (MECHANIC_BLEED - 1))) != 0;
        bool const byTheGouger = ctx.victim && ctx.victim->GetObjectGuid() == ctx.aura.CasterGuid();
        if (!Rogue::SparesGouge(isTick, isBleed, byTheGouger))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        uint32 const rank = Rogue::HeldRank(*ctx.victim, { SANGUINARY_VEIN_TWO, SANGUINARY_VEIN_ONE });
        int32 const chance = Rogue::HeldRankAmount(
            *ctx.victim, { SANGUINARY_VEIN_TWO, SANGUINARY_VEIN_ONE }, EFFECT_INDEX_1);
        if (chance > 0 && Combat::ProcChanceLands(ctx.victim->GetObjectGuid(), rank, float(chance)))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

bool Rogue::SparesGouge(bool isTick, bool isBleed, bool byTheGouger)
{
    return isTick && isBleed && byTheGouger;
}

uint32 Rogue::RegisterSanguinaryVein(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, GOUGE, &GougeStays) ? 1 : 0;
}
