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

#include "spells/classes/warlock/demonology/Healthstone.h"
#include "spells/classes/warlock/demonology/Soulburn.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Healthstone: the use of the stone, an instant heal of the user.
    uint32 const HEALTHSTONE[] = { 6262 };

    /// Create Healthstone, whose one effect is a script effect, and the stone it makes: the Minor Healthstone, the only
    /// one the client's data holds (Improved Healthstone, which made the stone of a higher rank, is not in it).
    uint32 const CREATE_HEALTHSTONE[] = { 6201 };
    uint32 const HEALTHSTONE_ITEM = 5512;

    /// Soulburn: Healthstone, the user's extra maximum health for 8 s, whose first effect holds its percent (20).
    uint32 const SOULBURN_HEALTH[] = { 79437 };
    uint32 const SOULBURN_HEALTH_ID = 79437;

    /// 6262, effect 0: the heal's value is its own percent (45, the spell's data value) of the base health of a warlock
    /// at the user's level ("$basehp(9, $pl)": class 9 and the level of whoever uses the stone), rounded to the nearest
    /// whole as the retail heals read (17,183 of 38,184 at level 85). It replaces the value the engine reckoned; Glyph
    /// of Healthstone's percent is a modifier of the heal itself, which the engine applies after. A level the table
    /// holds no row of leaves the value as it was.
    SpellHandlerOutcome<void> HealthstoneValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const base = Warlock::ClassBaseHealth(CLASS_WARLOCK, ctx.caster.getLevel());
        if (base)
        {
            int32 const percent = ctx.spell.CalculateSimpleValue(EFFECT_INDEX_0);
            ctx.value = percent > 0 ? int32((uint64(base) * uint64(percent) + 50) / 100) : 0;
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 6262: the stone is used. Soulburn is used up and, when the user held it, he casts 79437 at himself, triggered.
    SpellHandlerOutcome<void> HealthstoneBegins(CastStartContext& ctx)
    {
        if (Warlock::ConsumeSoulburn(ctx.caster))
        {
            ctx.CastTriggered(ctx.caster, SOULBURN_HEALTH_ID);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 6201, effect 0: Create Healthstone's script effect gives the warlock the stone (the effect's own item effect would
    /// give none: the client's data names no item), as Spell::DoCreateItem stores it: the stack the effect's value makes,
    /// held to the stone's, in his bags, with the bag-full and unique-item errors sent to him. A cast with no unit target
    /// ends the effect with nothing made.
    SpellHandlerOutcome<void> CreateHealthstoneEffect(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.target)
        {
            ctx.CreateItem(HEALTHSTONE_ITEM);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// 79437, effect 0: the extra maximum health is its percent (the spell's effect 0, 20) of the maximum health the
    /// target holds when the aura is made.
    SpellHandlerOutcome<void> SoulburnHealthAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.amount = int32(Warlock::PercentOfHealth(ctx.target.GetMaxHealth(), ctx.spell.CalculateSimpleValue(EFFECT_INDEX_0)));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterHealthstone(SpellHandlerRegistry& registry)
{
    return RegisterRanks<EffectValueHook>(registry, HEALTHSTONE, &HealthstoneValue) +
           RegisterRanks<CastStartHook>(registry, HEALTHSTONE, &HealthstoneBegins) +
           RegisterRanks<AuraAmountHook>(registry, SOULBURN_HEALTH, &SoulburnHealthAmount) +
           RegisterRanks<DummyEffectHook>(registry, CREATE_HEALTHSTONE, &CreateHealthstoneEffect);
}

uint32 Warlock::ClassBaseHealth(uint32 classId, uint32 level)
{
    if (classId == 0 || classId >= MAX_CLASSES)
    {
        return 0;
    }
    uint32 const row = level == 0 ? 0 : (level > GT_MAX_LEVEL ? GT_MAX_LEVEL : level) - 1;
    GtOCTBaseHPByClassEntry const* entry = sGtOCTBaseHPByClassStore.LookupEntry((classId - 1) * GT_MAX_LEVEL + row);
    return entry ? uint32(entry->ratio) : 0;
}

uint32 Warlock::PercentOfHealth(uint32 health, int32 percent)
{
    return percent > 0 ? uint32(uint64(health) * uint64(percent) / 100) : 0;
}
