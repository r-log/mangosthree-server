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
#include "maps/Map.h"
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"
#include "spells/pipeline/Spell.h"
#include "Utilities/Util.h"

#include <utility>
#include <vector>

CharmedPetAI::CharmedPetAI(Creature* creature) : CreatureAI(creature), m_inCombat(false)
{
}

void CharmedPetAI::OwnerAttacked(Unit* victim)
{
    if (!victim || !Reacts(REACT_ASSIST) || m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE))
    {
        return;
    }

    Unit* current = m_creature->getVictim();
    if (!current)
    {
        AttackStart(victim);
    }
    else if (current == victim)
    {
        m_assistCandidate.Clear();
    }
    else if (m_assistCandidate != victim->GetObjectGuid())
    {
        m_assistCandidate = victim->GetObjectGuid();
        m_assistFormer = current->GetObjectGuid();
        m_assistHeldMs = 0;
    }
}

void CharmedPetAI::UpdateAssist(uint32 diff)
{
    Unit* candidate = m_creature->GetMap()->GetUnit(m_assistCandidate);
    if (!candidate || !candidate->IsAlive() || !candidate->IsTargetableForAttack() || !Reacts(REACT_ASSIST)
        || (!m_creature->getVictim() && !Pets::AssistTargetFell(*m_creature, m_assistFormer)))
    {
        m_assistCandidate.Clear();
        return;
    }

    if (!m_creature->getVictim())
    {
        m_assistCandidate.Clear();
        AttackStart(candidate);
        return;
    }

    m_assistHeldMs += diff;
    if (Pets::AssistSwitchDue(m_assistHeldMs, Pets::PET_ASSIST_SWITCH_MS))
    {
        m_assistCandidate.Clear();
        m_creature->Combat().AttackStop();
        AttackStart(candidate);
    }
}

void CharmedPetAI::Autocast(Unit* victim)
{
    CharmInfo* charmInfo = m_creature->GetCharmInfo();
    Unit* controller = m_creature->GetCharmerOrOwner();
    std::vector<std::pair<Unit*, SpellEntry const*> > ready;

    for (uint8 i = 0; i < m_creature->GetPetAutoSpellSize(); ++i)
    {
        SpellEntry const* spellInfo = sSpellStore.LookupEntry(m_creature->GetPetAutoSpellOnPos(i));
        if (!spellInfo || (charmInfo && charmInfo->GetGlobalCooldownMgr().HasGlobalCooldown(spellInfo)))
        {
            continue;
        }

        bool const positive = IsPositiveSpell(spellInfo->ID);
        Unit* const targets[] = { positive ? m_creature : victim, positive ? controller : NULL };
        for (Unit* target : targets)
        {
            if (!target)
            {
                continue;
            }
            Spell spell(m_creature, spellInfo, false);
            if (spell.CanAutoCast(target))
            {
                ready.push_back(std::make_pair(target, spellInfo));
                break;
            }
        }
    }

    if (ready.empty())
    {
        return;
    }

    std::pair<Unit*, SpellEntry const*> const& pick = ready[urand(0, ready.size() - 1)];
    Spell* spell = new Spell(m_creature, pick.second, false);
    SpellCastTargets targets;
    targets.setUnitTarget(pick.first);
    if (!m_creature->Where().HasInArc(pick.first->Where(), M_PI_F))
    {
        m_creature->SetInFront(pick.first);
    }
    m_creature->AddCreatureSpellCooldown(pick.second->ID);
    spell->SpellStart(&targets);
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
    // a new victim, by the controller's command or its own choice, ends a pending Assist switch
    if (who && who != m_creature->getVictim())
    {
        m_assistCandidate.Clear();
    }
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

void CharmedPetAI::UpdateAI(uint32 const diff)
{
    if (!m_creature->IsAlive())
    {
        return;
    }

    if (!m_assistCandidate.IsEmpty())
    {
        UpdateAssist(diff);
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

    if (!m_creature->FollowLatched())
    {
        Autocast(victim);
        if (m_creature->Casting().IsNonMeleeSpellCasted(false))
        {
            return;
        }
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
        // a point movement is the bar's Move To on its way
        if (!m_creature->IsStopped() && m_creature->GetMotionMaster()->ActiveKind() != Motion::Kind::Point)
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
