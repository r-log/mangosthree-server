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

#include "spells/classes/hunter/pets/BasicAttacks.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "spells/classes/hunter/Hunter.h"
#include "spells/classes/hunter/beast_mastery/CobraStrikes.h"
#include "spells/classes/hunter/marksmanship/SicEm.h"
#include "spells/classes/hunter/pets/OwnerPowerShare.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/PowerCostHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Bite, Claw and Smack.
    constexpr uint32 BASIC_ATTACKS[] = { 16827, 17253, 49966 };

    /// Their share of the hunter's ranged attack power: 0.40 x 0.20.
    constexpr float BASIC_ATTACK_SHARE = 0.08f;

    /// The focus from which Wild Hunt works, as its text gives it.
    constexpr uint32 WILD_HUNT_FOCUS = 50;

    /// The effect `eff` of the Wild Hunt rank the pet knows, 0 when it knows none. Its effects are no auras, so the pet
    /// is asked for the spell: effect 0 is the damage percent, effect 1 the cost percent.
    int32 WildHuntTalent(Unit const& pet, SpellEffectIndex eff)
    {
        for (uint32 rank : { 62762u, 62758u })
        {
            if (pet.HasSpell(rank))
            {
                SpellEntry const* spell = sSpellStore.LookupEntry(rank);
                return spell ? spell->CalculateSimpleValue(eff) : 0;
            }
        }
        return 0;
    }

    SpellHandlerOutcome<void> Cost(PowerCostContext& ctx)
    {
        if (Hunter::HunterOfPet(ctx.caster))
        {
            ctx.cost = Hunter::WildHuntCost(ctx.cost, ctx.spell.GetManaCost(), ctx.caster.GetPower(POWER_FOCUS),
                                            WildHuntTalent(ctx.caster, EFFECT_INDEX_1));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The share of the hunter's power first, then Wild Hunt on the whole. The focus before the cast is what the pet
    /// holds now and what the cast took.
    SpellHandlerOutcome<void> Value(EffectValueContext& ctx)
    {
        Unit* hunter = Hunter::HunterOfPet(ctx.caster);
        if (!hunter)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.value += Hunter::PetPowerPart(BASIC_ATTACK_SHARE, ctx.caster, *hunter);
        int32 const percent = Hunter::WildHuntPercent(ctx.caster.GetPower(POWER_FOCUS) + ctx.PowerCost(),
                                                      WildHuntTalent(ctx.caster, EFFECT_INDEX_0));
        ctx.value = ctx.value * (100 + percent) / 100;
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Spiked Collar.
    SpellHandlerOutcome<void> Done(DamageDoneContext& ctx)
    {
        if (Hunter::HunterOfPet(ctx.caster))
        {
            int32 const percent = Hunter::HeldRankAmount(ctx.caster, { 53184, 53183, 53182 }, EFFECT_INDEX_0);
            ctx.doneTotalMod *= (100.0f + float(percent)) / 100.0f;
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// A Basic Attack has gone off, whatever its result: what each of the hunter's talents spends on it, one line a
    /// talent.
    SpellHandlerOutcome<void> Finished(AfterCastContext& ctx)
    {
        if (Unit* hunter = Hunter::HunterOfPet(ctx.caster))
        {
            Hunter::SpendSicEm(*hunter);
            Hunter::SpendCobraStrike(*hunter);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::RegisterBasicAttacks(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterRanks<EffectValueHook>(registry, BASIC_ATTACKS, &Value);
    rows += RegisterRanks<PowerCostHook>(registry, BASIC_ATTACKS, &Cost);
    rows += RegisterRanks<DamageDoneHook>(registry, BASIC_ATTACKS, &Done);
    rows += RegisterRanks<AfterCastHook>(registry, BASIC_ATTACKS, &Finished);
    return rows;
}

int32 Hunter::WildHuntPercent(uint32 focusBefore, int32 talentPercent)
{
    return focusBefore >= WILD_HUNT_FOCUS ? talentPercent : 0;
}

uint32 Hunter::WildHuntCost(uint32 cost, uint32 base, uint32 focus, int32 talentPercent)
{
    // an attack that costs nothing (Owl's Focus, "no Focus") stays free; to the nearest: 25 focus and half of it are 38
    return cost && focus >= WILD_HUNT_FOCUS ? cost + (base * uint32(talentPercent) + 50) / 100 : cost;
}
