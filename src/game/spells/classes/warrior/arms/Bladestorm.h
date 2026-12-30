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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BLADESTORM_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BLADESTORM_H

#include "spells/classes/warrior/Warrior.h"
#include "data/dbc/DBCEnums.h"

/**
 * @file Bladestorm.h
 * @brief Bladestorm: the leaves of Bladestorm.cpp.
 *
 * Bladestorm (46924) casts its whirlwind (50622, which triggers the off-hand's 95738 when he holds two weapons) at his
 * own place every second for 6 s, the first at the apply. The 4.3.4 client's text reads "cannot be stopped unless
 * killed or disarmed": the aura's mechanic immunity mask leaves out the disarm (Spells::ImmunityMaskOf), so a disarm
 * lands, and Bladestorm.cpp ends the aura at its next tick when he holds one: the retail 4.3.4 sniff (build 15595,
 * 2012-05-28) shows the disarm 109 ms in and the aura gone at 999 ms, the second tick, with no whirlwind of that tick.
 * The whirlwind starts the warrior's procs as a cast of his own does (the 50622 row of
 * Spells::TriggeredCastStartsProcs).
 *
 * The client gives the whirlwind 150 percent weapon damage and the off-hand's one 75: half of the main hand's, so the
 * off hand is halved there already. The weapon damage step halves an off-hand weapon's damage once more, so the off
 * hand's percent is doubled, as the death knight's off-hand strikes double their halved fixed part. Whirlwind (1680,
 * 44949) holds one percent for both hands and keeps that half.
 */

namespace Warrior
{
    /// Registers the aura's row and the off-hand hit's row on `registry`; answers 2, the rows registered.
    uint32 RegisterBladestorm(SpellHandlerRegistry& registry);

    /// Bladestorm.
    uint32 const BLADESTORM = 46924;

    /// The whirlwind the aura casts each second, and the off-hand's one it triggers.
    uint32 const BLADESTORM_WHIRLWIND = 50622;
    uint32 const BLADESTORM_WHIRLWIND_OFF_HAND = 95738;

    /// The off-hand hit's weapon percent as the weapon damage step takes it, which halves the off hand's damage itself.
    int32 BladestormOffHandPercent(int32 percent);

    /// Whether `spellId` is one of the two casts of a Bladestorm tick.
    bool IsBladestormTick(uint32 spellId);

    /// Whether the tick of the aura's effect `effIndex` ends the aura instead of casting: the periodic trigger (effect 0)
    /// of a warrior who holds a disarm (`disarmed`).
    bool BladestormTickEnds(SpellEffectIndex effIndex, bool disarmed);
}

#endif
