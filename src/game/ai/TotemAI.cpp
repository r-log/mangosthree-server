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

#include "TotemAI.h"
#include "entities/creature/Totem.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "spells/SpellModMgr.h"
#include "spells/data/SpellMgr.h"

#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "maps/grid/CellImpl.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitCasting.h"

#include <map>

namespace
{
    /// The picks by creature entry. Written at boot by SetVictimPick, read by every map thread after.
    std::map<uint32, TotemAI::VictimPick>& VictimPicks()
    {
        static std::map<uint32, TotemAI::VictimPick> picks;
        return picks;
    }
}

void TotemAI::SetVictimPick(uint32 entry, VictimPick pick)
{
    if (pick)
    {
        VictimPicks()[entry] = pick;
    }
    else
    {
        VictimPicks().erase(entry);
    }
}

TotemAI::VictimPick TotemAI::GetVictimPick(uint32 entry)
{
    std::map<uint32, VictimPick> const& picks = VictimPicks();
    std::map<uint32, VictimPick>::const_iterator found = picks.find(entry);
    return found != picks.end() ? found->second : NULL;
}

float TotemAI::SearchRange(float baseRange, SpellModMgr* mods, uint32 spellId)
{
    if (mods)
    {
        mods->ApplySpellMod(spellId, SPELLMOD_RANGE, baseRange);
    }
    return baseRange;
}

/**
 * @brief Determines whether TotemAI can control the given creature.
 *
 * @param creature The creature being evaluated.
 * @return The AI selection priority for totem creatures.
 */
int TotemAI::Permissible(const Creature* creature)
{
    if (creature->IsTotem())
    {
        return PERMIT_BASE_PROACTIVE;
    }

    return PERMIT_BASE_NO;
}

/**
 * @brief Initializes a totem AI instance.
 *
 * @param c The creature controlled by this AI.
 */
TotemAI::TotemAI(Creature* c) : CreatureAI(c)
{
}

/**
 * @brief Ignores line-of-sight events for totems.
 *
 * @param pWho The unit entering line-of-sight.
 */
void TotemAI::MoveInLineOfSight(Unit* /*pWho*/)
{
}

/**
 * @brief Stops totem combat when entering evade mode.
 */
void TotemAI::EnterEvadeMode()
{
    m_creature->Combat().CombatStop(true);
}

/**
 * @brief Updates active totem behavior.
 *
 * Searches for a valid hostile target within spell range and casts the totem's
 * configured spell when possible.
 *
 * @param diff The elapsed time since the last update in milliseconds.
 */
void TotemAI::UpdateAI(const uint32 /*diff*/)
{
    if (getTotem().GetTotemType() != TOTEM_ACTIVE)
    {
        return;
    }

    if (!m_creature->IsAlive() || m_creature->Casting().IsNonMeleeSpellCasted(false))
    {
        return;
    }

    // Search spell
    SpellEntry const* spellInfo = sSpellStore.LookupEntry(getTotem().GetSpell());
    if (!spellInfo)
    {
        return;
    }

    // Get spell range, with the range modifiers of the totem's owner (Elemental Reach, Totemic Reach): the cast reads
    // the same ones, so a victim found in this range is in the range the cast checks
    SpellRangeEntry const* srange = sSpellRangeStore.LookupEntry(spellInfo->RangeIndex);
    float const max_range = SearchRange(GetSpellMaxRange(srange), m_creature->GetSpellMods(), spellInfo->ID);

    // pointer to the victim it has, if it is still one: attackable, in reach, not friendly (possible in case duel
    // end) and visible
    Unit* current = m_creature->GetMap()->GetUnit(i_victimGuid);
    if (current &&
        (!current->IsTargetableForAttack() || !InReach(*m_creature, *current, max_range) ||
         m_creature->IsFriendlyTo(current) || !current->IsVisibleForOrDetect(m_creature, m_creature, false)))
    {
        current = NULL;
    }

    Unit* victim = NULL;
    if (VictimPick const pick = GetVictimPick(m_creature->GetEntry()))
    {
        // the entry names its own choice: the owner's rules decide, the nearest attackable unit never does
        if (Unit* owner = getTotem().GetOwner())
        {
            victim = pick(*m_creature, *owner, max_range, current);
        }
    }
    else if (current)
    {
        victim = current;
    }
    else
    {
        MaNGOS::NearestAttackableUnitInObjectRangeCheck u_check(m_creature, m_creature, max_range);
        MaNGOS::UnitLastSearcher<MaNGOS::NearestAttackableUnitInObjectRangeCheck> checker(victim, u_check);
        Cell::VisitAllObjects(m_creature, checker, max_range);
    }

    // If have target
    if (victim)
    {
        // remember
        i_victimGuid = victim->GetObjectGuid();

        // attack
        m_creature->SetInFront(victim);                     // client change orientation by self
        m_creature->CastSpell(victim, getTotem().GetSpell(), false);
    }
    else
    {
        i_victimGuid.Clear();
    }
}

/**
 * @brief Totems do not use generic visibility checks in this AI.
 *
 * @param pWho The unit being tested.
 * @return false.
 */
bool TotemAI::IsVisible(Unit* /*pWho*/) const
{
    return false;
}

/**
 * @brief Ignores direct attack start requests for totems.
 *
 * @param pWho The target unit.
 */
void TotemAI::AttackStart(Unit* /*pWho*/)
{
}

/**
 * @brief Retrieves the controlled creature as a totem.
 *
 * @return Reference to the controlled totem.
 */
Totem& TotemAI::getTotem()
{
    return static_cast<Totem&>(*m_creature);
}
