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

#include "spells/pipeline/TargetingRules.h"

#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "maps/InstanceData.h"
#include "maps/Map.h"
#include "spells/data/SpellAuraDefines.h"

bool Spells::BorrowsMissileSpeed(SpellEntry const& trigger, SpellEntry const& made)
{
    return trigger.Speed > 0.0f && made.Speed == 0.0f;
}

bool Spells::AimsAtAnotherUnit(SpellEffectEntry const& effect)
{
    return effect.ImplicitTarget_0 == TARGET_DUELVSPLAYER || effect.ImplicitTarget_1 == TARGET_DUELVSPLAYER;
}

uint32 Spells::BattleResurrectionLimit(uint32 raidSize)
{
    switch (raidSize)
    {
        case 10:
            return 1;
        case 25:
            return 3;
        default:
            return 0;
    }
}

bool Spells::BattleResurrectionsSpent(Map& map)
{
    InstanceData const* data = map.IsRaid() ? map.GetInstanceData() : NULL;
    if (!data || !data->IsEncounterInProgress())
    {
        return false;
    }

    uint32 const limit = BattleResurrectionLimit(map.GetMaxPlayers());
    return limit && data->m_battleResurrections >= limit;
}

void Spells::CountBattleResurrection(Map& map)
{
    InstanceData* data = map.IsRaid() ? map.GetInstanceData() : NULL;
    if (data && data->IsEncounterInProgress())
    {
        ++data->m_battleResurrections;
    }
}

bool Spells::ProcsAtCastEnd(uint32 auraType, bool modifiersOnly)
{
    return !modifiersOnly || auraType == SPELL_AURA_ADD_FLAT_MODIFIER || auraType == SPELL_AURA_ADD_PCT_MODIFIER;
}

bool Spells::TargetingInterfered(bool holds, bool hostile, bool inMeleeReach, bool sharesSpell)
{
    return holds && hostile && !inMeleeReach && !sharesSpell;
}

bool Spells::AimingOutInterfered(bool cloudIsHostile, bool inMeleeReach, bool sharesSpell)
{
    return cloudIsHostile && !inMeleeReach && !sharesSpell;
}

bool Spells::KeepsGivenPoint(uint32 spellId)
{
    return spellId == 88611                                 // the pulse of Smoke Bomb's cloud
           || spellId == 73921;                             // Healing Rain's heal
}

bool Spells::AreaFallsOnCaster(bool hasPoint, bool triggered, bool aimedAtUnit, uint32 spellId)
{
    return !hasPoint || (triggered && aimedAtUnit && !KeepsGivenPoint(spellId));
}

bool Spells::TriggersAtDestination(SpellEffectEntry const& effect)
{
    return effect.ImplicitTarget_0 == TARGET_SELF2 && effect.ImplicitTarget_1 == TARGET_NONE;
}

bool Spells::SeesFromPlacedPoint(bool triggered, bool aimedAtAnother, SpellEffectEntry const& effect)
{
    if (!triggered || aimedAtAnother || (effect.ImplicitTarget_0 != TARGET_DYNAMIC_OBJECT_COORDINATES && effect.ImplicitTarget_0 != TARGET_SELF2))
    {
        return false;
    }
    switch (effect.ImplicitTarget_1)
    {
        case TARGET_AREAEFFECT_CUSTOM:
        case TARGET_ALL_ENEMY_IN_AREA:
        case TARGET_ALL_ENEMY_IN_AREA_INSTANT:
        case TARGET_ALL_ENEMY_IN_AREA_CHANNELED:
        case TARGET_ALL_FRIENDLY_UNITS_IN_AREA:
            return true;
        default:
            return false;
    }
}

bool Spells::TargetsOwnGroup(uint32 implicitTarget)
{
    return implicitTarget == TARGET_SINGLE_PARTY || implicitTarget == TARGET_SINGLE_FRIEND_2 ||
           implicitTarget == TARGET_AREAEFFECT_PARTY_AND_CLASS;
}

bool Spells::SeesFromAimedUnit(uint32 spellId)
{
    return spellId == 12355                                 // Impact's spread
           || spellId == 82327;                             // Holy Radiance's first heal
}
