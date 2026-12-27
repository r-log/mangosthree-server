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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_BEAST_MASTERY_CROUCHINGTIGER_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_BEAST_MASTERY_CROUCHINGTIGER_H

#include "data/dbc/DBCEnums.h"
#include "Platform/Define.h"
#include "spells/classes/hunter/Hunter.h"

/**
 * @file CrouchingTiger.h
 * @brief Crouching Tiger, Hidden Chimera (82898, 82899): hits the hunter takes shorten Disengage and Deterrence.
 */

namespace Hunter
{
    /// Which effect a taken hit works through, from its proc flags: 0 melee (Disengage), 1 ranged or spell
    /// (Deterrence).
    SpellEffectIndex CrouchingTigerEffect(uint32 procFlag);

    /// Registers the proc rows of both ranks; answers 2.
    uint32 RegisterCrouchingTiger(SpellHandlerRegistry& registry);
}

#endif
