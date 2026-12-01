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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_CREMATION_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_CREMATION_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Cremation.h
 * @brief Cremation's refresh of Immolate (89603): the leaves of Cremation.cpp.
 *
 * The client's text of Cremation (85103 and 85104) reads "your Hand of Gul'dan has a 50/100% chance to refresh the
 * duration of your Immolate on the target"; the hotfix of 2011-02-08 has Inferno's six seconds count, so the refresh is
 * to 21 s. The world's proc row of the talent (the world update 22.16.027) casts the script spell 89603 at the Hand's
 * victim, the warlock being its caster; Cremation.cpp registers one row, the dummy-effect row of 89603: the warlock's
 * Immolate (348) on the victim takes AuraHandle::Refresh, which makes it last the whole duration a new Immolate of his
 * would last now, Inferno's included, after the tick that is due, with his stats of now, and the effect ends there. Nothing
 * is done for a victim that holds none of his.
 */

namespace Warlock
{
    /// Registers Cremation's row on `registry`: the dummy-effect row of 89603; answers 1, the rows registered.
    uint32 RegisterCremation(SpellHandlerRegistry& registry);

    /// Whether the cast of 89603 refreshes: when the victim holds the warlock's own Immolate (`holdsCastersImmolate`).
    bool CremationRefreshes(bool holdsCastersImmolate);
}

#endif
