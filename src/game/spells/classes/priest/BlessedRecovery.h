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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PRIEST_BLESSEDRECOVERY_H
#define MANGOSSERVER_SPELLS_CLASSES_PRIEST_BLESSEDRECOVERY_H

#include "spells/classes/priest/Priest.h"

/**
 * @file BlessedRecovery.h
 * @brief Blessed Recovery (27811, 27815, 27816), the old Holy talent no skill line, talent or glyph teaches in the
 * 4.3.4 data: the leaf of BlessedRecovery.cpp.
 *
 * BlessedRecovery.cpp registers one proc row on each of the three ranks: a unit that holds one casts the rank's heal
 * over time at himself (GetBlessedRecoveryProcSpell), for a third of the rank's percent of the damage it took
 * (BlessedRecoveryPoints) plus what the running heal still holds.
 */

namespace Priest
{
    /// Registers Blessed Recovery's on-proc rows on `registry`; answers 3, the rows registered.
    uint32 RegisterBlessedRecovery(SpellHandlerRegistry& registry);

    /// The base point of the rank's heal over time: a third of `percent` of `damage`, the fractions dropped, plus
    /// `running`, the amount of the heal the unit already holds (each critical strike adds to it, patch 3.0.2).
    int32 BlessedRecoveryPoints(uint32 damage, int32 percent, int32 running);
}

#endif
