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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_BANEOFAGONY_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_BANEOFAGONY_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file BaneOfAgony.h
 * @brief Bane of Agony's ramp (980): the leaves of BaneOfAgony.cpp.
 *
 * Bane of Agony deals twelve ticks, one every 2 s over 24 s (56241, Glyph of Bane of Agony, adds 4 s and two ticks).
 * The retail 4.3.4 sniff (build 15595, 2012-05-28) shows them building up by about a tenth a third: the run that
 * starts at packet 129225 holds 442, 487 and 532, the one at packet 147094 holds 747, 822 and 897 (a weak, a middle and
 * a strong tick), so the weak ticks are 10/11 of the middle one and the strong ticks 12/11 of it, the two runs exact
 * to a point; the twelve ticks add up to twelve middle ticks. Ticks 1 to 4 are the weak ones, 5 to 8
 * the middle ones, and 9 on the strong ones (the glyph's ticks 13 and 14 are strong too). BaneOfAgony.cpp registers
 * one row, the periodic-tick row of 980: the tick's damage is read before the target's damage-taken step and the
 * crit, as the 3.3.5 ramp (half, whole, half as much again) it replaces was read after the first and before the
 * second, and the ramp is the tick's number in the aura's own count (AuraHandle::Ticks), which a refresh starts again.
 */

namespace Warlock
{
    /// Registers Bane of Agony's row on `registry`: the periodic-tick row of 980; answers 1, the rows registered.
    uint32 RegisterBaneOfAgony(SpellHandlerRegistry& registry);

    /// What a tick deals as elevenths of the middle tick: 10 for ticks 1 to 4, 11 for ticks 5 to 8, 12 from tick 9 on,
    /// and 11 for tick 0 (a tick not counted yet, which no ramp touches).
    uint32 BaneOfAgonyElevenths(uint32 tick);

    /// `amount`, the middle tick's damage, as tick number `tick` deals it: `amount` x BaneOfAgonyElevenths(tick) / 11,
    /// the fraction cut off.
    uint32 BaneOfAgonyTick(uint32 amount, uint32 tick);
}

#endif
