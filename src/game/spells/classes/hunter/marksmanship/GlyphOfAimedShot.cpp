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

/**
 * @file GlyphOfAimedShot.cpp
 * @brief Glyph of Aimed Shot: focus only for a critical Aimed Shot, the free one too.
 */

#include "spells/classes/hunter/marksmanship/GlyphOfAimedShot.h"
#include "spells/classes/hunter/Hunter.h"
#include "data/dbc/DBCStructure.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const GLYPH_OF_AIMED_SHOT = 56824;
    uint32 const AIMED_SHOT = 19434;
    uint32 const AIMED_SHOT_FREE = 82928;       ///< Aimed Shot!, the instant one that Master Marksman gives

    SpellHandlerOutcome<bool> OnAimedShotCritical(CheckProcContext& ctx)
    {
        bool const aimed = ctx.procSpell &&
                           (ctx.procSpell->ID == AIMED_SHOT || ctx.procSpell->ID == AIMED_SHOT_FREE);
        return SpellHandlerOutcome<bool>::Return(aimed && (ctx.procEx & PROC_EX_CRITICAL_HIT) != 0);
    }
}

uint32 Hunter::RegisterGlyphOfAimedShot(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, GLYPH_OF_AIMED_SHOT, &OnAimedShotCritical) ? 1 : 0;
}
