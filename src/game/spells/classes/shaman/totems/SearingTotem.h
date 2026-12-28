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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_SEARINGTOTEM_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_SEARINGTOTEM_H

#include "spells/classes/shaman/Shaman.h"
#include "Utilities/ObjectGuid.h"

#include <vector>

/**
 * @file SearingTotem.h
 * @brief Searing Totem's choice of victim: the leaves of SearingTotem.cpp.
 *
 * Searing Totem (creature entry 2523) casts Searing Bolt (3606) at a victim its AI chooses; TotemAI chooses the
 * nearest attackable unit for a totem that names no choice of its own (TotemAI::SetVictimPick). SearingTotem.cpp
 * registers one for entry 2523 and no handler key. The client's text of the totem (3599): "The totem will prefer to
 * target enemies that are afflicted by your Flame Shock or Stormstrike effects" (patch 4.0.1). That it fires only once
 * its owner is in combat (or, once it has fought, while a creature holds the totem itself) is a ruling, the evidence
 * medium. No order between the two auras is settled, so the nearest
 * holder of either is the victim; with none, the unit the owner has targeted comes before the nearest.
 */

class Unit;

namespace Shaman
{
    /// The registration of SearingTotem.cpp: the pick of Searing Totem's entry in TotemAI. It registers no handler row
    /// and answers 0.
    uint32 RegisterSearingTotem(SpellHandlerRegistry& registry);

    /// Whether `unit` holds Flame Shock (8050) or Stormstrike (17364) put on it by the shaman `owner`: an aura of
    /// another shaman's does not count.
    bool SearingPrefers(Unit const& unit, ObjectGuid owner);

    /// The victim of a Searing Totem of `owner`, out of `candidates`, the units it may attack in reach, nearest
    /// first, its victim now (`current`, NULL for none) and the unit the owner has targeted, when it is one of the
    /// candidates (`ownerTarget`, else NULL). None while the owner is out of combat; else the first candidate that
    /// holds the owner's Flame Shock or Stormstrike; else the owner's target; else the current victim; else the
    /// nearest candidate; NULL for none of them.
    Unit* ChooseSearingVictim(bool ownerInCombat, std::vector<Unit*> const& candidates, ObjectGuid owner, Unit* current,
                              Unit* ownerTarget = NULL);
}

#endif
