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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_SACREDSHIELD_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_SACREDSHIELD_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file SacredShield.h
 * @brief Sacred Shield (the Retribution talent, 85285): the leaves of SacredShield.cpp.
 *
 * SacredShield.cpp registers a check-proc row on the talent. Its text in the 4.3.4 client data reads "When reduced
 * below 30% health, you gain the Sacred Shield effect [...] This effect cannot occur more than once every 60 sec":
 * the aura's proc is the client's own (every hit the paladin takes, 100 percent, casting the absorb 96263) and the
 * once a minute is the proc cooldown of the world database's row for 85285 (the talent's own 30,000 ms field is not
 * the live value). The row answers the first half: a hit whose procs come before its damage (the paladin's health is
 * not yet reduced) is let through only when it takes health off him (an absorb that took it whole is no reduction) and
 * leaves him below 30 percent of his maximum health.
 */

namespace Paladin
{
    /// The share of his maximum health below which a hit gives Sacred Shield: 30 percent, the text of 85285.
    inline constexpr int32 SACRED_SHIELD_HEALTH_PERCENT = 30;

    /// Registers Sacred Shield's check-proc row (85285) on `registry`; answers 1, the rows registered.
    uint32 RegisterSacredShield(SpellHandlerRegistry& registry);
}

#endif
