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
 * @file MasterMarksman.cpp
 * @brief Master Marksman: a Steady Shot that hits may give a stack; the full stack becomes Fire!.
 */

#include "spells/classes/hunter/marksmanship/MasterMarksman.h"
#include "spells/classes/hunter/Hunter.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const STEADY_SHOT = 56641;
    uint32 const READY_SET_AIM = 82925;             ///< the stacks
    uint32 const FIRE = 82926;                      ///< Aimed Shot! in place of Aimed Shot
    uint32 const MASTER_MARKSMAN[] = { 34485, 34486, 34487 };

    /// A Steady Shot that hit counts, and none while Fire! is up. The talent's chance is the engine's own roll.
    SpellHandlerOutcome<bool> OnSteadyShotHit(CheckProcContext& ctx)
    {
        bool const hit = (ctx.procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0;
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell && ctx.procSpell->ID == STEADY_SHOT && hit &&
                                                 !ctx.owner.Auras().HasAura(FIRE));
    }

    /// One stack; the last one turns the stacks into Fire!.
    SpellHandlerOutcome<SpellAuraProcResult> GiveStack(OnProcContext& ctx)
    {
        ctx.CastTriggered(ctx.caster, READY_SET_AIM);
        SpellAuraHolder* stacks = ctx.caster.Auras().GetSpellAuraHolder(READY_SET_AIM);
        SpellEntry const* info = sSpellStore.LookupEntry(READY_SET_AIM);
        if (stacks && info && AuraHandle(*stacks).Stacks() >= info->GetStackAmount())
        {
            ctx.CastTriggered(ctx.caster, FIRE);
            ctx.caster.Auras().RemoveAurasDueToSpell(READY_SET_AIM);
        }
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }

    /// Fire! keeps its one charge through every other cast: the cast of Aimed Shot! takes the buff off, as it does
    /// any action bar override it casts.
    SpellHandlerOutcome<bool> KeepFire(CheckProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Hunter::RegisterMasterMarksman(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, MASTER_MARKSMAN, &OnSteadyShotHit);
    rows += RegisterRanks<OnProcHook>(registry, MASTER_MARKSMAN, &GiveStack);
    rows += RegisterScript<CheckProcHook>(registry, FIRE, &KeepFire) ? 1 : 0;
    return rows;
}
