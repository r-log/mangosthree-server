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

#include "spells/classes/druid/restoration/MasterShapeshifter.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The buffs and the healing of the context's target set for the form he wears now and the talent he holds. The
    /// talent's holder stays on him in every form; its healing is 0 where the exclude mask leaves the form out.
    template <class Context>
    void Sync(Context& ctx)
    {
        Unit& druid = ctx.target;
        ShapeshiftForm const form = druid.GetShapeshiftForm();
        SpellAuraHolder* const talent = druid.Auras().GetSpellAuraHolder(Druid::MASTER_SHAPESHIFTER);
        SpellEntry const* const spell = sSpellStore.LookupEntry(Druid::MASTER_SHAPESHIFTER);
        uint32 const wanted = talent && spell ? Druid::MasterShapeshifterBuff(form) : 0;

        for (uint32 const buff : Druid::MASTER_SHAPESHIFTER_BUFFS)
        {
            if (buff != wanted)
            {
                ctx.RemoveAura(druid, buff);
            }
        }
        if (!talent || !spell)
        {
            return;
        }

        // the talent's value, never the holder's amount, which is 0 in a form
        int32 const amount = spell->CalculateSimpleValue(EFFECT_INDEX_0);
        if (wanted && !druid.Auras().HasAura(wanted))
        {
            int32 const points[MAX_EFFECT_INDEX] = { amount, 0, 0 };
            ctx.CastTriggered(druid, wanted, points);
        }
        AuraHandle(*talent).ChangeAmount(EFFECT_INDEX_0,
                                         Druid::ExcludedIn(spell->GetStancesNot(), form) ? 0 : amount);
    }

    SpellHandlerOutcome<void> TalentApplied(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            Sync(ctx);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The talent lost: its holder is already off him, so the buffs go.
    SpellHandlerOutcome<void> TalentRemoved(AuraRemoveContext& ctx)
    {
        Sync(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::MasterShapeshifterBuff(ShapeshiftForm form)
{
    switch (form)
    {
        case FORM_BEAR:    return MASTER_SHAPESHIFTER_BUFFS[0];
        case FORM_CAT:     return MASTER_SHAPESHIFTER_BUFFS[1];
        case FORM_MOONKIN: return MASTER_SHAPESHIFTER_BUFFS[2];
        default:           return 0;
    }
}

bool Druid::ExcludedIn(uint32 excludeMask, ShapeshiftForm form)
{
    return form != FORM_NONE && (excludeMask & (1u << (form - 1))) != 0;
}

void Druid::EnterFormAsMasterShapeshifter(AuraApplyContext& ctx, ShapeshiftForm /*form*/)
{
    Sync(ctx);
}

void Druid::LeaveFormAsMasterShapeshifter(AuraRemoveContext& ctx, ShapeshiftForm /*form*/)
{
    Sync(ctx);
}

uint32 Druid::RegisterMasterShapeshifter(SpellHandlerRegistry& registry)
{
    RegisterScript<AuraApplyHook>(registry, MASTER_SHAPESHIFTER, &TalentApplied);
    RegisterScript<AuraRemoveHook>(registry, MASTER_SHAPESHIFTER, &TalentRemoved);
    return 2;
}
