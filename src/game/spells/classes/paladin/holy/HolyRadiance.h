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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_HOLYRADIANCE_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_HOLYRADIANCE_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file HolyRadiance.h
 * @brief Holy Radiance (82327, Holy): the leaves of HolyRadiance.cpp.
 *
 * The cast (3 s) heals the friend it is aimed at and every ally within 10 yards of him (effect 1) and puts a periodic
 * dummy aura on the friend (effect 0, 3 s, one tick a second). The client's text: "healing that target and all allies
 * within 10 yards ... and another 86452s1 every 1 sec for 3 sec", the second heal being 86452, which the engine never
 * cast. HolyRadiance.cpp casts it at the friend at each tick of the aura (PeriodicTickContext::CastTriggeredByAura):
 * the paladin's own pulse, so three pulses follow the first heal.
 *
 * The share past six: "Healing effectiveness diminishes for each player target beyond 6". A target row on the first
 * heal (effect 1) and on the pulse (effect 0) counts the units the engine's fill kept and writes the count into the
 * cast's word (SelectTargetsContext::SetCastWord); a done row on both spells multiplies the done total by
 * HolyRadianceShare, the share of the heal each ally takes (6 / n for n allies past six, 1 otherwise), before the
 * target's taken effects and the crit, as Healing Rain's heal is split (shaman/restoration/HealingRain.h). The word is
 * the cast's own, so each pulse counts the allies it reaches and a cast alone heals in full.
 */

namespace Paladin
{
    /// The most allies each heal of Holy Radiance reaches in full: 82327's text, "beyond 6".
    inline constexpr uint32 HOLY_RADIANCE_FULL_TARGETS = 6;

    /// Registers Holy Radiance's periodic-tick row (82327), target-selection rows (82327, 86452) and done rows (82327,
    /// 86452) on `registry`; answers 5, the rows registered.
    uint32 RegisterHolyRadiance(SpellHandlerRegistry& registry);

    /// The share of a heal each ally takes when `allies` are healed: 1 for `allies` up to HOLY_RADIANCE_FULL_TARGETS
    /// (and for none), HOLY_RADIANCE_FULL_TARGETS / `allies` above it.
    float HolyRadianceShare(uint32 allies);
}

#endif
