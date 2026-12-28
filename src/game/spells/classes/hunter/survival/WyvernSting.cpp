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

#include "spells/classes/hunter/survival/WyvernSting.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const WYVERN_STING = 19386;
    uint32 const WYVERN_STING_DAMAGE = 24131;
    /// The script word of the sleep the dispeller takes: a holder that holds it bites nobody.
    int32 const BACKLASH_SLEEP = 1;

    SpellHandlerOutcome<void> WyvernStingEnds(AuraRemoveContext& ctx)
    {
        if (!ctx.caster || ctx.caster->GetTypeId() != TYPEID_PLAYER || !ctx.target.IsAlive())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (Hunter::WyvernStingBites(ctx.mode))
        {
            if (ctx.aura.ScriptWord(EFFECT_INDEX_0) != BACKLASH_SLEEP)
            {
                ctx.CastTriggeredFrom(*ctx.caster, ctx.target, WYVERN_STING_DAMAGE);
            }
        }
        else if (ctx.mode == AURA_REMOVE_BY_DISPEL && ctx.dispeller)
        {
            // Noxious Stings' second effect, 25 or 50 percent
            int32 const percent = Hunter::HeldRankAmount(*ctx.caster, { 53296, 53295 }, EFFECT_INDEX_1);
            ctx.GiveAuraFor(*ctx.dispeller, Hunter::WyvernStingBacklash(ctx.aura.Duration(), percent),
                            BACKLASH_SLEEP);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Hunter::WyvernStingBites(AuraRemoveMode mode)
{
    switch (mode)
    {
        case AURA_REMOVE_BY_DEFAULT:
        case AURA_REMOVE_BY_CANCEL:
        case AURA_REMOVE_BY_SHIELD_BREAK:
        case AURA_REMOVE_BY_EXPIRE:
        case AURA_REMOVE_BY_DAMAGE:
            return true;
        case AURA_REMOVE_BY_STACK:
        case AURA_REMOVE_BY_DISPEL:
        case AURA_REMOVE_BY_DEATH:
        case AURA_REMOVE_BY_DELETE:
        case AURA_REMOVE_BY_TRACKING:
        case AURA_REMOVE_BY_TARGET_LIMIT:
        case AURA_REMOVE_BY_LEAVING_MAP:
            return false;
    }
    return false;
}

int32 Hunter::WyvernStingBacklash(int32 leftMs, int32 percent)
{
    return leftMs > 0 && percent > 0 ? int32(int64(leftMs) * percent / 100) : 0;
}

uint32 Hunter::RegisterWyvernSting(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraRemoveHook>(registry, WYVERN_STING, &WyvernStingEnds);
}
