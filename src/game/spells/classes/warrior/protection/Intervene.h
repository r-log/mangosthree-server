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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_INTERVENE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_INTERVENE_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Intervene.h
 * @brief What Intervene does to the threat of the friend it protects: the leaf of Intervene.cpp.
 *
 * Intervene.cpp registers two rows. The first is at the aura-apply hook of Intervene's buff (3411): once the buff stands
 * on the protected friend, the friend casts Intervene's threat cut (59667: effect 125, minus 10 percent of his threat on
 * each enemy) on himself, triggered. No effect of the client's data names that spell, so nothing else casts it. The
 * second is at the select-targets hook of the cut: its area takes every hostile unit within 100 yards of the friend, and
 * the row keeps only those whose threat list holds the friend, so that a unit with no threat of his is not hit and loses
 * no stealth to a cast that cuts nothing. The spell tables give Intervene its charge speed (Spells::ChargeSpeed), not
 * this file.
 */

namespace Warrior
{
    /// Registers the Intervene rows on `registry`; answers 2, the rows registered.
    uint32 RegisterIntervene(SpellHandlerRegistry& registry);

    /// The buff the warrior puts on the protected friend (the row's key).
    uint32 const INTERVENE_BUFF = 3411;
    /// Intervene's threat cut, cast by the protected friend at himself.
    uint32 const INTERVENE_THREAT_CUT = 59667;
}

#endif
