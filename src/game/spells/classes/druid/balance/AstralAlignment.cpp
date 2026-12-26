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
 * @file AstralAlignment.cpp
 * @brief The stacks of Astral Alignment.
 */

#include "spells/classes/druid/balance/AstralAlignment.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const SET_TIER_11_FOUR = 90163;
    uint32 const ASTRAL_ALIGNMENT = 90164;

    SpellHandlerOutcome<bool> CriticalStrikesOnly(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return((ctx.procEx & PROC_EX_CRITICAL_HIT) != 0);
    }

    /// One stack goes, the buff with the last. Answering "cannot trigger" keeps the engine from dropping the client's
    /// one charge, which would take every stack at the first critical strike.
    SpellHandlerOutcome<SpellAuraProcResult> LoseAStack(OnProcContext& ctx)
    {
        uint32 const stacks = ctx.aura.Stacks();
        if (stacks > 1)
        {
            ctx.aura.SetStacks(stacks - 1);
        }
        else
        {
            ctx.aura.Remove(AURA_REMOVE_BY_DEFAULT);
        }
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_CANT_TRIGGER);
    }
}

void Druid::AstralAlignmentBegins(AuraApplyContext& ctx, bool /*solar*/)
{
    if (ctx.target.IsLoading() || !ctx.target.Auras().HasAura(SET_TIER_11_FOUR))
    {
        return;
    }
    ctx.CastTriggered(ctx.target, ASTRAL_ALIGNMENT);
    SpellEntry const* info = sSpellStore.LookupEntry(ASTRAL_ALIGNMENT);
    SpellAuraHolder* holder = ctx.target.Auras().GetSpellAuraHolder(ASTRAL_ALIGNMENT);
    if (info && holder)
    {
        AuraHandle(*holder).SetStacks(info->GetStackAmount());
    }
}

uint32 Druid::RegisterAstralAlignment(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, ASTRAL_ALIGNMENT, &CriticalStrikesOnly) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, ASTRAL_ALIGNMENT, &LoseAStack) ? 1 : 0;
    return rows;
}
