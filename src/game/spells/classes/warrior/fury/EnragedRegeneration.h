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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_ENRAGEDREGENERATION_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_ENRAGEDREGENERATION_H

#include "spells/classes/warrior/Warrior.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"

/**
 * @file EnragedRegeneration.h
 * @brief What Enraged Regeneration blocks: header only, read by the rows of the Enrage talent (fury/Enrage.cpp), of
 * Death Wish (fury/DeathWish.cpp), of Berserker Rage (fury/BerserkerRage.cpp) and of Wrecking Crew
 * (arms/WreckingCrew.cpp).
 *
 * The 4.3.4 client's text of Enraged Regeneration (55694; a baseline spell of the Fury skill line that every warrior
 * trainer teaches at level 76) reads "You regenerate ${3*10*$<bonus>}% of your total health over $d. Can only be used
 * while Enraged, and new Enrage effects may not be gained while active." The heal itself is the client data's periodic
 * heal (3 percent of his maximum health every second for ten); the text's second part is the rule here: while he holds
 * it, no new Enrage effect of his own starts. Enrage effects already running stay and the heal runs its ten seconds.
 * Another class's enrage put on him (Unholy Frenzy) is not refused.
 */

namespace Warrior
{
    /// Enraged Regeneration.
    uint32 const ENRAGED_REGENERATION = 55694;

    /// Whether a new Enrage effect of his own may not start on `unit`: it holds Enraged Regeneration. Death Wish and
    /// Berserker Rage are then refused at the cast, and the Enrage talent and Wrecking Crew do not proc.
    inline bool NewEnrageBlocked(Unit const& unit)
    {
        return unit.Auras().HasAura(ENRAGED_REGENERATION);
    }
}

#endif
