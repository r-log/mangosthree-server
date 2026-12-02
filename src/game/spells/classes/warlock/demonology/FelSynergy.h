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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FELSYNERGY_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FELSYNERGY_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file FelSynergy.h
 * @brief Fel Synergy (47230, 47231): the leaf of FelSynergy.cpp.
 *
 * The client's text reads "Gives your Imp, Voidwalker, Succubus, Felhunter and Felguard a chance to heal themselves for
 * 15% of the damage you deal": a dummy aura on the warlock (the first effect holds the 15, the ranks' proc chances are
 * 50 and 100 in the client's data, and the world's proc event row names every school) whose proc heals the warlock's
 * demon for that share of the damage the event carries. FelSynergy.cpp registers the on-proc row of both ranks: it casts
 * the heal (54181, a heal whose target is the caster's pet) at the warlock, whose pet the spell's own target mode
 * finds, with the share of the damage as its value; a warlock with no demon gets nothing.
 */

namespace Warlock
{
    /// Registers Fel Synergy's rows on `registry`: the on-proc row of 47230 and 47231; answers 2, the rows registered.
    uint32 RegisterFelSynergy(SpellHandlerRegistry& registry);

    /// The heal Fel Synergy gives the demon for a hit of `damage`: `percent` percent of it (the aura's first effect, 15),
    /// the fraction cut off.
    int32 FelSynergyHeal(int32 damage, int32 percent);
}

#endif
