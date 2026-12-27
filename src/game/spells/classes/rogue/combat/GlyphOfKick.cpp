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
 * @file GlyphOfKick.cpp
 * @brief Glyph of Kick: 4 s more on Kick (the client's modifier), 6 s off it again when the Kick stops a cast.
 */

#include "spells/classes/rogue/combat/GlyphOfKick.h"
#include "data/dbc/DBCStructure.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const GLYPH_OF_KICK = 56805;
    uint32 const KICK = 1766;

    /// Kick deals no damage: its hit carries the interrupt mark when it stopped a cast.
    SpellHandlerOutcome<bool> OnInterruptedCast(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell && ctx.procSpell->ID == KICK &&
                                                 SpellMgr::InterruptedACast(ctx.procEx));
    }

    /// Effect 1 holds the milliseconds that come back; effect 0 is the client's modifier.
    SpellHandlerOutcome<SpellAuraProcResult> GiveCooldownBack(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1)
        {
            return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        ctx.ShortenCooldown(KICK, uint32(ctx.triggerAmount));
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Rogue::RegisterGlyphOfKick(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, GLYPH_OF_KICK, &OnInterruptedCast) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, GLYPH_OF_KICK, &GiveCooldownBack) ? 1 : 0;
    return rows;
}
