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

#include "spells/classes/paladin/holy/LayOnHands.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Lay on Hands: the heal of the paladin's maximum health, at himself or a friend.
    uint32 const LAY_ON_HANDS = 633;
    /// Glyph of Divinity: its one effect holds the percent of the paladin's maximum mana Lay on Hands gives him, and
    /// the spell it casts, 54986, is the energize of that percent of the maximum mana.
    uint32 const GLYPH_OF_DIVINITY = 54939;
    uint32 const GLYPH_OF_DIVINITY_MANA = 54986;

    /// 633: Lay on Hands: before the unit it hits takes the spell's effects, Forbearance and its companion aura are
    /// cast at that unit.
    SpellHandlerOutcome<void> LayOnHandsPreHit(PreHitContext& ctx)
    {
        Paladin::PlaceForbearance(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 633, once the cast is over: a paladin who holds Glyph of Divinity casts its energize at himself, with the
    /// percent the glyph holds (the energize is a percent of the maximum mana, so the glyph's 10 is its effect's
    /// value).
    SpellHandlerOutcome<void> LayOnHandsAfterCast(AfterCastContext& ctx)
    {
        if (SpellAuraHolder* glyph = ctx.caster.Auras().GetSpellAuraHolder(GLYPH_OF_DIVINITY))
        {
            int32 const percent = AuraHandle(*glyph).Amount(EFFECT_INDEX_0);
            if (percent > 0)
            {
                int32 const basePoints[MAX_EFFECT_INDEX] = { percent, 0, 0 };
                ctx.CastTriggered(ctx.caster, GLYPH_OF_DIVINITY_MANA, basePoints);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterLayOnHands(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<PreHitHook>(registry, LAY_ON_HANDS, &LayOnHandsPreHit) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, LAY_ON_HANDS, &LayOnHandsAfterCast) ? 1 : 0;
    return rows;
}
