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

#include "spells/classes/druid/balance/Hurricane.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const HURRICANE = 16914;
    uint32 const GLYPH_OF_HURRICANE = 54831;

    /// Glyph of Hurricane: the storm's slow.
    SpellHandlerOutcome<void> HurricaneSlow(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0 && ctx.caster)
        {
            if (SpellAuraHolder* glyph = ctx.caster->Auras().GetSpellAuraHolder(GLYPH_OF_HURRICANE))
            {
                ctx.amount = AuraHandle(*glyph).Amount(EFFECT_INDEX_0);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::RegisterHurricane(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraAmountHook>(registry, HURRICANE, &HurricaneSlow) ? 1 : 0;
}
