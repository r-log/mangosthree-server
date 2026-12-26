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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FORMS_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FORMS_H

#include "data/dbc/DBCEnums.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/druid/Druid.h"

struct AuraApplyContext;
struct AuraRemoveContext;

/**
 * @file Forms.h
 * @brief The druid's forms: the one AuraApply and AuraRemove row of each form spell, and the mechanics that follow
 * them.
 *
 * A hook and spell pair holds one body and several mechanics follow the forms, so Forms.cpp owns the form rows and
 * hands them on to its WATCHERS. A mechanic follows the forms through a line there, never through a second
 * registration.
 */

namespace Druid
{
    /// A mechanic that follows the forms. `before` runs before the form's holder is on him (his powers and his old form
    /// are still there), `entered` once it is (his form word is the new one), `left` once it is off him (the word is
    /// FORM_NONE). A swap runs `before` of the new form, `left` of the old one, `entered` of the new one.
    struct FormWatcher
    {
        void (*before)(AuraApplyContext& ctx, ShapeshiftForm form);
        void (*entered)(AuraApplyContext& ctx, ShapeshiftForm form);
        void (*left)(AuraRemoveContext& ctx, ShapeshiftForm form);     ///< any of the three may be NULL
    };

    /// Cat, Bear, Travel, Aquatic, Moonkin, Tree of Life, Flight and Swift Flight Form.
    uint32 const FORM_SPELLS[] = { 768, 5487, 783, 1066, 24858, 33891, 33943, 40120 };

    /// The form a form spell gives; FORM_NONE for any other spell.
    ShapeshiftForm FormOfSpell(uint32 spellId);

    /// The AuraApply and AuraRemove rows of the eight form spells; answers 16.
    uint32 RegisterForms(SpellHandlerRegistry& registry);
}

#endif
