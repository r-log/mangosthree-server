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

#include "spells/classes/hunter/survival/Deterrence.h"
#include "entities/unit/UnitDefines.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"

namespace
{
    SpellHandlerOutcome<void> DeterrenceCast(LaunchContext& ctx)
    {
        ctx.CastTriggered(ctx.caster, Hunter::DETERRENCE_REFLECT);
        ctx.CastTriggered(ctx.caster, Hunter::DETERRENCE_DAMAGE_REDUCTION);
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> DeterrenceRemoved(AuraRemoveContext& ctx)
    {
        // a new cast replaces the old aura after it has cast the two again: they stay
        if (ctx.mode != AURA_REMOVE_BY_STACK)
        {
            ctx.RemoveAuraOfCaster(ctx.target, Hunter::DETERRENCE_REFLECT);
            ctx.RemoveAuraOfCaster(ctx.target, Hunter::DETERRENCE_DAMAGE_REDUCTION);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::RegisterDeterrence(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<LaunchHook>(registry, DETERRENCE, &DeterrenceCast) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, DETERRENCE, &DeterrenceRemoved) ? 1 : 0;
    return rows;
}
