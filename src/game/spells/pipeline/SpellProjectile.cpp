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

#include "Spell.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"

/**
 * @file SpellProjectile.cpp
 * @brief The part of Spell a reported missile hit reads and writes.
 */

void Spell::RecordLaunch()
{
    m_missile.launchX = m_caster->Where().X();
    m_missile.launchY = m_caster->Where().Y();
    m_missile.launchZ = m_caster->Where().Z();
    m_missile.reported = false;
}

Spells::ProjectileFlight Spell::Flight() const
{
    Spells::ProjectileFlight flight;
    flight.caster = m_caster->GetObjectGuid();
    flight.spellId = m_spellInfo->ID;
    flight.castCount = m_cast_count;
    flight.launchX = m_missile.launchX;
    flight.launchY = m_missile.launchY;
    flight.launchZ = m_missile.launchZ;
    flight.aimX = m_targets.m_destX;
    flight.aimY = m_targets.m_destY;
    flight.aimZ = m_targets.m_destZ;
    flight.aimedAtPoint = (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION) && m_targets.GetSpeed() > 0.0f;
    SpellMissileEntry const* missile = sSpellMissileStore.LookupEntry(m_spellInfo->MissileID);
    flight.collides = missile && (missile->Flags & Spells::kMissileCollisionFlags);
    flight.reported = m_missile.reported;
    return flight;
}

void Spell::LandAt(float x, float y, float z)
{
    m_missile.reported = true;
    m_targets.setDestination(x, y, z);
    for (TargetList::iterator ihit = m_UniqueTargetInfo.begin(); ihit != m_UniqueTargetInfo.end(); ++ihit)
    {
        ihit->timeDelay = 0;
    }
    for (GOTargetList::iterator ihit = m_UniqueGOTargetInfo.begin(); ihit != m_UniqueGOTargetInfo.end(); ++ihit)
    {
        ihit->timeDelay = 0;
    }
    m_delayMoment = 0;
}
