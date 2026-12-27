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


#include "spells/classes/hunter/marksmanship/ConcussiveShot.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const CONCUSSIVE_SHOT = 5116;
    uint32 const GLYPH_OF_CONCUSSIVE_SHOT = 56851;

    SpellHandlerOutcome<void> ConcussiveShotAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_1)
        {
            bool const glyph = ctx.caster && ctx.caster->Auras().HasAura(GLYPH_OF_CONCUSSIVE_SHOT);
            ctx.amount = Hunter::ConcussiveCap(ctx.amount, glyph);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Hunter::ConcussiveCap(int32 value, bool glyph)
{
    return glyph ? value : 0;
}

uint32 Hunter::RegisterConcussiveShot(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraAmountHook>(registry, CONCUSSIVE_SHOT, &ConcussiveShotAmount) ? 1 : 0;
}
