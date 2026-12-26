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

#include "spells/AuraTargetLimits.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "maps/Map.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/tables/TargetingTables.h"
#include "spells/TargetLimit.h"

#include <utility>
#include <vector>

void Spells::RemoveTargetsOverLimit(Unit& caster, Unit& target, SpellEntry const* spellInfo)
{
    const uint32 limit = AuraTargetLimit(spellInfo->ID);
    if (!limit)
    {
        return;
    }
    uint32 const lift = AuraTargetLimitLiftedBy(spellInfo->ID);
    if (lift && caster.Auras().HasAura(lift))
    {
        return;
    }

    UnitAuras::TrackedAuraTargetMap& scTargets = caster.Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_TARGET_LIMIT);
    uint32 const group = AuraTargetLimitGroup(spellInfo->ID);
    // a multimap keeps one key's entries in insertion order
    std::vector<std::pair<SpellEntry const*, ObjectGuid> > tracked;
    std::vector<Spells::TargetLimitEntry> entries;
    for (UnitAuras::TrackedAuraTargetMap::iterator itr = scTargets.begin(); itr != scTargets.end(); ++itr)
    {
        if (AuraTargetLimitGroup(itr->first->ID) != group)
        {
            continue;
        }
        tracked.push_back(std::make_pair(itr->first, itr->second));
        if (itr->second == target.GetObjectGuid())
        {
            entries.push_back(Spells::TargetLimitEntry::NewTarget);
        }
        else if (Unit* unit = target.GetMap()->GetUnit(itr->second))
        {
            bool const holds = unit->Auras().GetSpellAuraHolder(itr->first->ID, caster.GetObjectGuid()) != NULL;
            entries.push_back(holds ? Spells::TargetLimitEntry::Holding : Spells::TargetLimitEntry::WithoutAura);
        }
        else
        {
            entries.push_back(Spells::TargetLimitEntry::Missing);
        }
    }

    const std::vector<Spells::TargetLimitFate> fates = Spells::TargetLimitFates(entries, limit);
    for (size_t i = 0; i < tracked.size(); ++i)
    {
        if (fates[i] == Spells::TargetLimitFate::Keep)
        {
            continue;
        }

        if (fates[i] == Spells::TargetLimitFate::Remove)
        {
            Unit* unit = target.GetMap()->GetUnit(tracked[i].second);
            uint32 const spellId = tracked[i].first->ID;
            SpellAuraHolder* const holder =
                unit ? unit->Auras().GetSpellAuraHolder(spellId, caster.GetObjectGuid()) : NULL;
            if (holder)
            {
                unit->Auras().RemoveSpellAuraHolder(holder, AURA_REMOVE_BY_TARGET_LIMIT);
            }
        }

        std::pair<UnitAuras::TrackedAuraTargetMap::iterator, UnitAuras::TrackedAuraTargetMap::iterator> bounds =
            scTargets.equal_range(tracked[i].first);
        for (UnitAuras::TrackedAuraTargetMap::iterator itr = bounds.first; itr != bounds.second; ++itr)
        {
            if (itr->second == tracked[i].second)
            {
                scTargets.erase(itr);
                break;
            }
        }
    }
}

void Spells::RetakeTargetLimit(SpellAuraHolder& holder, Unit& target)
{
    Unit* caster = holder.GetCaster();
    if (holder.GetTrackedAuraType() != TRACK_AURA_TYPE_TARGET_LIMIT || !caster)
    {
        return;
    }
    holder.UnregisterAndCleanupTrackedAuras();             // it also marks the holder as not tracked
    holder.SetTrackedAuraType(TRACK_AURA_TYPE_TARGET_LIMIT);
    RemoveTargetsOverLimit(*caster, target, holder.GetSpellProto());
    caster->Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_TARGET_LIMIT).insert(
        UnitAuras::TrackedAuraTargetMap::value_type(holder.GetSpellProto(), target.GetObjectGuid()));
}
