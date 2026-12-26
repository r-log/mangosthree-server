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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_ASTRALALIGNMENT_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_ASTRALALIGNMENT_H

#include "Platform/Define.h"
#include "spells/classes/druid/Druid.h"

struct AuraApplyContext;

/**
 * @file AstralAlignment.h
 * @brief Tier 11, four pieces (90163): each Eclipse gives Astral Alignment (90164) at its full three stacks of
 * critical strike chance, and each direct critical strike with a spell takes one stack.
 */

namespace Druid
{
    /// An Eclipse began: a druid with the set bonus gets Astral Alignment, every stack of it. A watcher of
    /// Eclipse.cpp; a login's apply gives nothing.
    void AstralAlignmentBegins(AuraApplyContext& ctx, bool solar);

    /// Registers the proc rows of Astral Alignment; answers 2.
    uint32 RegisterAstralAlignment(SpellHandlerRegistry& registry);
}

#endif
