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

#include "PetAssist.h"
#include "CreatureAI.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "maps/Map.h"
#include "entities/unit/CharmInfo.h"
#include "spells/SpellScriptQueries.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"

void Pets::NotifyOwnerAttacked(Unit& owner, Unit& victim)
{
    owner.CallForAllControlledUnits([&victim](Unit* unit)
    {
        if (unit->AI())
        {
            unit->AI()->OwnerAttacked(&victim);
        }
    }, CONTROLLED_PET | CONTROLLED_GUARDIANS | CONTROLLED_CHARM);
}

bool Pets::AssistSwitchDue(uint32 heldMs, uint32 switchAfterMs)
{
    return heldMs >= switchAfterMs;
}

bool Pets::AssistTargetFell(Unit const& pet, ObjectGuid former)
{
    Unit const* const unit = pet.GetMap()->GetUnit(former);
    return !unit || !unit->IsAlive();
}

bool Pets::HeldBack(Unit& attacker)
{
    CharmInfo* charmInfo = attacker.GetTypeId() == TYPEID_UNIT ? attacker.GetCharmInfo() : NULL;
    if (!charmInfo)
    {
        return false;
    }
    Pet* pet = ToPet(&attacker);
    if (pet ? !pet->isControlled() && !pet->IsCommanded() : !attacker.IsCharmed())
    {
        return false;
    }
    return charmInfo->HasReactState(REACT_PASSIVE) || (pet && pet->GetIsRetreating());
}

Unit* Pets::OwnerAttacker(Unit const& owner)
{
    Unit* nearest = NULL;
    float nearestYards = 0.0f;
    auto const consider = [&](Unit* unit)
    {
        float const yards = owner.Where().DistanceTo(unit->Where());
        if (!nearest || yards < nearestYards)
        {
            nearest = unit;
            nearestYards = yards;
        }
    };

    for (Unit* attacker : owner.getAttackers())
    {
        consider(attacker);
    }

    // a unit that only casts is no attacker: its harmful auras on him name it, or its spell's direct damage a moment
    // ago; one held by a control that damage breaks is left alone
    auto const considerCaster = [&](Unit* caster)
    {
        if (caster != &owner && caster->IsAlive() && caster->IsTargetableForAttack() &&
            !owner.IsFriendlyTo(caster) && !Spells::HeldByControlDamageBreaks(*caster) && caster->IsVisibleForOrDetect(&owner, &owner, false))
        {
            consider(caster);
        }
    };
    for (Unit* caster : Spells::HarmfulAuraCasters(const_cast<Unit&>(owner)))
    {
        considerCaster(caster);
    }
    ObjectGuid const struck = const_cast<Unit&>(owner).Combat().m_spellAttacker.Get();
    if (Unit* caster = struck ? owner.GetMap()->GetUnit(struck) : NULL)
    {
        considerCaster(caster);
    }
    return nearest;
}
