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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SHADOWFLAME_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SHADOWFLAME_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Shadowflame.h
 * @brief Shadowflame (47897), its damage over time (47960) and Glyph of Shadowflame (63310): Shadowflame.cpp.
 *
 * The cone of Shadowflame (47897) strikes for shadowfire damage and leaves the damage over time of 47960 on each unit it
 * strikes. The warlock casts it at the unit as his own cast, after the hit's damage, for a unit the hit left alive. With
 * Glyph of Shadowflame (63310) on the caster the damage over time lays Shadowsnare (63311, a 70 percent slow of 8
 * seconds) on its unit as it lands, and the slow is taken off with the damage over time, however that ends: the retail
 * 4.3.4 sniff (build 15595, 2012-05-28) shows each snare removed in the packet that removes its damage over time.
 * Shadowflame.cpp registers three rows: the after-hit row of 47897, and the aura-apply and aura-remove rows of 47960.
 * They replace the case of SPELLFAMILY_WARLOCK in Spell::EffectSchoolDMG and in SpellAuraHolder::HandleSpellSpecificBoosts.
 */

namespace Warlock
{
    /// Registers Shadowflame's rows on `registry`: the after-hit row of 47897 and the aura-apply and aura-remove rows of
    /// 47960; answers 3, the rows registered.
    uint32 RegisterShadowflame(SpellHandlerRegistry& registry);
}

#endif
