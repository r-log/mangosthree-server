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

#include "spells/classes/druid/feral/KingOfTheJungle.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const KING_OF_THE_JUNGLE[] = { 48492, 48494, 48495 };
    uint32 const ENRAGE_DAMAGE = 51185;
    uint32 const TIGERS_FURY_ENERGY = 51178;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Effect 0 is Enrage's (Enrage.cpp takes the buff off with it), effect 1 Tiger's Fury's; each casts with its own
    /// amount.
    ProcOutcome AddToEnrageOrTigersFury(OnProcContext& ctx)
    {
        if (!ctx.victim || (ctx.effIndex != EFFECT_INDEX_0 && ctx.effIndex != EFFECT_INDEX_1))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        uint32 const spellId = ctx.effIndex == EFFECT_INDEX_0 ? ENRAGE_DAMAGE : TIGERS_FURY_ENERGY;
        int32 const points[MAX_EFFECT_INDEX] = { ctx.triggerAmount, 0, 0 };
        bool const cast = ctx.CastTriggered(*ctx.victim, spellId, points);
        return ProcOutcome::Return(cast ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Druid::RegisterKingOfTheJungle(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, KING_OF_THE_JUNGLE, &AddToEnrageOrTigersFury);
}
