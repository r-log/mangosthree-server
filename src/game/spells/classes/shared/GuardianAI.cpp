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

#include "spells/classes/shared/GuardianAI.h"
#include "combat/PetOwnerShare.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/unit/CharmInfo.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "maps/Map.h"

namespace
{
    /// The client passive whose first effect is a chance to crit (aura 290) with no amount of its own.
    uint32 const CRIT_CARRIER = 110474;
}

uint32 Shared::RegisterGuardianAI(SpellHandlerRegistry& /*registry*/)
{
    return 0;
}

int Shared::AssistGuardianPermit(bool isPet, uint32 entry, uint32 guardianEntry)
{
    return isPet && entry == guardianEntry ? PERMIT_BASE_SPECIAL : PERMIT_BASE_NO;
}

float Shared::SwingDamage(float weapon, int32 attackPower, uint32 swingMs)
{
    float const power = attackPower > 0 ? float(attackPower) : 0.0f;
    return weapon + power / 14.0f * (float(swingMs) / 1000.0f);
}

bool Shared::AssistTakesOwnersVictim(bool hasVictim, bool ownerHasTarget, bool heldByBar)
{
    return !hasVictim && ownerHasTarget && !heldByBar;
}

void Shared::AssistGuardianAI::Apply(Pet& guardian, GuardianNumbers const& numbers)
{
    guardian.SetCreateHealth(numbers.health);
    guardian.SetMaxHealth(numbers.health);
    guardian.SetHealth(numbers.health);

    if (numbers.mana)
    {
        // the create value alone holds it: a base modifier left from the summon would add to it at a stat change
        guardian.SetModifierValue(UNIT_MOD_MANA, BASE_VALUE, 0.0f);
        guardian.SetCreateMana(numbers.mana);
        guardian.SetMaxPower(POWER_MANA, int32(numbers.mana));
        guardian.SetPower(POWER_MANA, int32(numbers.mana));
    }

    ApplySwing(guardian, numbers);

    guardian.SetBonusDamage(numbers.bonusDamage);
}

void Shared::AssistGuardianAI::ApplySwing(Pet& guardian, GuardianNumbers const& numbers)
{
    // the swing: the weapon, the attack power and the damage fields a creature's melee reads, as Pet::UpdateDamagePhysical
    // would write them for a Pet that modifies its stats
    guardian.SetPowerSwing(numbers.PowerSwingMs());
    guardian.SetAttackTime(BASE_ATTACK, numbers.swingMs);
    guardian.SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, numbers.weaponMin);
    guardian.SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, numbers.weaponMax);
    guardian.SetInt32Value(UNIT_FIELD_ATTACK_POWER, numbers.attackPower);
    guardian.SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
    guardian.SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0.0f);
    guardian.SetStatFloatValue(UNIT_FIELD_MINDAMAGE,
                               SwingDamage(numbers.weaponMin, numbers.attackPower, numbers.PowerSwingMs()));
    guardian.SetStatFloatValue(UNIT_FIELD_MAXDAMAGE,
                               SwingDamage(numbers.weaponMax, numbers.attackPower, numbers.PowerSwingMs()));
    // the damage auras it already holds, which the two writes above leave out
    if (guardian.CanModifyStats())
    {
        guardian.UpdateDamagePhysical(BASE_ATTACK);
    }
}

void Shared::AssistGuardianAI::FollowOwnersHasteAndCrit(Pet& guardian, Unit const& owner, uint32 plainSwingMs,
                                                        float crit)
{
    uint32 const swingMs = uint32(float(plainSwingMs) * Combat::SummonHasteFactor(guardian, owner) + 0.5f);
    guardian.SetAttackTime(BASE_ATTACK, swingMs);

    int32 const amount = int32(crit);
    if (amount != m_crit || !guardian.Auras().HasAura(CRIT_CARRIER))
    {
        m_crit = amount;
        guardian.Auras().RemoveAurasDueToSpell(CRIT_CARRIER);
        guardian.CastCustomSpell(&guardian, CRIT_CARRIER, &amount, NULL, NULL, true);
    }
}

Pet* Shared::AssistGuardianAI::Guardian() const
{
    return m_creature->GetMap()->GetPet(m_creature->GetObjectGuid());
}

void Shared::AssistGuardianAI::TakeOwnersVictim(Unit& owner)
{
    // his victim; failing that, a unit that attacks him
    Unit* target = owner.getAttackerForHelper();
    bool const ownerHasTarget = target && target->IsTargetableForAttack() && !m_creature->IsFriendlyTo(target);
    // a guardian he commands from a bar (Feral Spirit's wolves) keeps to it, as a pet does
    Pet* guardian = Guardian();
    CharmInfo* bar = guardian && guardian->IsCommanded() ? guardian->GetCharmInfo() : NULL;
    bool const heldByBar = bar && (bar->HasReactState(REACT_PASSIVE) || bar->HasCommandState(COMMAND_STAY) ||
                                   guardian->GetIsRetreating());
    if (AssistTakesOwnersVictim(m_creature->getVictim() != NULL, ownerHasTarget, heldByBar))
    {
        AttackStart(target);
    }
}

void Shared::AssistGuardianAI::UpdateAI(uint32 const diff)
{
    Unit* owner = m_creature->IsAlive() ? m_creature->GetOwner() : NULL;
    if (owner && owner->IsInWorld() && owner->GetTypeId() == TYPEID_PLAYER && OwnerFits(*owner))
    {
        Pet* guardian = Guardian();
        if (guardian && Leaves(*owner, *guardian))
        {
            return;
        }
        if (guardian && !m_started)
        {
            m_started = true;
            TakeSnapshot(*owner, *guardian);
        }
        TakeOwnersVictim(*owner);
        Act(m_creature->getVictim(), diff);
    }
    PetAI::UpdateAI(diff);
}
