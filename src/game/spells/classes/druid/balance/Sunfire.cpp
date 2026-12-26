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
 * @file Sunfire.cpp
 * @brief The swap of the Moonfire button while Eclipse (Solar) is held.
 */

#include "spells/classes/druid/balance/Sunfire.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"

namespace
{
    uint32 const SUNFIRE = 93402;
    uint32 const SUNFIRE_TALENT = 93401;
    uint32 const BUTTON_SWAP = 94338;       ///< overrides Moonfire's button; the client holds no spell to swap in
}

void Druid::SunfireBegins(AuraApplyContext& ctx, bool solar)
{
    // a loaded Eclipse brings its saved swap with it
    if (solar && !ctx.target.IsLoading() && ctx.target.Auras().HasAura(SUNFIRE_TALENT))
    {
        int32 basePoints[MAX_EFFECT_INDEX] = { int32(SUNFIRE), 0, 0 };
        ctx.CastTriggered(ctx.target, BUTTON_SWAP, basePoints);
    }
}

void Druid::SunfireEnds(AuraRemoveContext& ctx, bool solar)
{
    if (solar)
    {
        ctx.RemoveAura(ctx.target, BUTTON_SWAP);
    }
}

uint32 Druid::RegisterSunfire(SpellHandlerRegistry& /*registry*/)
{
    return 0;
}
