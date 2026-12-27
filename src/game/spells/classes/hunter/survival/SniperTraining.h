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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_SNIPERTRAINING_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_SNIPERTRAINING_H

#include "Platform/Define.h"
#include "spells/classes/hunter/Hunter.h"

/**
 * @file SniperTraining.h
 * @brief Sniper Training (53302 to 53304): after standing for the talent's seconds the hunter gets its 15 s buff,
 * and gets it anew every 5 s for as long as he stands.
 */

namespace Hunter
{
    /// Whether the buff is due at the `stood`-th second of standing: at `needed`, then every 5 s.
    bool SniperTrainingIsDue(int32 stood, int32 needed);

    /// Registers the periodic rows of the three ranks; answers 3.
    uint32 RegisterSniperTraining(SpellHandlerRegistry& registry);
}

#endif
