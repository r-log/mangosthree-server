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

#include "spells/classes/deathknight/frost/HowlingBlast.h"
#include "data/dbc/DBCStructure.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const HOWLING_BLAST = 49184;

    /// Every unit but the one he chose takes the spell's share (its third effect's value, percent) of the whole hit,
    /// the attack power part included, however many there are.
    SpellHandlerOutcome<void> HowlingBlastHit(PreHitContext& ctx)
    {
        if (ctx.castTarget && &ctx.target != ctx.castTarget)
        {
            ctx.ScaleHit(float(ctx.spell.CalculateSimpleValue(EFFECT_INDEX_2)) / 100.0f);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterHowlingBlast(SpellHandlerRegistry& registry)
{
    return RegisterScript<PreHitHook>(registry, HOWLING_BLAST, &HowlingBlastHit) ? 1 : 0;
}
