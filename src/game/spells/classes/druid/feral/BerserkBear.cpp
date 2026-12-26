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

#include "spells/classes/druid/feral/BerserkBear.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const LACERATE = 33745;
    uint32 const BERSERK = 50334;
    uint32 const BERSERK_MANGLE = 58923;            ///< Berserk's second aura, the Mangle (Bear) part
    uint32 const MANGLE_BEAR = 33878;
    uint32 const BERSERK_MANGLE_RESET = 93622;

    SpellHandlerOutcome<void> LacerateTick(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0 && !ctx.dummy && ctx.caster && ctx.caster->GetTypeId() == TYPEID_PLAYER &&
                ctx.caster->HasSpell(BERSERK) &&
                Combat::ProcChanceLands(ctx.caster->GetObjectGuid(), BERSERK_MANGLE_RESET, Druid::MANGLE_RESET_CHANCE))
        {
            ctx.CastTriggeredByAura(*ctx.caster, BERSERK_MANGLE_RESET);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// A second 93622 while one is held takes a new holder, so every success ends the cooldown.
    SpellHandlerOutcome<void> MangleResetApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real || ctx.target.IsLoading() || ctx.target.GetTypeId() != TYPEID_PLAYER)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (SpellEntry const* mangle = sSpellStore.LookupEntry(MANGLE_BEAR))
        {
            ctx.target.Casting().RemoveSpellCategoryCooldown(mangle->GetCategory(), true);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The charge is Mangle's alone: a spell without class options would pass the engine's class mask test.
    SpellHandlerOutcome<bool> KeepForMangle(CheckProcContext& ctx)
    {
        if (!ctx.procSpell || ctx.procSpell->ID != MANGLE_BEAR)
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    SpellHandlerOutcome<void> BerserkCast(AfterCastContext& ctx)
    {
        ctx.CastTriggeredAtOwnTargets(BERSERK_MANGLE);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::RegisterBerserkBear(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<PeriodicTickHook>(registry, LACERATE, &LacerateTick) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, BERSERK_MANGLE_RESET, &MangleResetApplied) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, BERSERK_MANGLE_RESET, &KeepForMangle) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, BERSERK, &BerserkCast) ? 1 : 0;
    return rows;
}
