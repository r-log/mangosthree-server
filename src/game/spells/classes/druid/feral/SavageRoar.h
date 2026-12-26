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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_SAVAGEROAR_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_SAVAGEROAR_H

#include "data/dbc/SharedDefines.h"
#include "spells/classes/druid/Druid.h"

struct AuraApplyContext;

/**
 * @file SavageRoar.h
 * @brief Savage Roar (52610): in Cat Form the druid holds its buff 62071, from the Roar itself or on entering the form
 * while the Roar stands, Nefarian's forced Cat Form (23398) included. The form's end takes 62071 off by its stance.
 */

namespace Druid
{
    /// Entering Cat Form with the Roar standing casts 62071; a player's alone.
    void SavageRoarEntered(AuraApplyContext& ctx, ShapeshiftForm form);

    /// The AuraApply and AuraRemove rows of 52610 and the AuraApply row of 23398; answers 3.
    uint32 RegisterSavageRoar(SpellHandlerRegistry& registry);
}

#endif
