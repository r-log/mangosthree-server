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

#include "spells/classes/hunter/pets/WolverineBite.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/classes/hunter/Hunter.h"
#include "spells/classes/hunter/pets/OwnerPowerShare.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"
#include "Time/GameTime.h"

namespace
{
    constexpr uint32 WOLVERINE_BITE = 53508;

    /// Tamed Pet Passive 08, which holds the mark.
    constexpr uint32 MARK_HOLDER = 34666;

    constexpr uint32 MARK_MS = 10000;

    /// The mark's word on `pet`; NULL when it does not hold the passive.
    int32* Mark(Unit const& pet)
    {
        SpellAuraHolder* holder = pet.Auras().GetSpellAuraHolder(MARK_HOLDER);
        return holder ? &AuraHandle(*holder).ScriptWord(EFFECT_INDEX_0) : NULL;
    }

    /// 34666 marks a critical strike and starts nothing.
    SpellHandlerOutcome<bool> Strike(CheckProcContext& ctx)
    {
        if ((ctx.procEx & PROC_EX_CRITICAL_HIT) && Hunter::HunterOfPet(ctx.owner))
        {
            ctx.aura.ScriptWord(EFFECT_INDEX_0) = int32(GameTime::GetGameTimeMS());
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }

    SpellHandlerOutcome<SpellCastResult> Usable(CheckCastContext& ctx)
    {
        if (!Hunter::HunterOfPet(ctx.caster))
        {
            return SpellHandlerOutcome<SpellCastResult>::Continue();
        }
        int32 const* mark = Mark(ctx.caster);
        if (mark && Hunter::WolverineMarkHolds(uint32(*mark), GameTime::GetGameTimeMS()))
        {
            return SpellHandlerOutcome<SpellCastResult>::Continue();
        }
        return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_CASTER_AURASTATE);
    }

    /// The cast uses the mark up, one its own critical hit made too.
    SpellHandlerOutcome<void> Used(AfterCastContext& ctx)
    {
        if (int32* mark = Mark(ctx.caster))
        {
            *mark = 0;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::RegisterWolverineBite(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<CheckProcHook>(registry, MARK_HOLDER, &Strike) ? 1 : 0;
    rows += RegisterScript<CheckCastHook>(registry, WOLVERINE_BITE, &Usable) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, WOLVERINE_BITE, &Used) ? 1 : 0;
    return rows;
}

bool Hunter::WolverineMarkHolds(uint32 markMs, uint32 nowMs)
{
    return markMs != 0 && nowMs - markMs <= MARK_MS;
}
