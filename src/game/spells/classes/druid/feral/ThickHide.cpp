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

#include "spells/classes/druid/feral/ThickHide.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The percent of the highest rank of Thick Hide `unit` holds; 0 when it holds none.
    int32 HeldArmor(Unit const& unit)
    {
        for (uint32 const rank : Druid::THICK_HIDE)
        {
            if (unit.Auras().HasAura(rank))
            {
                return Druid::ThickHideArmor(rank);
            }
        }
        return 0;
    }

    /// 62069 on the context's target as his form and his rank ask: cast when missing, cast anew when it holds another
    /// rank's percent, taken off outside Bear Form and without the talent.
    template <class Context>
    void Sync(Context& ctx)
    {
        Unit& druid = ctx.target;
        int32 const amount = druid.GetShapeshiftForm() == FORM_BEAR ? HeldArmor(druid) : 0;
        SpellAuraHolder* const holder = druid.Auras().GetSpellAuraHolder(Druid::THICK_HIDE_BEAR);
        if (holder && AuraHandle(*holder).Amount(EFFECT_INDEX_0) == amount)
        {
            return;
        }
        ctx.RemoveAura(druid, Druid::THICK_HIDE_BEAR);
        if (amount)
        {
            int32 const points[MAX_EFFECT_INDEX] = { amount, 0, 0 };
            ctx.CastTriggered(druid, Druid::THICK_HIDE_BEAR, points);
        }
    }

    SpellHandlerOutcome<void> RankApplied(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            Sync(ctx);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// A rank lost: its holder is already off him.
    SpellHandlerOutcome<void> RankRemoved(AuraRemoveContext& ctx)
    {
        Sync(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Druid::ThickHideArmor(uint32 rank)
{
    SpellEntry const* const spell = sSpellStore.LookupEntry(rank);
    return spell ? spell->CalculateSimpleValue(EFFECT_INDEX_1) : 0;
}

void Druid::EnterFormWithThickHide(AuraApplyContext& ctx, ShapeshiftForm /*form*/)
{
    Sync(ctx);
}

void Druid::LeaveFormWithThickHide(AuraRemoveContext& ctx, ShapeshiftForm /*form*/)
{
    Sync(ctx);
}

uint32 Druid::RegisterThickHide(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<AuraApplyHook>(registry, THICK_HIDE, &RankApplied);
    rows += RegisterRanks<AuraRemoveHook>(registry, THICK_HIDE, &RankRemoved);
    return rows;
}
