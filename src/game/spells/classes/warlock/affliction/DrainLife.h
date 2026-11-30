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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DRAINLIFE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DRAINLIFE_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file DrainLife.h
 * @brief Drain Life's heal (689 and its Soulburn twin 89420): the leaves of DrainLife.cpp.
 *
 * The client's text of Drain Life reads "restoring $89653s1% of the caster's total health every $689t1 sec": each tick
 * heals the warlock through the spell 89653, a heal of a percent of the target's maximum health (its first effect,
 * 2) aimed at the caster, which here is the warlock's own maximum health. The retail 4.3.4 sniff (build 15595,
 * 2012-05-28) shows an 89653 heal with each tick of Drain Life, 2% of the warlock's maximum health (packets 54020 and
 * 56775: 2,531 and 3,157). DrainLife.cpp registers one body at the periodic-tick row of 689 and of 89420 (Drain Life
 * under Soulburn, a channel of 1.5 s with a tick every half second): when the tick of the damage effect deals damage,
 * the warlock casts 89653 at himself, triggered by the channel's spell, and the tick is the engine's. With Death's
 * Embrace (47198 to 47200: "While at or below 25% health, your Drain Life heals an additional 1% of your total
 * health") and the warlock himself at or below that percent of his health, the heal is cast with the percent of
 * DrainLifeHealPercent, the heal's own plus the talent's, in place of the plain cast: a single heal of 3%, 4% or 5%. The
 * retail 4.3.4 sniff shows a heal of 7,158 on a warlock of 143,162 health at 3.9% of it (packet 110922), 5.0%, and the
 * heal of a warlock with no talent at 8.7% of his health at 2% (packet 56887).
 */

namespace Warlock
{
    /// Registers Drain Life's rows on `registry`: the periodic-tick rows of 689 and 89420; answers 2, the rows
    /// registered.
    uint32 RegisterDrainLife(SpellHandlerRegistry& registry);

    /// Whether the tick of an effect heals the warlock: the effect is the channel's damage effect (its first), it is no
    /// dummy tick, the tick deals damage above 0 (`amount`) and the channel's caster is found (`casterFound`).
    bool DrainLifeHeals(SpellEffectIndex effect, bool dummyTick, uint32 amount, bool casterFound);

    /// The percent of his maximum health a tick heals: `basePercent` (the heal's first effect, 2) and, for a warlock
    /// whose Death's Embrace adds `extraPercent` (DeathsEmbraceHealExtra: 1, 2 or 3 at or below 25% of his health), the
    /// two together; `basePercent` alone for an extra of 0 or less.
    int32 DrainLifeHealPercent(int32 basePercent, int32 extraPercent);
}

#endif
