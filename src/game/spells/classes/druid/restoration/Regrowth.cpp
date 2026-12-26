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

#include "spells/classes/druid/restoration/Regrowth.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const REGROWTH = 8936;
    uint32 const GLYPH_OF_REGROWTH = 54743;

    /// Glyph of Regrowth. The tick comes before the holder's own time step in the same update, so a refresh at the last
    /// tick keeps the holder.
    SpellHandlerOutcome<void> RegrowthTick(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_1 && ctx.caster)
        {
            if (SpellAuraHolder* glyph = ctx.caster->Auras().GetSpellAuraHolder(GLYPH_OF_REGROWTH))
            {
                int32 const percent = AuraHandle(*glyph).Amount(EFFECT_INDEX_0);
                if (Druid::RegrowthRefreshes(ctx.target.GetHealth(), ctx.target.GetMaxHealth(), percent))
                {
                    ctx.aura.ResetDuration();
                }
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Druid::RegrowthRefreshes(uint32 health, uint32 maxHealth, int32 percent)
{
    return percent > 0 && uint64(health) * 100 <= uint64(maxHealth) * uint32(percent);
}

uint32 Druid::RegisterRegrowth(SpellHandlerRegistry& registry)
{
    return RegisterScript<PeriodicTickHook>(registry, REGROWTH, &RegrowthTick) ? 1 : 0;
}
