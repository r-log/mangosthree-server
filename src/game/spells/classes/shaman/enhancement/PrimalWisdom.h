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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_PRIMALWISDOM_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_PRIMALWISDOM_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file PrimalWisdom.h
 * @brief Primal Wisdom (51522): the mana (5 percent of the base mana, 63375) a melee attack of the shaman gives: the
 * leaves of PrimalWisdom.cpp.
 *
 * The talent's aura (proc type 0x14, a chance of 40 percent) takes its mask from effect 1: Stormstrike (17364) alone.
 * Stormstrike's own cast deals no damage and its weapon hits (32175, 32176) are two other spells, so the mask rolls the
 * talent on the cast and on neither hit, where the 4.3.4 text says "your melee attacks" and the retail capture shows the
 * mana after each Stormstrike. PrimalWisdom.cpp registers a check-proc row on 51522 that admits the hits of Stormstrike's
 * main hand (32175) and off hand (32176), of Lava Lash (60103) and of Primal Strike (73899), answering Return(true) for
 * them as the aura's mask names none of the four; Stormstrike's own event (17364) is refused, so that one Stormstrike
 * rolls once for each hit and not for its cast; every other event (a white swing has no spell) is the engine's own. The
 * roll stays the engine's: the aura's 40 percent is drawn before the row is asked.
 */

namespace Shaman
{
    /// Registers the check-proc row of Primal Wisdom (51522) on `registry`; answers 1, the rows registered.
    uint32 RegisterPrimalWisdom(SpellHandlerRegistry& registry);

    /// Whether the event is one of the four hits Primal Wisdom admits: `procSpell` (0 for none) is Stormstrike's
    /// main-hand hit (32175) or off-hand hit (32176), Lava Lash (60103) or Primal Strike (73899), and `castEnd` is false
    /// (the event is the hit's, not the cast's end).
    bool PrimalWisdomAdmits(uint32 procSpell, bool castEnd);

    /// Whether the event is refused: any event of Stormstrike (17364), and the cast end of one of the four hits.
    bool PrimalWisdomRefuses(uint32 procSpell, bool castEnd);
}

#endif
