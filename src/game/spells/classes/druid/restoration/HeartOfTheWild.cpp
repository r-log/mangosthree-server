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

#include "spells/classes/druid/restoration/HeartOfTheWild.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AttackPowerHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const CAT_FORM = 768;
    uint32 const BEAR_FORM_PASSIVE = 1178;      ///< what Bear Form casts beside it; its effect 1 is the stamina

    /// The client's value of effect `eff` of the rank of Heart of the Wild that `unit` holds; 0 when it holds none.
    int32 TalentPercent(Unit const& unit, SpellEffectIndex eff)
    {
        for (uint32 const rank : Druid::HEART_OF_THE_WILD)
        {
            if (unit.Auras().HasAura(rank))
            {
                SpellEntry const* spell = sSpellStore.LookupEntry(rank);
                return spell ? spell->CalculateSimpleValue(eff) : 0;
            }
        }
        return 0;
    }

    /// 768: effect 1 of the rank is the attack power percent.
    SpellHandlerOutcome<void> CatAttackPower(AttackPowerContext& ctx)
    {
        ctx.factor *= 1.0f + float(TalentPercent(ctx.unit, EFFECT_INDEX_1)) / 100.0f;
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 1178: effect 2 of the rank is the stamina percent.
    SpellHandlerOutcome<void> BearPassiveAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_1)
        {
            ctx.amount = Druid::BearStamina(ctx.amount, TalentPercent(ctx.target, EFFECT_INDEX_2));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The form worn takes the rank the druid holds now: Bear Form's passive is given its amount again, which keeps
    /// his share of health, and Cat Form's attack power is reckoned again.
    void FollowTalent(Unit& druid)
    {
        if (druid.GetShapeshiftForm() == FORM_CAT)
        {
            druid.UpdateAttackPowerAndDamage();
            return;
        }
        SpellAuraHolder* holder = druid.Auras().GetSpellAuraHolder(BEAR_FORM_PASSIVE);
        SpellEntry const* passive = sSpellStore.LookupEntry(BEAR_FORM_PASSIVE);
        if (holder && passive)
        {
            AuraHandle(*holder).ChangeAmount(EFFECT_INDEX_1,
                Druid::BearStamina(passive->CalculateSimpleValue(EFFECT_INDEX_1),
                                   TalentPercent(druid, EFFECT_INDEX_2)));
        }
    }

    /// A rank put on him: learned in a form, or loaded after the saved form was put on.
    SpellHandlerOutcome<void> TalentApplied(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            FollowTalent(ctx.target);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// A rank taken off him (a talent reset, or the rank below a new one).
    SpellHandlerOutcome<void> TalentRemoved(AuraRemoveContext& ctx)
    {
        FollowTalent(ctx.target);
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Druid::BearStamina(int32 formPercent, int32 talentPercent)
{
    return ((100 + formPercent) * (100 + talentPercent) - 10000 + 50) / 100;
}

uint32 Druid::RegisterHeartOfTheWild(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    RegisterScript<AttackPowerHook>(registry, CAT_FORM, &CatAttackPower);
    RegisterScript<AuraAmountHook>(registry, BEAR_FORM_PASSIVE, &BearPassiveAmount);
    rows += 2;
    rows += RegisterRanks<AuraApplyHook>(registry, HEART_OF_THE_WILD, &TalentApplied);
    rows += RegisterRanks<AuraRemoveHook>(registry, HEART_OF_THE_WILD, &TalentRemoved);
    return rows;
}
