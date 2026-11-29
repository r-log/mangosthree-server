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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_BANISH_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_BANISH_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Banish.h
 * @brief Banish (710): the leaves of Banish.cpp.
 *
 * The client's text of Banish reads "Casting Banish on a banished target will cancel the spell": a second Banish of the
 * warlock's at a target that holds his own ends the banish and lands nothing. The engine had the second cast refresh
 * the aura. Banish.cpp registers one row, the select-targets row of 710: a target in the list that holds the caster's
 * Banish loses it, and the list is cleared, so the cast has no target and none of its three effects lands. The cast is
 * made as any other (its mana and its global cooldown are spent). A Banish another warlock put on the target is not
 * taken: only the caster's own is his to cancel. The three effects share one target list, so the row runs once for the
 * cast.
 */

namespace Warlock
{
    /// Registers Banish's row on `registry`: the select-targets row of 710; answers 1, the rows registered.
    uint32 RegisterBanish(SpellHandlerRegistry& registry);

    /// Whether `target` holds a Banish (710) that `warlock` cast; false for no target.
    bool HoldsBanishOf(Unit const* target, Unit const& warlock);

    /// Ends the Banish (710) `warlock` cast on `target`, as a removal of the aura; answers whether `target` held one.
    /// Nothing for no target or a target that holds none of his.
    bool EndBanish(Unit* target, Unit const& warlock);
}

#endif
