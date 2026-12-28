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

#include "spells/AuraQueries.h"

#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"
#include "maps/Map.h"

#include <set>

bool HasArgentDawnCommissionAura(Unit const& unit)
{
    UnitAuras::SpellAuraHolderMap const& auras = unit.Auras().GetSpellAuraHolderMap();
    for (UnitAuras::SpellAuraHolderMap::const_iterator itr = auras.begin(); itr != auras.end(); ++itr)
    {
        if ((itr->second->GetSpellProto()->HasAttribute(SPELL_ATTR_CASTABLE_WHILE_MOUNTED) || itr->second->GetSpellProto()->HasAttribute(SPELL_ATTR_ABILITY)) && itr->second->GetSpellProto()->SpellVisualID[0] == 3580)
        {
            return true;
        }
    }
    return false;
}

uint32 LivingTargetsOf(Unit& caster, uint32 spellId, uint32 alsoSpellId)
{
    if (!caster.IsInWorld())
    {
        return 0;
    }
    std::set<ObjectGuid> living;
    UnitAuras::TrackedAuraTargetMap const& listed = caster.Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_COUNTED);
    for (UnitAuras::TrackedAuraTargetMap::const_iterator itr = listed.begin(); itr != listed.end(); ++itr)
    {
        uint32 const listedSpell = itr->first->ID;
        if (listedSpell != spellId && listedSpell != alsoSpellId)
        {
            continue;
        }
        Unit* target = caster.GetMap()->GetUnit(itr->second);
        if (target && target->IsAlive() && target->Auras().GetSpellAuraHolder(listedSpell, caster.GetObjectGuid()))
        {
            living.insert(itr->second);
        }
    }
    return uint32(living.size());
}
