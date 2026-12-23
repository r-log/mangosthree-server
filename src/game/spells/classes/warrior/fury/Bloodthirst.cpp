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

#include "spells/classes/warrior/fury/Bloodthirst.h"
#include "spells/SpellModMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The effects of Bloodthirst (23881): the school damage and the dummy that carries the buff's amount.
    SpellEffectIndex const DAMAGE_EFFECT = EFFECT_INDEX_0;
    SpellEffectIndex const AMOUNT_EFFECT = EFFECT_INDEX_1;

    /// 23881, its first effect: the percent the effect holds is the share of the caster's attack power the hit deals.
    SpellHandlerOutcome<void> BloodthirstEffect(EffectValueContext& ctx)
    {
        if (ctx.effIndex == DAMAGE_EFFECT)
        {
            ctx.value = Warrior::BloodthirstValue(ctx.value, ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 23881, its second effect: the caster casts the buff 23885 at himself, the effect's value (500, 700 with Glyph of
    /// Bloody Healing) as the buff's first effect. The effect ends; the first effect is not this row's.
    SpellHandlerOutcome<void> BloodthirstDummy(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != AMOUNT_EFFECT)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const points[MAX_EFFECT_INDEX] = { ctx.value, 0, 0 };
        ctx.CastTriggered(ctx.caster, Warrior::BLOODTHIRST_BUFF, points);
        return SpellHandlerOutcome<void>::Return();
    }

    /// 23885, the check of its proc: the Bloodthirst that put the buff on him is ready to proc before its own hit's
    /// events run, and the buff takes none of them; every other event passes with Continue, so the engine's own test of
    /// the event's kind (a damaging hit or a white swing that lands) still decides.
    SpellHandlerOutcome<bool> BloodthirstBuffCheck(CheckProcContext& ctx)
    {
        if (!Warrior::BloodthirstBuffProcsFrom(ctx.procSpell ? ctx.procSpell->ID : 0))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    /// 23885, the proc of its first effect: the heal of one charge, his damage operation of 23880 once (Field
    /// Dressing's +20%), then 23880 cast at him with the heal as its amount. The proc is done: the engine drops the
    /// charge, and the generic trigger of the aura (which would cast 23880 with its own 30) is not run.
    ProcOutcome BloodthirstBuffProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != DAMAGE_EFFECT)
        {
            return ProcOutcome::Continue();
        }
        int32 heal = Warrior::BloodthirstHeal(ctx.caster.GetMaxHealth(), ctx.triggerAmount);
        if (SpellModMgr* mods = ctx.caster.GetSpellMods())
        {
            mods->ApplySpellMod(Warrior::BLOODTHIRST_HEAL, SPELLMOD_DAMAGE, heal);
        }
        if (heal > 0)
        {
            int32 const points[MAX_EFFECT_INDEX] = { heal, 0, 0 };
            ctx.CastTriggered(ctx.caster, Warrior::BLOODTHIRST_HEAL, points);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Warrior::RegisterBloodthirst(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<EffectValueHook>(registry, BLOODTHIRST, &BloodthirstEffect) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, BLOODTHIRST, &BloodthirstDummy) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, BLOODTHIRST_BUFF, &BloodthirstBuffCheck) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, BLOODTHIRST_BUFF, &BloodthirstBuffProc) ? 1 : 0;
    return rows;
}

int32 Warrior::BloodthirstValue(int32 percent, float attackPower)
{
    if (percent <= 0 || attackPower <= 0.0f)
    {
        return 0;
    }
    return int32(float(percent) * attackPower / 100.0f);
}

int32 Warrior::BloodthirstHeal(uint32 maxHealth, int32 amount)
{
    if (amount <= 0)
    {
        return 0;
    }
    return int32(uint64(maxHealth) * uint64(amount) / BLOODTHIRST_HEAL_DIVISOR);
}

bool Warrior::BloodthirstBuffProcsFrom(uint32 spellId)
{
    return spellId != BLOODTHIRST;
}
