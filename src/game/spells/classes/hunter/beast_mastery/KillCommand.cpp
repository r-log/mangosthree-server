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

/**
 * @file KillCommand.cpp
 * @brief Kill Command: the pet strikes its target for its own roll and a share of the hunter's ranged attack power.
 *
 * The blow is the pet's own cast, so the pet's percents, hit table and critical chance apply to it.
 */

#include "spells/classes/hunter/beast_mastery/KillCommand.h"
#include "spells/classes/hunter/Hunter.h"
#include "spells/classes/hunter/marksmanship/ResistanceIsFutile.h"
#include "spells/classes/hunter/pets/OwnerPowerShare.h"
#include "data/dbc/DBCStructure.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const KILL_COMMAND = 34026;                  ///< the hunter's command
    uint32 const KILL_COMMAND_HIT = 83381;              ///< the pet's blow
    uint32 const EXPLOITED_WEAKNESS_BONUS = 37483;      ///< the set bonus that gives Exploited Weakness
    uint32 const EXPLOITED_WEAKNESS = 37482;
    float const KILL_COMMAND_REACH = 5.0f;              ///< yards from the pet to its victim, combat reaches apart

    /// The share of the hunter's ranged attack power in the blow, from the damage formula of the spell's own text
    /// (SpellDescriptionVariables.dbc, row 219).
    double const KILL_COMMAND_RANGED_POWER_SHARE = 0.516;

    /// Refuses the cast when the pet cannot strike; it is asked before the focus and the cooldown are taken.
    SpellHandlerOutcome<SpellCastResult> MayCommand(CheckCastContext& ctx)
    {
        Pet* pet = ctx.caster.GetPet();
        bool const hasPet = pet && pet->IsAlive();
        Unit const* victim = hasPet ? pet->getVictim() : NULL;
        bool const hasVictim = victim && victim->IsAlive();
        // the combat reach, as melee takes it: a large boss holds the pet far outside its bounding radius
        bool const inReach = hasVictim && CombatDistanceBetween(*pet, *victim, false) <= KILL_COMMAND_REACH;
        bool const canAct = hasPet && Hunter::PetCanAct(*pet);
        return SpellHandlerOutcome<SpellCastResult>::Return(
                   Hunter::KillCommandRefusal(hasPet, hasVictim, inReach, canAct));
    }

    /// The second effect, on the pet, names the blow; the first is an empty one on the hunter.
    SpellHandlerOutcome<void> Command(DummyEffectContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_1 && ctx.target)
        {
            Unit* victim = ctx.target->getVictim();
            if (victim && victim->IsAlive())
            {
                // the pet's own cast, with no other original caster
                ctx.target->CastSpell(victim, uint32(ctx.value), true);
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// The pet's own attack power has no part in the blow; its percents, critical and the armour follow.
    SpellHandlerOutcome<void> BlowValue(EffectValueContext& ctx)
    {
        Unit* hunter = Hunter::HunterOfPet(ctx.caster);
        if (hunter && ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.value = Hunter::KillCommandValue(ctx.value, hunter->GetTotalAttackPowerValue(RANGED_ATTACK));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Improved Kill Command.
    SpellHandlerOutcome<void> BlowCritical(CritChanceContext& ctx)
    {
        if (Unit* hunter = Hunter::HunterOfPet(ctx.caster))
        {
            ctx.critChance += float(Hunter::HeldRankAmount(*hunter, { 35030, 35029 }, EFFECT_INDEX_0));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> Finished(AfterCastContext& ctx)
    {
        Hunter::RefundKillCommand(ctx.caster, ctx.PowerCost());
        if (ctx.caster.Auras().HasAura(EXPLOITED_WEAKNESS_BONUS))
        {
            ctx.caster.CastSpell(&ctx.caster, EXPLOITED_WEAKNESS, true);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Hunter::PetCanAct(Pet const& pet)
{
    return !pet.CannotReact() && !pet.LostControl() && !pet.IsCharmed() &&
           !pet.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED);
}

SpellCastResult Hunter::KillCommandRefusal(bool hasPet, bool hasVictim, bool inReach, bool canAct)
{
    if (!hasPet)
    {
        return SPELL_FAILED_NO_PET;
    }
    if (!hasVictim)
    {
        return SPELL_FAILED_BAD_IMPLICIT_TARGETS;
    }
    if (!inReach)
    {
        return SPELL_FAILED_OUT_OF_RANGE;
    }
    return canAct ? SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
}

int32 Hunter::KillCommandValue(int32 roll, float rangedPower)
{
    return roll + int32(KILL_COMMAND_RANGED_POWER_SHARE * rangedPower);
}

uint32 Hunter::RegisterKillCommand(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<CheckCastHook>(registry, KILL_COMMAND, &MayCommand) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, KILL_COMMAND, &Command) ? 1 : 0;
    rows += RegisterScript<EffectValueHook>(registry, KILL_COMMAND_HIT, &BlowValue) ? 1 : 0;
    rows += RegisterScript<CritChanceHook>(registry, KILL_COMMAND_HIT, &BlowCritical) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, KILL_COMMAND, &Finished) ? 1 : 0;
    return rows;
}
