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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_PULVERIZE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_PULVERIZE_H

#include "spells/classes/druid/Druid.h"

/**
 * @file Pulverize.h
 * @brief Pulverize (80313): a weapon strike that takes the druid's own Lacerate off its target, hits harder for each
 * application it takes and gives him critical strike chance (80951) for each.
 */

namespace Druid
{
    /// What `stacks` applications add to the strike: `percent` of `perStack` for each, rounded once.
    int32 PulverizeFlat(int32 perStack, int32 percent, uint32 stacks);
    /// The critical strike chance of 80951 for `stacks` applications, `perStack` for each.
    int32 PulverizeCrit(int32 perStack, uint32 stacks);

    /// The EffectValue and AfterHit rows of 80313; answers 2.
    uint32 RegisterPulverize(SpellHandlerRegistry& registry);
}

#endif
