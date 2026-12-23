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

#include "spells/classes/warrior/arms/GlyphOfHeroicThrow.h"
#include "data/dbc/DBCStructure.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 58357 (Glyph of Heroic Throw): Return(true) for an event of Heroic Throw, which sets it past the class-mask
    /// test, and Return(false) for every other event, so Heroic Strike and the creature strikes of the same mask do
    /// not start it.
    SpellHandlerOutcome<bool> GlyphCheckProc(CheckProcContext& ctx)
    {
        bool const fromHeroicThrow = ctx.procSpell && Warrior::GlyphOfHeroicThrowProcsFrom(ctx.procSpell->ID);
        return SpellHandlerOutcome<bool>::Return(fromHeroicThrow);
    }
}

uint32 Warrior::RegisterGlyphOfHeroicThrow(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, GLYPH_OF_HEROIC_THROW, &GlyphCheckProc);
}

bool Warrior::GlyphOfHeroicThrowProcsFrom(uint32 spellId)
{
    return spellId == HEROIC_THROW;
}
