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

#include "spells/classes/druid/feral/Stampede.h"
#include "spells/classes/shared/FreeCast.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const STAMPEDE_RANK_1 = 78892;
    uint32 const STAMPEDE_RANK_2 = 78893;
    uint32 const STRIKE_RANK_1 = 81021;
    uint32 const STRIKE_RANK_2 = 81022;
    uint32 const HASTE_RANK_1 = 81016;
    uint32 const HASTE_RANK_2 = 81017;
    uint32 const MARKER = 109881;                   ///< the caster aura Ravage! (81170) asks for
    uint32 const FERAL_CHARGE_CAT = 49376;
    uint32 const FERAL_CHARGE_BEAR = 16979;
    uint32 const TIGERS_FURY = 5217;
    uint32 const TIER_13_FOUR_PIECES = 105735;

    typedef SpellHandlerOutcome<void> Outcome;

    uint32 HeldStampede(Unit const& unit)
    {
        return Druid::HeldRank(unit, { STAMPEDE_RANK_2, STAMPEDE_RANK_1 });
    }

    /// The strike buff of his rank and the marker; nothing without the talent. The buff goes first: putting it on
    /// again takes the old one off, and that takes the marker with it.
    void GrantStrike(AfterCastContext& ctx)
    {
        uint32 const strike = Druid::StampedeStrike(HeldStampede(ctx.caster));
        if (strike)
        {
            ctx.CastTriggered(ctx.caster, strike);
            ctx.CastTriggered(ctx.caster, MARKER);
        }
    }

    Outcome CatCharged(AfterCastContext& ctx)
    {
        GrantStrike(ctx);
        return Outcome::Continue();
    }

    Outcome BearCharged(AfterCastContext& ctx)
    {
        uint32 const haste = Druid::StampedeHaste(HeldStampede(ctx.caster));
        if (haste)
        {
            ctx.CastTriggered(ctx.caster, haste);
        }
        return Outcome::Continue();
    }

    /// Four pieces of tier 13: Tiger's Fury triggers the talent as Feral Charge (Cat) does.
    Outcome TigersFuryCast(AfterCastContext& ctx)
    {
        if (ctx.caster.Auras().HasAura(TIER_13_FOUR_PIECES))
        {
            GrantStrike(ctx);
        }
        return Outcome::Continue();
    }

    /// The buffs' one charge is for Ravage!, but a spell without class options (a trinket's proc) passes their class
    /// mask. A refused event spends nothing; every other goes on to the engine's own tests.
    SpellHandlerOutcome<bool> KeepTheStrike(CheckProcContext& ctx)
    {
        if (!Shared::FreeCastSpendsOn(ctx.procSpell))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    /// The marker lasts longer than the buff and goes with it, however the buff ends.
    Outcome StrikeRemoved(AuraRemoveContext& ctx)
    {
        ctx.RemoveAura(ctx.target, MARKER);
        return Outcome::Continue();
    }
}

uint32 Druid::StampedeStrike(uint32 rank)
{
    return rank == STAMPEDE_RANK_1 ? STRIKE_RANK_1 : rank == STAMPEDE_RANK_2 ? STRIKE_RANK_2 : 0;
}

uint32 Druid::StampedeHaste(uint32 rank)
{
    return rank == STAMPEDE_RANK_1 ? HASTE_RANK_1 : rank == STAMPEDE_RANK_2 ? HASTE_RANK_2 : 0;
}

uint32 Druid::RegisterStampede(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AfterCastHook>(registry, FERAL_CHARGE_CAT, &CatCharged) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, FERAL_CHARGE_BEAR, &BearCharged) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, TIGERS_FURY, &TigersFuryCast) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, STRIKE_RANK_1, &StrikeRemoved) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, STRIKE_RANK_2, &StrikeRemoved) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, STRIKE_RANK_1, &KeepTheStrike) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, STRIKE_RANK_2, &KeepTheStrike) ? 1 : 0;
    return rows;
}
