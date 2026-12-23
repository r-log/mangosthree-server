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
 * @file UnitCombatThreat.cpp
 * @brief UnitCombat's side of the threat/aggro system: whether a unit can hold a threat
 *        list, adding to and deleting it, the threat modifier, the second-choice
 *        test, target fixation, and the threat list's notices.
 *
 * The three methods only a Creature runs -- SelectHostileTarget, TauntApply and
 * TauntFadeOut -- are on Creature, in CreatureThreat.cpp; what is here a Player
 * runs too.
 */

#include "Utilities/Errors.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitAuras.h"
#include "Log/Log.h"
#include "combat/CombatNotices.h"
#include "data/world/ObjectMgr.h"
#include "maps/GridMap.h"
#include "entities/player/Player.h"
#include "Utilities/ObjectGuid.h"
#include "data/world/QuestDef.h"
#include "entities/creature/Creature.h"
#include "combat/Formulas.h"
#include "Utilities/Util.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "movement/MoveSpline.h"
#include "Time/GameTime.h"
#include "combat/ThreatManager.h"
#include "combat/HostileRefManager.h"

#include <math.h>
#include <stdarg.h>

/*########################################
########                          ########
########       AGGRO SYSTEM       ########
########                          ########
########################################*/

bool UnitCombat::CanHaveThreatList(bool ignoreAliveState/*=false*/) const
{
    // only creatures can have threat list
    if (m_owner.GetTypeId() != TYPEID_UNIT)
    {
        return false;
    }

    // only alive units can have threat list
    if (!m_owner.IsAlive() && !ignoreAliveState)
    {
        return false;
    }

    // totems can not have threat list
    if (m_owner.IsTotem())
    {
        return false;
    }

    // pets can not have a threat list, unless they are controlled by a creature
    if (m_owner.IsPet() && m_owner.GetOwnerGuid().IsPlayer())
    {
        return false;
    }

    // charmed units can not have a threat list if charmed by player
    if (m_owner.GetCharmerGuid().IsPlayer())
    {
        return false;
    }

    return true;
}

//======================================================================

float UnitCombat::ApplyTotalThreatModifier(float threat, SpellSchoolMask schoolMask)
{
    if (!m_owner.Auras().HasAuraType(SPELL_AURA_MOD_THREAT))
    {
        return threat;
    }

    if (schoolMask == SPELL_SCHOOL_MASK_NONE)
    {
        return threat;
    }

    SpellSchools school = GetFirstSchoolInMask(schoolMask);

    return threat * m_threatModifier[school];
}

//======================================================================

void UnitCombat::AddThreat(Unit* pVictim, float threat /*= 0.0f*/, bool crit /*= false*/, SpellSchoolMask schoolMask /*= SPELL_SCHOOL_MASK_NONE*/, SpellEntry const* threatSpell /*= NULL*/)
{
    // Only mobs can manage threat lists
    if (CanHaveThreatList())
    {
        m_threatManager->addThreat(pVictim, threat, crit, schoolMask, threatSpell);
    }
}

//======================================================================

void UnitCombat::DeleteThreatList()
{
    if (CanHaveThreatList(true) && !m_threatManager->isThreatListEmpty())
    {
        SendThreatClear();
    }

    m_threatManager->clearReferences();
}

//======================================================================

void UnitCombat::addHatedBy(HostileReference* pHostileReference)
{
    m_hostileRefManager->insertFirst(pHostileReference);
}

//======================================================================
/// if pVictim is given, the npc will fixate onto pVictim, if NULL it will remove current fixation
void Unit::FixateTarget(Unit* pVictim)
{
    if (!pVictim)                                           // Remove Fixation
    {
        m_fixateTargetGuid.Clear();
    }
    else if (pVictim->IsTargetableForAttack())              // Apply Fixation
    {
        m_fixateTargetGuid = pVictim->GetObjectGuid();
    }

    // Start attacking the fixated target or the next proper one; only a creature selects one
    Creature* creature = ToCreature();
    MANGOS_ASSERT(creature);
    creature->SelectHostileTarget();
}

void UnitCombat::SendThreatUpdate()
{
    if (!GetThreatManager().getThreatList().empty())
    {
        sCombatNotices.ThreatUpdate(m_owner);
    }
}

void UnitCombat::SendHighestThreatUpdate(HostileReference* pHostilReference)
{
    if (!GetThreatManager().getThreatList().empty())
    {
        sCombatNotices.HighestThreatUpdate(m_owner, *pHostilReference);
    }
}

void UnitCombat::SendThreatClear()
{
    sCombatNotices.ThreatClear(m_owner);
}

void UnitCombat::SendThreatRemove(HostileReference* pHostileReference)
{
    sCombatNotices.ThreatRemove(m_owner, *pHostileReference);
}
