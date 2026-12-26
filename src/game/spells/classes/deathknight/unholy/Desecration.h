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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DESECRATION_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DESECRATION_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file Desecration.h
 * @brief Desecration: the ids and leaves of Desecration.cpp.
 *
 * Desecration is a talent of the Unholy tree (55666 and 55667). A Plague Strike, Scourge Strike or Necrotic Strike that
 * lands defiles the ground under its target; the world's spell_proc_event rows name those strikes and the talent's own
 * trigger spell (55741 or 68766) puts the ground there. The rank's tooltip: it does not trigger against targets that
 * are immune to movement-slowing effects. Desecration.cpp registers that refusal.
 */

namespace DeathKnight
{
    /// Registers the two ranks' check-proc rows on `registry`; answers 2, the rows registered.
    uint32 RegisterDesecration(SpellHandlerRegistry& registry);
}

#endif
