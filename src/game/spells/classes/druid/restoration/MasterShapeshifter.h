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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_MASTERSHAPESHIFTER_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_MASTERSHAPESHIFTER_H

#include "data/dbc/SharedDefines.h"
#include "spells/classes/druid/Druid.h"

struct AuraApplyContext;
struct AuraRemoveContext;

/**
 * @file MasterShapeshifter.h
 * @brief Master Shapeshifter (48411): a buff for the form worn (Bear, Cat, Moonkin) and the talent's own healing,
 * which the client's exclude mask leaves to caster and Tree of Life Form. The buffs hold no value in the client's
 * data: the amount is the talent's.
 */

namespace Druid
{
    uint32 const MASTER_SHAPESHIFTER = 48411;

    /// The buffs: 48418 in Bear Form, 48420 in Cat Form, 48421 in Moonkin Form.
    uint32 const MASTER_SHAPESHIFTER_BUFFS[] = { 48418, 48420, 48421 };

    /// The buff Master Shapeshifter gives in `form`; 0 in every other form.
    uint32 MasterShapeshifterBuff(ShapeshiftForm form);

    /// Whether the client's exclude mask of a spell leaves `form` out; false for no form.
    bool ExcludedIn(uint32 excludeMask, ShapeshiftForm form);

    /// The watchers of the forms (Forms.cpp): the buffs and the healing set for the form he wears now.
    void EnterFormAsMasterShapeshifter(AuraApplyContext& ctx, ShapeshiftForm form);
    void LeaveFormAsMasterShapeshifter(AuraRemoveContext& ctx, ShapeshiftForm form);

    /// The AuraApply and AuraRemove rows of the talent: a login in form, a talent learned in form and a talent reset.
    /// Answers 2.
    uint32 RegisterMasterShapeshifter(SpellHandlerRegistry& registry);
}

#endif
