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

#include "spells/classes/druid/feral/LeaderOfThePack.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    constexpr uint32 LEADER_OF_THE_PACK = 17007;
    /// The aura a druid with the talent holds in Cat and Bear Form; its second effect is the heal's percent.
    constexpr uint32 LEADER_OF_THE_PACK_AURA = 24932;
    constexpr uint32 LEADER_OF_THE_PACK_HEAL = 34299;
    constexpr uint32 LEADER_OF_THE_PACK_MANA = 68285;

    typedef SpellHandlerOutcome<bool> CheckOutcome;
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Melee hits of Cat and Bear Form, the critical ones: white swings, abilities and Fury Swipes. A bleed's tick is
    /// no melee hit and never reaches this.
    CheckOutcome CriticalStrikeOfTheForm(CheckProcContext& ctx)
    {
        return CheckOutcome::Return(Druid::IsCriticalStrikeOfTheForm(ctx.owner.GetShapeshiftForm(), ctx.procEx));
    }

    /// The row's cooldown is kept on the heal and gates both: the mana is given only with the heal and keeps none of
    /// its own. The talent's first effect is the mana's percent.
    ProcOutcome HealAndGiveMana(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        SpellAuraHolder* pack = ctx.caster.Auras().GetSpellAuraHolder(LEADER_OF_THE_PACK_AURA);
        if (!pack)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 heal[MAX_EFFECT_INDEX] = {};
        heal[EFFECT_INDEX_0] = Druid::PercentOf(ctx.caster.GetMaxHealth(), AuraHandle(*pack).Amount(EFFECT_INDEX_1));
        if (!ctx.CastTriggered(ctx.caster, LEADER_OF_THE_PACK_HEAL, heal))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 mana[MAX_EFFECT_INDEX] = {};
        mana[EFFECT_INDEX_0] = Druid::PercentOf(ctx.caster.GetMaxPower(POWER_MANA), ctx.triggerAmount);
        ctx.CastTriggeredFrom(ctx.caster, ctx.caster, LEADER_OF_THE_PACK_MANA, mana);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Druid::RegisterLeaderOfThePack(SpellHandlerRegistry& registry)
{
    RegisterScript<CheckProcHook>(registry, LEADER_OF_THE_PACK, &CriticalStrikeOfTheForm);
    RegisterScript<OnProcHook>(registry, LEADER_OF_THE_PACK, &HealAndGiveMana);
    return 2;
}

bool Druid::IsFeralForm(ShapeshiftForm form)
{
    return form == FORM_CAT || form == FORM_BEAR;
}

bool Druid::IsCriticalStrikeOfTheForm(ShapeshiftForm form, uint32 procEx)
{
    return IsFeralForm(form) && (procEx & PROC_EX_CRITICAL_HIT) != 0;
}

int32 Druid::PercentOf(uint32 maximum, int32 percent)
{
    return int32(int64(maximum) * percent / 100);
}
