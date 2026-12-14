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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_DEEPWOUNDS_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_DEEPWOUNDS_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file DeepWounds.h
 * @brief Deep Wounds: the leaves of DeepWounds.cpp.
 *
 * The 4.3.4 client's texts of Deep Wounds (12834, 12849, 12867) read "Your critical strikes cause the target to bleed
 * for 16% / 32% / 48% of your weapon's average damage over 6 sec"; their effect holds 0, so the three percents are
 * typed here. DeepWounds.cpp registers the on-proc rows of the three ranks at their first effect: a critical strike of
 * a living victim casts the bleed (12721) with the share of the weapon's average damage a tick takes. A bleed the
 * warrior already holds on the victim rolls its unspent damage into the new one (Spells::RollsUnspentDamage). The
 * bleed takes the warrior's damage bonuses once: the average already holds them, and the client marks the bleed with
 * no damage mods (Ex6 0x20000000), so its done step adds no percent of its own. The bleed's removal row ends Blood
 * Frenzy's debuff with the warrior's last bleed (BloodFrenzy.h).
 */

namespace Warrior
{
    /// Registers the three ranks' rows and the bleed's removal row on `registry`; answers the rows registered (4).
    uint32 RegisterDeepWounds(SpellHandlerRegistry& registry);

    /// The bleed a Deep Wounds proc casts.
    uint32 const DEEP_WOUNDS_BLEED = 12721;

    /// The percent of the weapon's average damage rank `rankSpellId` (12834, 12849, 12867) bleeds over the bleed's
    /// duration, from the 15595 texts; 0 for any other spell.
    uint32 DeepWoundsPercent(uint32 rankSpellId);

    /// One tick of the bleed: `weaponAverage` times the rank's percent, over `ticks`, the fraction cut off
    /// (Combat::DotShareTick); 0 for an unknown rank and for a share below one point a tick.
    int32 DeepWoundsTick(float weaponAverage, uint32 rankSpellId, uint32 ticks);
}

#endif
