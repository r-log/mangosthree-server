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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_REPENTANCE_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_REPENTANCE_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file Repentance.h
 * @brief Repentance (the Retribution talent, 20066): the leaves of Repentance.cpp.
 *
 * Repentance.cpp registers a check-proc row on the spell. Its text in the 4.3.4 client data reads "incapacitating them
 * for up to 60 sec. Any damage from sources other than Censure will awaken the target": the stun holds one proc charge
 * and, in its proc flags, every kind of hit taken, the positive spell hits (a direct heal, an area heal) among them, so
 * the engine spends the charge at the first event of any kind: a damaging hit, a tick of Censure (31803) or a heal.
 * The row refuses the events that are no damage (an event without PROC_FLAG_TAKEN_ANY_DAMAGE, which every damaging
 * melee hit, spell hit and tick carries and a heal never does), the events of Censure, which the text exempts (the
 * retail 4.3.4 sniff, build 15595, 2012-05-28: Censure ticks at 156 and 3,120 ms, packet 91957, and at 1,934 and
 * 4,508 ms, packet 149484, left it on), and those of a disease, which the live rule leaves out as it does Censure's:
 * any other damage wakes the target. A refused event spends no charge; every other event goes on to the engine's own
 * proc handling.
 */

namespace Paladin
{
    /// Registers Repentance's check-proc row (20066) on `registry`; answers 1, the rows registered.
    uint32 RegisterRepentance(SpellHandlerRegistry& registry);

    /// Whether a damage event of the spell `spellId` whose dispel type is `dispelType` leaves Repentance on: Censure's
    /// (31803) and a disease's (DISPEL_DISEASE). Any other spell, `spellId` 0 (a melee event) included, wakes
    /// the target.
    bool RepentanceKeptBy(uint32 spellId, uint32 dispelType);
}

#endif
