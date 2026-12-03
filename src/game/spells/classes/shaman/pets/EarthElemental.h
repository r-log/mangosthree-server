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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_PETS_EARTHELEMENTAL_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_PETS_EARTHELEMENTAL_H

#include "spells/classes/shaman/pets/FireElemental.h"

/**
 * @file EarthElemental.h
 * @brief The Greater Earth Elemental (creature 15352, the guardian Earth Elemental Totem's summon spell 33663 makes): the
 * leaves of EarthElemental.cpp. Its AI is an AssistGuardianAI (FireElemental.h) that lives with the Earth Elemental
 * Totem of its owner's earth slot.
 *
 * The numbers and the cadence are rulings, the evidence medium-low (the community's 4.3.3 simulation model; the patch
 * notes name only the Fire Elemental): the Earth Elemental takes 8,000 health and 13.75 for each point of its owner's
 * stamina at its summon, a weapon of 370 to 409 at 2.0 s, and his spell power as its attack power, one for one; no
 * crit or haste of its owner's. It taunts with Angered Earth (36213: a taunt and 1,100 threat on every enemy within 15
 * yards) at its first attack and every 15 s after it. A guardian starts on the Aggressive stance, which is what "attacks
 * anything nearby and taunts" asks. EarthElementalAI is registered under the name creature_template 15352 holds
 * (DB-SW1's world update).
 */

namespace Shaman
{
    /// The creatures: the Greater Earth Elemental the summon makes, and the Earth Elemental Totem it lives with.
    uint32 const EARTH_ELEMENTAL_ENTRY = 15352;
    uint32 const EARTH_ELEMENTAL_TOTEM_ENTRY = 15430;

    /// Angered Earth: its first effect is the taunt, its second 1,100 threat, each on the enemies within its radius of
    /// 15 yards of the elemental.
    uint32 const ANGERED_EARTH = 36213;
    float const ANGERED_EARTH_RADIUS = 15.0f;

    /// The milliseconds between two casts of Angered Earth (the ruling; the data holds no cooldown).
    uint32 const ANGERED_EARTH_MS = 15000;

    /// The Earth Elemental's numbers (the 4.3.3 simulation model's): its health is 8,000 and 13.75 for each point of its
    /// owner's stamina, its weapon 370 to 409 at 2.0 s, its attack power its owner's spell power.
    uint32 const EARTH_HEALTH_BASE = 8000;
    float const EARTH_HEALTH_PER_STAMINA = 13.75f;
    float const EARTH_WEAPON_MIN = 370.0f;
    float const EARTH_WEAPON_MAX = 409.0f;

    /// The name EarthElementalAI is registered under: creature_template 15352's AIName.
    char const* const EARTH_ELEMENTAL_AI = "EarthElementalAI";

    /// Registers the Earth Elemental's AI under EARTH_ELEMENTAL_AI in the creature AI registry (once; a second call adds
    /// nothing); answers 0, it registers no handler row.
    uint32 RegisterEarthElemental(SpellHandlerRegistry& registry);

    /// The Earth Elemental's numbers for an owner with `ownerStamina` and `ownerSpellPower` (each as he has it at the
    /// summon; a negative one counts as 0): health 8,000 + 13.75 x stamina (truncated), weapon 370 to 409 at 2.0 s,
    /// attack power his spell power, no bonus damage, and the mana it was made with (0).
    GuardianNumbers EarthElementalNumbers(int32 ownerStamina, int32 ownerSpellPower);

    /// Whether the Earth Elemental starts Angered Earth now: it is casting nothing (`casting` false), has a victim within
    /// the spell's radius (`victimInRange`), and the spell is due (`ready`).
    bool CastsAngeredEarth(bool casting, bool victimInRange, bool ready);
}

#endif
