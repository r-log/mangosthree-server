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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_RUNICRETURN_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_RUNICRETURN_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file RunicReturn.h
 * @brief Runic Return: the ids and leaves of RunicReturn.cpp.
 *
 * The passive 61257 is the four-piece bonus of Gladiator's Desecration (item sets 768 and 924): a snare or root that
 * hits its wearer gives him Runic Return (61258), runic power over 5 seconds. RunicReturn.cpp registers one on-proc
 * row on the passive.
 */

namespace DeathKnight
{
    /// Registers the passive's on-proc row on `registry`; answers 1, the rows registered.
    uint32 RegisterRunicReturn(SpellHandlerRegistry& registry);

    /// The passive, and the energize over time its proc casts at the death knight.
    uint32 const RUNIC_RETURN_PASSIVE = 61257;
    uint32 const RUNIC_RETURN_POWER = 61258;

    /// Whether an event answers: a spell (`bySpell`) that hit or crit (`procEx`), not the death knight's own
    /// (`own`), with a snare or root among its mechanics (`mechanicMask`, as GetAllSpellMechanicMask).
    bool RunicReturnAnswers(bool bySpell, uint32 procEx, bool own, uint32 mechanicMask);
}

#endif
