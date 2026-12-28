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
#include "entities/unit/Unit.h"
#include "spells/SpellScriptQueries.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    /// Mana Tide Totem (16190): effect 0 summons the totem, effect 1 holds the percent of the caster's health it has.
    uint32 const MANA_TIDE_TOTEM = 16190;
    /// Mana Tide (16191): the totem's own aura, the raid area aura whose effect 0 is a Spirit bonus of 200 percent of the
    /// shaman's Spirit; effect 1 triggers 39610, a dummy no 4.3.4 source gives a body.
    uint32 const MANA_TIDE_AURA = 16191;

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

    /// 16191 effect 0, made for each member the totem's area aura reaches (the totem is the caster): the Spirit the aura
    /// gives is the effect's own percent of the shaman's Spirit less his timed Spirit buffs (Shaman::ManaTideSpirit,
    /// Spells::TimedStatBonus; Heart of Unliving's buff stays in) and less the Spirit every Mana Tide he holds already gives him (his own totem's, which the area aura may have
    /// put on him before it reaches a friend, or another shaman's; the aura has no end of its own, so it is no timed buff). A totem with no
    /// player owner keeps the amount the client data gives.
    SpellHandlerOutcome<void> ManaTideSpiritRow(AuraAmountContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit* owner = ctx.caster->GetOwner();
        if (owner && owner->GetTypeId() == TYPEID_PLAYER)
        {
            int32 excluded = Spells::TimedStatBonus(*owner, STAT_SPIRIT);
            // Expansive Mind, Heart of Unliving's buff, counts although it runs out
            for (uint32 expansiveMind : { 107962u, 109811u, 109813u })
            {
                excluded -= Spells::StatAuraAmounts(*owner, STAT_SPIRIT, expansiveMind);
            }
            // every Mana Tide he holds, of any shaman's totem, is left out as well
            excluded += Spells::StatAuraAmounts(*owner, STAT_SPIRIT, MANA_TIDE_AURA);
            ctx.amount = Shaman::ManaTideSpirit(int32(owner->GetStat(STAT_SPIRIT)), excluded, ctx.amount);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterManaTide(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<EffectValueHook>(registry, MANA_TIDE_TOTEM, &ManaTideSummonValue) ? 1 : 0;
    rows += RegisterScript<AuraAmountHook>(registry, MANA_TIDE_AURA, &ManaTideSpiritRow) ? 1 : 0;
    return rows;
}

uint32 Shaman::ManaTideHealth(uint32 maxHealth, int32 percent)
{
    if (percent <= 0)
    {
        return 0;
    }
    return uint32(uint64_t(maxHealth) * uint64_t(percent) / 100);
}

int32 Shaman::ManaTideSpirit(int32 spirit, int32 timed, int32 percent)
{
    int64_t const lasting = int64_t(spirit) - int64_t(timed);
    if (lasting <= 0 || percent <= 0)
    {
        return 0;
    }
    int64_t const amount = lasting * int64_t(percent) / 100;
    return amount > INT32_MAX ? INT32_MAX : int32(amount);
}
