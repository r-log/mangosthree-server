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
#include "entities/unit/CharmInfo.h"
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
    }, CONTROLLED_PET | CONTROLLED_GUARDIANS);
}

bool Pets::AssistSwitchDue(uint32 heldMs, uint32 switchAfterMs)
{
    return heldMs >= switchAfterMs;
}

bool Pets::HeldBack(Unit& attacker)
{
    Creature* creature = attacker.ToCreature();
    CharmInfo* charmInfo = creature ? creature->GetCharmInfo() : NULL;
    if (!charmInfo)
    {
        return false;
    }
    Pet* pet = ToPet(&attacker);
    if (pet ? !pet->isControlled() && !pet->IsCommanded() : !creature->IsCharmed())
    {
        return false;
    }
    return charmInfo->HasReactState(REACT_PASSIVE) || (pet && pet->GetIsRetreating());
}

Unit* Pets::OwnerAttacker(Unit const& owner)
{
    Unit::AttackerSet const& attackers = owner.getAttackers();
    return attackers.empty() ? NULL : *attackers.begin();
}
