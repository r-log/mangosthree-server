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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_TREEOFLIFE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_TREEOFLIFE_H

#include "data/dbc/SharedDefines.h"
#include "spells/classes/druid/Druid.h"

struct AuraApplyContext;
struct AuraRemoveContext;

/**
 * @file TreeOfLife.h
 * @brief Tree of Life: the two passives the form holds, and a Lifebloom's stacks moving between Lifebloom (33763) and
 * the Lifebloom the form casts in its place (94447).
 */

namespace Druid
{
    /// The AuraApply rows of both Lifeblooms; answers 2. The form itself is followed through Forms.cpp.
    uint32 RegisterTreeOfLife(SpellHandlerRegistry& registry);

    /// Tree of Life entered: he casts the form's passives 81097 and 81098 on himself.
    void TreeEntered(AuraApplyContext& ctx, ShapeshiftForm form);

    /// Tree of Life left: both passives go.
    void TreeLeft(AuraRemoveContext& ctx, ShapeshiftForm form);

    /// The stacks of the Lifebloom cast over one of `held` stacks of the other: one more, at most `limit`; 0 for 0.
    uint32 MovedStacks(uint32 held, uint32 limit);
}

#endif
