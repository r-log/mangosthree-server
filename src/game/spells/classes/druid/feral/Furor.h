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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FUROR_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FUROR_H

#include "data/dbc/DBCEnums.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/druid/Druid.h"

struct AuraApplyContext;
struct AuraRemoveContext;

/**
 * @file Furor.h
 * @brief Furor, and what a shift does to energy and rage: a cat keeps of his energy what Furor allows, a bear starts
 * with no rage unless Furor gives him some and loses his rage as he leaves. It follows the forms through Forms.cpp's
 * WATCHERS and registers no row of its own.
 */

namespace Druid
{
    /// Furor's three ranks, the highest first: effect 0 holds the energy kept and the chance of rage.
    uint32 const FUROR_RANKS[] = { 17059, 17058, 17056 };
    uint32 const FUROR_RAGE = 17057;            ///< 10 rage on entering Bear Form
    uint32 const FUROR_ENERGY = 17099;          ///< the energy kept on entering Cat Form, given back as an energize

    /// The energy a cat starts with: what he had, up to Furor's amount.
    uint32 EnergyKept(uint32 before, int32 furor);

    /// Before the form is on him: Cat Form notes the energy he has, which the change of power type fills.
    void FurorBefore(AuraApplyContext& ctx, ShapeshiftForm form);

    /// Cat Form: his energy is what EnergyKept says. Bear Form: no rage, then Furor's chance of 10.
    void FurorEntered(AuraApplyContext& ctx, ShapeshiftForm form);

    /// He left Bear Form: his rage is lost.
    void FurorLeft(AuraRemoveContext& ctx, ShapeshiftForm form);

    /// Furor has no row of its own; answers 0.
    uint32 RegisterFuror(SpellHandlerRegistry& registry);
}

#endif
