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

#include "spells/classes/shaman/totems/SearingTotem.h"
#include "ai/TotemAI.h"
#include "entities/creature/Creature.h"
#include "entities/unit/Unit.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "maps/grid/CellImpl.h"

#include <algorithm>
#include <list>
#include <utility>

namespace
{
    /// Searing Totem's creature entry (the summon 3599 makes it; it casts Searing Bolt, 3606).
    uint32 const SEARING_TOTEM_ENTRY = 2523;
    /// Flame Shock: the aura its target holds from the shaman.
    uint32 const FLAME_SHOCK = 8050;
    /// Stormstrike: the aura its target holds from the shaman.
    uint32 const STORMSTRIKE = 17364;

    /// A unit the totem may attack within `range` yards: targetable, in reach, no friend of the totem, visible to it, as
    /// the nearest-unit search of TotemAI asks, and in its line of sight, as its bolt's cast checks: a holder behind a
    /// wall would be picked every update and never hit.
    class AttackableInReach
    {
        public:
            AttackableInReach(Creature const& totem, float range) : m_totem(totem), m_range(range) {}

            WorldObject const& GetFocusObject() const { return m_totem; }

            bool operator()(Unit* unit)
            {
                return unit->IsTargetableForAttack() && InReach(m_totem, *unit, m_range) && !m_totem.IsFriendlyTo(unit) &&
                       unit->IsVisibleForOrDetect(&m_totem, &m_totem, false) && HasLineOfSight(m_totem, *unit);
            }

        private:
            Creature const& m_totem;
            float m_range;
    };

    /// The victim of a Searing Totem (TotemAI::VictimPick): the units it may attack within `range` yards, nearest
    /// first (a tie keeps the order the search found them in), handed to Shaman::ChooseSearingVictim with the owner's
    /// combat state or its own: a totem whose owner is out of combat and that is out of combat itself searches no one.
    /// Once a creature holds the totem it keeps bolting, though the creatures that held the shaman are gone.
    Unit* PickSearingVictim(Creature& totem, Unit& owner, float range, Unit* current)
    {
        bool const inCombat = owner.IsInCombat() || totem.IsInCombat();
        std::vector<Unit*> candidates;
        if (inCombat)
        {
            std::list<Unit*> found;
            AttackableInReach check(totem, range);
            MaNGOS::UnitListSearcher<AttackableInReach> searcher(found, check);
            Cell::VisitAllObjects(&totem, searcher, range);

            std::vector<std::pair<float, Unit*> > ranked;
            for (Unit* unit : found)
            {
                ranked.push_back(std::make_pair(totem.Where().DistanceTo(unit->Where()), unit));
            }
            std::stable_sort(ranked.begin(), ranked.end(),
                             [](std::pair<float, Unit*> const& a, std::pair<float, Unit*> const& b) { return a.first < b.first; });
            for (std::pair<float, Unit*> const& entry : ranked)
            {
                candidates.push_back(entry.second);
            }
        }
        Unit* ownerTarget = NULL;
        for (Unit* candidate : candidates)
        {
            if (candidate->GetObjectGuid() == owner.GetSelectionGuid())
            {
                ownerTarget = candidate;
                break;
            }
        }
        return Shaman::ChooseSearingVictim(inCombat, candidates, owner.GetObjectGuid(), current, ownerTarget);
    }
}

uint32 Shaman::RegisterSearingTotem(SpellHandlerRegistry& /*registry*/)
{
    TotemAI::SetVictimPick(SEARING_TOTEM_ENTRY, &PickSearingVictim);
    return 0;
}

bool Shaman::SearingPrefers(Unit const& unit, ObjectGuid owner)
{
    return unit.Auras().GetSpellAuraHolder(FLAME_SHOCK, owner) != NULL || unit.Auras().GetSpellAuraHolder(STORMSTRIKE, owner) != NULL;
}

Unit* Shaman::ChooseSearingVictim(bool ownerInCombat, std::vector<Unit*> const& candidates, ObjectGuid owner, Unit* current,
                                  Unit* ownerTarget)
{
    if (!ownerInCombat)
    {
        return NULL;
    }
    for (Unit* candidate : candidates)
    {
        if (candidate && SearingPrefers(*candidate, owner))
        {
            return candidate;
        }
    }
    if (ownerTarget)
    {
        return ownerTarget;
    }
    if (current)
    {
        return current;
    }
    return candidates.empty() ? NULL : candidates.front();
}
