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
 * @file Blackjack.cpp
 * @brief Blackjack: Groggy on a target whose Sap ends.
 */

#include "spells/classes/rogue/assassination/Blackjack.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const SAP = 6770;

    SpellHandlerOutcome<void> SapEnds(AuraRemoveContext& ctx)
    {
        if (!ctx.caster || !Rogue::GroggyFollows(ctx.mode) || !ctx.target.IsAlive() || !ctx.target.IsInWorld())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        // the talent's rank and the Groggy it leaves
        uint32 const rank = Rogue::HeldRank(*ctx.caster, { 79125, 79123 });
        if (rank)
        {
            ctx.CastTriggeredFrom(*ctx.caster, ctx.target, rank == 79125 ? 79126 : 79124);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Rogue::GroggyFollows(AuraRemoveMode mode)
{
    switch (mode)
    {
        case AURA_REMOVE_BY_DEFAULT:
        case AURA_REMOVE_BY_CANCEL:
        case AURA_REMOVE_BY_DISPEL:
        case AURA_REMOVE_BY_SHIELD_BREAK:
        case AURA_REMOVE_BY_EXPIRE:
        case AURA_REMOVE_BY_DAMAGE:
        case AURA_REMOVE_BY_TRACKING:
        case AURA_REMOVE_BY_TARGET_LIMIT:
            return true;
        case AURA_REMOVE_BY_STACK:
        case AURA_REMOVE_BY_DEATH:
        case AURA_REMOVE_BY_DELETE:
        case AURA_REMOVE_BY_LEAVING_MAP:
            return false;
    }
    return false;
}

uint32 Rogue::RegisterBlackjack(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraRemoveHook>(registry, SAP, &SapEnds) ? 1 : 0;
}
