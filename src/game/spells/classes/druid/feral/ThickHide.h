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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_THICKHIDE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_THICKHIDE_H

#include "data/dbc/SharedDefines.h"
#include "spells/classes/druid/Druid.h"

struct AuraApplyContext;
struct AuraRemoveContext;

/**
 * @file ThickHide.h
 * @brief Thick Hide (16929, 16930, 16931): in Bear Form, 62069 raises the armour of his items by the second effect of
 * the rank held (26, 52 or 78%), beside what the rank and the form raise it by.
 */

namespace Druid
{
    /// The talent's ranks, the highest first.
    uint32 const THICK_HIDE[] = { 16931, 16930, 16929 };

    uint32 const THICK_HIDE_BEAR = 62069;

    /// The percent `rank` gives in Bear Form: its second effect's value; 0 for a spell the client's data lacks.
    int32 ThickHideArmor(uint32 rank);

    /// The watchers of the forms (Forms.cpp): 62069 set for the form he wears now.
    void EnterFormWithThickHide(AuraApplyContext& ctx, ShapeshiftForm form);
    void LeaveFormWithThickHide(AuraRemoveContext& ctx, ShapeshiftForm form);

    /// The AuraApply and AuraRemove rows of the three ranks; answers 6.
    uint32 RegisterThickHide(SpellHandlerRegistry& registry);
}

#endif
