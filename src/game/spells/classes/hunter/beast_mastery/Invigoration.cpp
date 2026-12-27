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
 * @file Invigoration.cpp
 * @brief The focus a critical Basic Attack gives the hunter.
 */

#include "spells/classes/hunter/beast_mastery/Invigoration.h"
#include "spells/classes/hunter/Hunter.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const INVIGORATION_PROC = 53412;
    uint32 const INVIGORATION_FOCUS = 53398;

    /// The effect's target is the pet's master, who gives himself the focus of the rank he holds.
    SpellHandlerOutcome<void> Invigorate(DummyEffectContext& ctx)
    {
        if (ctx.target)
        {
            int32 const amount = Hunter::HeldRankAmount(*ctx.target, { 53253, 53252 }, EFFECT_INDEX_0);
            if (amount > 0)
            {
                int32 const basePoints[MAX_EFFECT_INDEX] = { amount, 0, 0 };
                ctx.target->CastCustomSpell(ctx.target, INVIGORATION_FOCUS, &basePoints[EFFECT_INDEX_0], NULL, NULL,
                                            true);
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Hunter::RegisterInvigoration(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, INVIGORATION_PROC, &Invigorate) ? 1 : 0;
}
