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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_MOONKINFORM_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_MOONKINFORM_H

#include "data/dbc/SharedDefines.h"
#include "spells/classes/druid/Druid.h"

struct AuraApplyContext;
struct AuraRemoveContext;

/**
 * @file MoonkinForm.h
 * @brief What Moonkin Form gives the raid: Moonkin Aura, 5% spell haste (the form's text). The form passive 24905 is
 * Aura::HandleShapeshiftBoosts'.
 */

namespace Druid
{
    uint32 const MOONKIN_AURA = 24907;

    /// The watchers of the forms (Forms.cpp): he casts Moonkin Aura on himself as he enters Moonkin Form, and his own
    /// one goes as he leaves it.
    void EnterMoonkinForm(AuraApplyContext& ctx, ShapeshiftForm form);
    void LeaveMoonkinForm(AuraRemoveContext& ctx, ShapeshiftForm form);

    /// No rows of its own; answers 0.
    uint32 RegisterMoonkinForm(SpellHandlerRegistry& registry);
}

#endif
