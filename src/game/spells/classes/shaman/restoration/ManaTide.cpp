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

#include "spells/classes/shaman/restoration/ManaTide.h"
#include "entities/Unit.h"
#include "DBCStores.h"

#include <cstdint>

namespace
{
    /// Mana Tide Totem (16190): effect 0 summons the totem, effect 1 holds the percent of the caster's health it has.
    uint32 const MANA_TIDE_TOTEM = 16190;

    /// 16190 effect 0: the summon's value, which Spell::DoSummonTotem reads as the totem's health, is the caster's
    /// maximum health times effect 1's value (10) over 100 (Shaman::ManaTideHealth).
    SpellHandlerOutcome<void> ManaTideSummonValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellEntry const* totem = sSpellStore.LookupEntry(MANA_TIDE_TOTEM);
        uint32 const health = totem ? Shaman::ManaTideHealth(ctx.caster.GetMaxHealth(), totem->CalculateSimpleValue(EFFECT_INDEX_1)) : 0;
        if (health)
        {
            ctx.value = health > uint32(INT32_MAX) ? INT32_MAX : int32(health);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterManaTide(SpellHandlerRegistry& registry)
{
    return RegisterScript<EffectValueHook>(registry, MANA_TIDE_TOTEM, &ManaTideSummonValue) ? 1 : 0;
}

uint32 Shaman::ManaTideHealth(uint32 maxHealth, int32 percent)
{
    if (percent <= 0)
    {
        return 0;
    }
    return uint32(uint64_t(maxHealth) * uint64_t(percent) / 100);
}
