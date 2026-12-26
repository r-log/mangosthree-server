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

#include "spells/classes/druid/restoration/HealingTouch.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const HEALING_TOUCH = 5185;
    uint32 const GLYPH_OF_HEALING_TOUCH = 54825;
    uint32 const NATURES_SWIFTNESS = 17116;

    /// Glyph of Healing Touch.
    SpellHandlerOutcome<void> HealingTouchCast(AfterCastContext& ctx)
    {
        if (SpellAuraHolder* glyph = ctx.caster.Auras().GetSpellAuraHolder(GLYPH_OF_HEALING_TOUCH))
        {
            int32 const seconds = AuraHandle(*glyph).Amount(EFFECT_INDEX_0);
            if (seconds > 0)
            {
                ctx.ShortenCooldown(NATURES_SWIFTNESS, uint32(seconds) * IN_MILLISECONDS);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::RegisterHealingTouch(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterCastHook>(registry, HEALING_TOUCH, &HealingTouchCast) ? 1 : 0;
}
