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

#include "CharmedPetAI.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "PetAssist.h"
#include "entities/motion/MotionMaster.h"
#include "data/records/CreatureRecords.h"
#include "entities/unit/CharmInfo.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitCasting.h"

CharmedPetAI::CharmedPetAI(Creature* creature) : CreatureAI(creature), m_inCombat(false)
{
}

bool CharmedPetAI::Reacts(uint32 state) const
{
    CharmInfo* charmInfo = m_creature->GetCharmInfo();
    return charmInfo && charmInfo->HasReactState(ReactStates(state));
}

void CharmedPetAI::MoveInLineOfSight(Unit* who)
{
    Unit* victim = m_creature->getVictim();
    if (victim && victim->IsAlive())
    {
        return;
    }

    Unit* controller = m_creature->GetCharmerOrOwner();
    if (Reacts(REACT_AGGRESSIVE) && who && controller && who->IsTargetableForAttack() && who->isInAccessablePlaceFor(m_creature)
        && (m_creature->IsHostileTo(who) || who->IsHostileTo(controller))
        && InReach(*m_creature, *who, m_creature->GetAttackDistance(who))
        && m_creature->Where().HeightGapTo(who->Where()) <= CREATURE_Z_ATTACK_RANGE && HasLineOfSight(*m_creature, *who))
    {
        AttackStart(who);
        controller->Combat().SetInCombatState(true, who);
    }
}

void CharmedPetAI::AttackStart(Unit* who)
{
    if (!who || !m_creature->Combat().Attack(who, true))
    {
        return;
    }
    if (!m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE))
    {
        HandleMovementOnAttackStart(who);
    }
    m_inCombat = true;
}

void CharmedPetAI::AttackedBy(Unit* attacker)
{
    // fights back unless the Passive stance is set or the creature is flagged passive, as PetAI does
    if (!m_creature->getVictim() && !m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE) && !Reacts(REACT_PASSIVE))
    {
        AttackStart(attacker);
    }
}

void CharmedPetAI::EnterEvadeMode()
{
}

void CharmedPetAI::UpdateAI(uint32 const /*diff*/)
{
    if (!m_creature->IsAlive())
    {
        return;
    }

    Unit* controller = m_creature->GetCharmerOrOwner();
    Unit* victim = m_creature->getVictim();
    if (m_inCombat && !victim)
    {
        m_creature->Combat().AttackStop(true);
        m_inCombat = false;
    }

    if (!victim)
    {
        IdleBehaviour(controller);
        return;
    }

    // a charmed creature's former target of threat can be its controller once the charm has taken its target away
    if ((m_creature->IsCharmed() && victim == m_creature->GetCharmer()) || !victim->IsTargetableForAttack())
    {
        m_creature->Combat().CombatStop();
        m_inCombat = false;
        return;
    }

    if (m_creature->Casting().IsNonMeleeSpellCasted(false))
    {
        return;
    }

    if (!(m_creature->GetCreatureInfo()->ExtraFlags & CREATURE_FLAG_EXTRA_NO_MELEE) && InMeleeReach(*m_creature, *victim))
    {
        if (!m_creature->Where().HasInArc(victim->Where(), 2 * M_PI_F / 3))
        {
            m_creature->SetInFront(victim);
        }
        if (DoMeleeAttackIfReady())
        {
            victim->Combat().AddThreat(m_creature);
        }
    }
    else if (!(m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE) || !m_creature->IsStopped() ||
        m_creature->GetMotionMaster()->ActiveKind() == Motion::Kind::Effect))           // a chase would end its jump
    {
        AttackStart(victim);
    }
}

void CharmedPetAI::IdleBehaviour(Unit* controller)
{
    if (!controller)
    {
        return;
    }

    CharmInfo* charmInfo = m_creature->GetCharmInfo();
    // Aggressive takes its controller's victim first; Defensive only what attacks him; Passive nothing
    if (controller->IsInCombat() && !m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE) && !Reacts(REACT_PASSIVE))
    {
        AttackStart(Reacts(REACT_AGGRESSIVE) ? controller->getAttackerForHelper() : Pets::OwnerAttacker(*controller));
        return;
    }

    if (m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE) || !charmInfo)
    {
        return;
    }

    if (charmInfo->HasCommandState(COMMAND_STAY))
    {
        if (!m_creature->IsStopped())
        {
            m_creature->GetMotionMaster()->Clear(false);
            m_creature->GetMotionMaster()->MoveIdle();
        }
    }
    else if (m_creature->FollowLatched())
    {
        if (InReach(*controller, *m_creature, PET_FOLLOW_DIST))
        {
            m_creature->GetMotionMaster()->Clear(false);
            m_creature->GetMotionMaster()->MoveIdle();
        }
    }
    else if (charmInfo->HasCommandState(COMMAND_FOLLOW) && !InReach(*controller, *m_creature, PET_FOLLOW_DIST * 2))
    {
        m_creature->GetMotionMaster()->MoveFollow(controller, PET_FOLLOW_DIST, PET_FOLLOW_ANGLE);
    }
}
