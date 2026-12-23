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

#include "spells/classes/shaman/elemental/ElementalFocus.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Elemental Focus, and the Clearcasting it triggers.
    uint32 const ELEMENTAL_FOCUS = 16164;
    uint32 const CLEARCASTING = 16246;

    /// Elemental Oath, ranks 1 and 2: the percent each holds is its effect 1's.
    uint32 const ELEMENTAL_OATH_RANK_ONE = 51466;
    uint32 const ELEMENTAL_OATH_RANK_TWO = 51470;

    /// The overload copies of Lightning Bolt, Chain Lightning and Lava Burst: they never give Clearcasting.
    uint32 const LIGHTNING_BOLT_OVERLOAD = 45284;
    uint32 const CHAIN_LIGHTNING_OVERLOAD = 45297;
    uint32 const LAVA_BURST_OVERLOAD = 77451;

    /// The percent the rank `rank` of Elemental Oath holds in its effect 1; 0 when the spell is not in the client's data.
    int32 OathPoints(uint32 rank)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(rank);
        return spell ? spell->CalculateSimpleValue(EFFECT_INDEX_1) : 0;
    }

    /// 16246: a charge falls only at the end of a cast of a spell the cost modifier (effect 0) makes cheaper, one for
    /// each cast; every other event is refused. A spell with no cost, a spell outside the mask and a hit leave the
    /// charges as they are (on the engine's own path the cast end of a spell with no class options, or of a tick with no
    /// cost inside effect 0's mask, spends one). The row answers Continue for what it admits, so the engine's own checks still run.
    SpellHandlerOutcome<bool> ClearcastingCheck(CheckProcContext& ctx)
    {
        bool const castEnd = (ctx.procEx & PROC_EX_CAST_END) != 0;
        bool const costReduced = castEnd && ctx.procSpell && IsCostReducedByModifier(&ctx.spell, EFFECT_INDEX_0, ctx.procSpell);
        if (Shaman::ClearcastingSpends(castEnd, costReduced))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }

    /// 16246 effects 1 and 2: the amount is the percent of the Elemental Oath rank the shaman holds as his own talent, 0
    /// with none. A raid member's holder of another shaman's Oath (its effect 0 is a raid aura) gives nothing.
    SpellHandlerOutcome<void> ClearcastingAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1 && ctx.effIndex != EFFECT_INDEX_2)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.amount = Shaman::ElementalOathBonus(Shaman::HoldsOwnOath(ctx.target, ELEMENTAL_OATH_RANK_ONE),
                                                Shaman::HoldsOwnOath(ctx.target, ELEMENTAL_OATH_RANK_TWO),
                                                OathPoints(ELEMENTAL_OATH_RANK_ONE), OathPoints(ELEMENTAL_OATH_RANK_TWO));
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 16164: the overload copies are refused; every other event goes on to the engine's row of the talent.
    SpellHandlerOutcome<bool> ElementalFocusCheck(CheckProcContext& ctx)
    {
        if (!Shaman::ElementalFocusProcs(ctx.procSpell ? ctx.procSpell->ID : 0))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

uint32 Shaman::RegisterElementalFocus(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<CheckProcHook>(registry, CLEARCASTING, &ClearcastingCheck) ? 1 : 0;
    rows += RegisterScript<AuraAmountHook>(registry, CLEARCASTING, &ClearcastingAmount) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, ELEMENTAL_FOCUS, &ElementalFocusCheck) ? 1 : 0;
    return rows;
}

bool Shaman::ClearcastingSpends(bool castEnd, bool costReduced)
{
    return castEnd && costReduced;
}

int32 Shaman::ElementalOathBonus(bool rank1, bool rank2, int32 pointsOne, int32 pointsTwo)
{
    return rank2 ? pointsTwo : rank1 ? pointsOne : 0;
}

bool Shaman::HoldsOwnOath(Unit const& shaman, uint32 rank)
{
    return shaman.Auras().GetSpellAuraHolder(rank, shaman.GetObjectGuid()) != NULL;
}

bool Shaman::ElementalFocusProcs(uint32 procSpell)
{
    return procSpell != LIGHTNING_BOLT_OVERLOAD && procSpell != CHAIN_LIGHTNING_OVERLOAD && procSpell != LAVA_BURST_OVERLOAD;
}
