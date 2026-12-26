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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_NATURESGRACE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_NATURESGRACE_H

#include "Platform/Define.h"
#include "spells/classes/druid/Druid.h"

struct AuraApplyContext;

/**
 * @file NaturesGrace.h
 * @brief Nature's Grace (16880, 61345, 61346): the spell haste a landed Moonfire, Sunfire, Insect Swarm or Regrowth
 * gives, once a minute, and the Eclipse that ends the minute.
 *
 * The talent's aura casts 16886 with its rank's percent; 16886 puts the minute's marker (93432) on the druid.
 */

namespace Druid
{
    /// Whether `spellId` starts Nature's Grace: Moonfire (8921), Sunfire (93402), Insect Swarm (5570) or
    /// Regrowth (8936), as the talent's text names them.
    bool FeedsNaturesGrace(uint32 spellId);

    /// An Eclipse ends the minute: the marker (93432) goes. A watcher of Eclipse.cpp; a login's apply ends nothing.
    void NaturesGraceReady(AuraApplyContext& ctx, bool solar);

    /// Registers the check-proc rows of the three ranks; answers 3.
    uint32 RegisterNaturesGrace(SpellHandlerRegistry& registry);
}

#endif
