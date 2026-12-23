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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_VIGILANCE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_VIGILANCE_H

#include "spells/classes/warrior/Warrior.h"
#include "data/dbc/DBCEnums.h"

class Unit;

/**
 * @file Vigilance.h
 * @brief Vigilance's Vengeance and its Taunt reset: the leaves of Vigilance.cpp.
 *
 * Vigilance (50720) is held by the friend and cast by the warrior. Its first effect casts 50725 on a hit, and its
 * second effect (a dummy of 20) is the share of each hit on the friend that the warrior takes as Vengeance, as if
 * that part of the hit had hit him (patch 4.0.1 and 4.0.3a: no threat redirect, no damage reduction). Vigilance.cpp
 * registers a DamageTaken row on 50720: the passives' exclusions (a hit that left no damage, a hit by a player), the
 * warrior found by the aura's caster and holding Vengeance (93098), then Shared::VengeanceGain with the share. A
 * dummy-effect row on 50725's script effect ends the cooldown of the category of Taunt (355) of the warrior who cast
 * Vigilance.
 */

namespace Warrior
{
    /// Registers the rows of Vigilance on `registry`: the DamageTaken row of 50720 and the dummy-effect row of 50725;
    /// answers the rows registered (2).
    uint32 RegisterVigilance(SpellHandlerRegistry& registry);

    /// Vigilance (the aura on the friend) and the script effect its proc casts.
    uint32 const VIGILANCE = 50720;
    uint32 const VIGILANCE_RESET = 50725;

    /// Taunt, whose category cooldown the reset ends (the client data holds its category).
    uint32 const TAUNT = 355;

    /// The effect of Vigilance that holds the share, in percent: its dummy (the client data: 20).
    SpellEffectIndex const VIGILANCE_SHARE_EFFECT = EFFECT_INDEX_1;

    /// The effect of 50725 that is the script effect.
    SpellEffectIndex const VIGILANCE_RESET_EFFECT = EFFECT_INDEX_0;

    /// Whether the warrior who cast Vigilance takes Vengeance from a hit on `victim`, the friend: there is a warrior,
    /// he is not the victim himself, and he holds the passive Vengeance (93098); a warrior without it gets none.
    bool VigilanceFeedsVengeance(Unit const* warrior, Unit const& victim);

    /// What the warrior takes of a hit of `hit` (the damage left and the part absorbed) on his Vigilance friend:
    /// `percent` percent of it, the fraction cut off; 0 for a percent of 0 or less.
    uint32 VigilanceShare(uint32 hit, int32 percent);
}

#endif
