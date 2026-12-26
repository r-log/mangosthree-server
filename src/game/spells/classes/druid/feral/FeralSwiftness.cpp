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

#include "spells/classes/druid/feral/FeralSwiftness.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const FERAL_SWIFTNESS_RANK_1 = 17002;
    uint32 const FERAL_SWIFTNESS_RANK_2 = 24866;
    uint32 const FERAL_SWIFTNESS_CLEAR = 97985;
    uint32 const DASH = 1850;
    uint32 const STAMPEDING_ROAR_BEAR = 77761;

    /// 97985's script effect, at one unit: the druid who casts it rolls the chance of his rank (effect 1 of the talent,
    /// which has no effect type, so no aura holds it) for that unit, and on a success every root and snare on it goes.
    SpellHandlerOutcome<void> ClearMovement(DummyEffectContext& ctx)
    {
        uint32 const rank = ctx.effIndex == EFFECT_INDEX_0 && ctx.target ? Druid::SwiftnessKnown(ctx.caster) : 0;
        SpellEntry const* talent = rank ? sSpellStore.LookupEntry(rank) : NULL;
        if (talent && Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), rank,
                                              float(talent->CalculateSimpleValue(EFFECT_INDEX_1))))
        {
            ctx.target->Auras().RemoveAurasAtMechanicImmunity(IMMUNE_TO_ROOT_AND_SNARE_MASK, 0, true);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// Dash speeds up the druid alone and does not name 97985: it is cast on him beside it.
    SpellHandlerOutcome<void> DashCast(AfterCastContext& ctx)
    {
        ctx.CastTriggered(ctx.caster, FERAL_SWIFTNESS_CLEAR);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The Roar of Bear Form has its speed alone, so each unit that takes the speed has the druid cast 97985 at it.
    SpellHandlerOutcome<void> BearRoarApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.caster && !ctx.target.IsLoading())
        {
            ctx.CastTriggeredFrom(*ctx.caster, ctx.target, FERAL_SWIFTNESS_CLEAR);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::RegisterFeralSwiftness(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<DummyEffectHook>(registry, FERAL_SWIFTNESS_CLEAR, &ClearMovement);
    rows += RegisterScript<AfterCastHook>(registry, DASH, &DashCast);
    rows += RegisterScript<AuraApplyHook>(registry, STAMPEDING_ROAR_BEAR, &BearRoarApplied);
    return rows;
}

uint32 Druid::SwiftnessKnown(Unit const& druid)
{
    if (druid.HasSpell(FERAL_SWIFTNESS_RANK_2))
    {
        return FERAL_SWIFTNESS_RANK_2;
    }
    return druid.HasSpell(FERAL_SWIFTNESS_RANK_1) ? FERAL_SWIFTNESS_RANK_1 : 0;
}
