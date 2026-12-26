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

#include "spells/classes/druid/feral/SavageDefense.h"
#include "combat/ForcedProcRoll.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "spells/classes/shared/Mastery.h"

#include <algorithm>
#include <limits>

namespace
{
    constexpr uint32 SAVAGE_DEFENSE = 62600;
    constexpr uint32 SAVAGE_DEFENSE_SHIELD = 62606;
    constexpr uint32 SAVAGE_DEFENDER = 77494;           ///< the Feral bear's mastery
    constexpr uint32 SET_SAVAGE_DEFENSE = 105725;       ///< tier 13, two pieces
    constexpr uint32 PULVERIZE_BUFF = 80951;
    constexpr uint32 MANGLE_BEAR = 33878;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The passive's first effect: on a critical strike, at the chance of its second effect, a shield of the first
    /// effect's percent of his attack power, raised by the mastery. With tier 13's two pieces and Pulverize's buff up a
    /// critical Mangle (Bear) takes the set's chance instead. The client data holds the passive in Bear Form only.
    /// The world database's row of the passive must hold no chance of its own, or the engine rolls it first and this
    /// script rolls again.
    ProcOutcome RaiseShield(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        SpellAuraHolder* set = ctx.caster.Auras().GetSpellAuraHolder(SET_SAVAGE_DEFENSE);
        int32 const chance = Druid::SavageDefenseChance(
            ctx.aura.Amount(EFFECT_INDEX_1), ctx.caster.Auras().HasAura(PULVERIZE_BUFF),
            ctx.procSpell && ctx.procSpell->ID == MANGLE_BEAR, set ? AuraHandle(*set).Amount(EFFECT_INDEX_0) : 0);
        if (!Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), SAVAGE_DEFENSE, float(chance)))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const absorb = Druid::SavageDefenseAbsorb(
            ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK), ctx.triggerAmount,
            Shared::MasteryPercent(ctx.caster, SAVAGE_DEFENDER, EFFECT_INDEX_0));
        // a base point of 0 would keep the spell's own value
        if (absorb <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_OK);
        }
        if (SpellAuraHolder* held = ctx.caster.Auras().GetSpellAuraHolder(SAVAGE_DEFENSE_SHIELD))
        {
            if (!Druid::ReplacesShield(absorb, AuraHandle(*held).Amount(EFFECT_INDEX_0)))
            {
                return ProcOutcome::Return(SPELL_AURA_PROC_OK);
            }
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { absorb, 0, 0 };
        ctx.CastTriggeredFrom(ctx.caster, ctx.caster, SAVAGE_DEFENSE_SHIELD, basePoints);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Druid::RegisterSavageDefense(SpellHandlerRegistry& registry)
{
    uint32 const ids[] = { SAVAGE_DEFENSE };
    return RegisterRanks<OnProcHook>(registry, ids, &RaiseShield);
}

bool Druid::ReplacesShield(int32 newAbsorb, int32 restOfOld)
{
    return newAbsorb >= restOfOld;
}

int32 Druid::SavageDefenseAbsorb(float attackPower, int32 percent, float masteryPercent)
{
    double const absorb = double(attackPower) * percent * (100.0 + masteryPercent) / 10000.0;
    return int32(std::min(std::max(absorb, 0.0), double(std::numeric_limits<int32>::max())));
}

int32 Druid::SavageDefenseChance(int32 clientChance, bool pulverizeUp, bool mangleBear, int32 setChance)
{
    return setChance > 0 && pulverizeUp && mangleBear ? setChance : clientChance;
}
