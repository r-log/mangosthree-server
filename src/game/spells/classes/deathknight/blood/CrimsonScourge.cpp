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

#include "spells/classes/deathknight/blood/CrimsonScourge.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const CRIMSON_SCOURGE_RANKS[] = { 81135, 81136 };
    uint32 const BLOOD_PLAGUE = 55078;

    /// 81135, 81136: only a landed melee attack on a target with the death knight's own Blood Plague.
    SpellHandlerOutcome<bool> CrimsonScourgeCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(
            DeathKnight::LandedMeleeAttack(ctx.procFlag, ctx.procEx, ctx.procSpell != NULL, ctx.damage,
                                           ctx.absorbed) &&
            ctx.victim && ctx.victim->Auras().GetSpellAuraHolder(BLOOD_PLAGUE, ctx.owner.GetObjectGuid()) != NULL);
    }
}

uint32 DeathKnight::RegisterCrimsonScourge(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, CRIMSON_SCOURGE_RANKS, &CrimsonScourgeCheckProc);
}
