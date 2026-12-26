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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_SHIFTING_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_SHIFTING_H

#include "data/dbc/DBCEnums.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/druid/Druid.h"

struct AuraApplyContext;
struct AuraRemoveContext;
struct SpellEntry;

/**
 * @file Shifting.h
 * @brief What a shift of form frees a druid of: his slows, and in some shifts his roots. It follows the forms through
 * Forms.cpp's WATCHERS and registers no row of its own.
 */

namespace Druid
{
    /// Disentanglement, the Restoration tree's passive: a shift ends roots too.
    uint32 const DISENTANGLEMENT = 96429;

    /// Whether a shift into or out of `form` ends roots: Moonkin Form always, any form with Disentanglement.
    bool ShiftEndsRoots(ShapeshiftForm form, bool disentanglement);

    /// Whether a shift ends a slow: not one with a mechanic of MECHANIC_NOT_REMOVED_BY_SHAPESHIFT, and not a daze
    /// without a mechanic (icon 15, no dispel type, no snare mechanic).
    bool ShiftEndsSlow(SpellEntry const& slow);

    /// He entered `form`: the slows a shift ends come off, and the roots when ShiftEndsRoots says so.
    void ShiftingEntered(AuraApplyContext& ctx, ShapeshiftForm form);

    /// He left `form`: the same.
    void ShiftingLeft(AuraRemoveContext& ctx, ShapeshiftForm form);

    /// Shifting has no row of its own; answers 0.
    uint32 RegisterShifting(SpellHandlerRegistry& registry);
}

#endif
