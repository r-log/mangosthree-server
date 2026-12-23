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

#include "spells/classes/deathknight/blood/ScentOfBlood.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 50421, the proc of the buff's effect: Scent of Blood's energize (50422) is cast at the death knight and one
    /// stack comes off the buff (the proc loop holds the holder in use for the rest of the row, so it stays valid).
    /// The row answers for the proc, so the engine's trigger handler never runs on the absent spell 1206: OK when the
    /// energize was cast, FAILED when it was refused.
    ProcOutcome ScentOfBloodProc(OnProcContext& ctx)
    {
        if (!ctx.CastTriggered(ctx.caster, DeathKnight::SCENT_OF_BLOOD_POWER))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        ctx.caster.Auras().RemoveAuraHolderFromStack(DeathKnight::SCENT_OF_BLOOD_BUFF);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 DeathKnight::RegisterScentOfBlood(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, SCENT_OF_BLOOD_BUFF, &ScentOfBloodProc) ? 1 : 0;
}
