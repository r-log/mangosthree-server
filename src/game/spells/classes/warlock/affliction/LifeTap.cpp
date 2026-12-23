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

#include "spells/classes/warlock/affliction/LifeTap.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

#include <cstddef>
#include <cstdint>

namespace
{
    /// Life Tap: its first effect is the dummy effect that does the tap.
    uint32 const LIFE_TAP[] = { 1454 };

    /// The energize spell that gives the mana: its one effect is an energize at the caster, whose value the tap sets.
    uint32 const LIFE_TAP_ENERGIZE = 31818;

    /// The effects of Life Tap that hold its numbers in the client's data: the share of the maximum health it costs
    /// (15) and the share of that cost it gives as mana (120).
    SpellEffectIndex const COST_EFFECT = EFFECT_INDEX_2;
    SpellEffectIndex const MANA_EFFECT = EFFECT_INDEX_1;

    /// Improved Life Tap's ranks: a dummy aura on Life Tap whose first effect (10, 20) adds to the share of the cost the
    /// tap gives as mana (the client's tooltip of Life Tap: $1454m2+10, $1454m2+20).
    uint32 const IMPROVED_LIFE_TAP[] = { 18182, 18183 };

    /// Mana Feed's ranks: the first effect (30, 60) is the share of the tap's mana the demon gains.
    uint32 const MANA_FEED[] = { 30326, 85175 };

    /// The energize at the caster's pet (target type 5) that gives the demon its share.
    uint32 const MANA_FEED_ENERGIZE = 32553;

    /// The amount of effect 0 of the rank of `ranks` the warlock holds; 0 when he holds none.
    template <std::size_t N> int32 HeldPercent(Unit const& warlock, uint32 const (&ranks)[N])
    {
        for (uint32 rank : ranks)
        {
            if (SpellAuraHolder* holder = warlock.Auras().GetSpellAuraHolder(rank))
            {
                return AuraHandle(*holder).Amount(EFFECT_INDEX_0);
            }
        }
        return 0;
    }

    /// 1454: Life Tap's dummy effect. The caster pays his cost in health, taken with no log line, and casts the energize
    /// spell at himself, triggered, with the mana it gives as its value (Warlock::LifeTapPay): the share of the cost
    /// Life Tap's second effect holds, with Improved Life Tap's amount added to it (Warlock::LifeTapManaPercent). When
    /// he holds Mana Feed and has a demon, the energize 32553 gives the demon Mana Feed's share of that mana
    /// (Warlock::ManaFeedShare). Nothing is paid, and no mana given, when his health does not reach the cost, and when
    /// the cost is too low to give any mana. Return(): the effect is done.
    SpellHandlerOutcome<void> LifeTapped(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const manaPercent = Warlock::LifeTapManaPercent(ctx.spell.CalculateSimpleValue(MANA_EFFECT),
                                                              HeldPercent(ctx.caster, IMPROVED_LIFE_TAP));
        int32 const mana = Warlock::LifeTapPay(ctx.caster, ctx.spell.CalculateSimpleValue(COST_EFFECT), manaPercent);
        if (mana > 0)
        {
            int32 const basePoints[MAX_EFFECT_INDEX] = { mana, 0, 0 };
            ctx.CastTriggered(ctx.caster, LIFE_TAP_ENERGIZE, basePoints);
            int32 const share = Warlock::ManaFeedShare(mana, HeldPercent(ctx.caster, MANA_FEED));
            if (share > 0 && ctx.caster.GetPet())
            {
                int32 const feed[MAX_EFFECT_INDEX] = { share, 0, 0 };
                ctx.CastTriggered(ctx.caster, MANA_FEED_ENERGIZE, feed);
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Warlock::RegisterLifeTap(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DummyEffectHook>(registry, LIFE_TAP, &LifeTapped);
}

uint32 Warlock::LifeTapCost(uint32 maxHealth, int32 percent)
{
    return percent > 0 ? uint32(uint64(maxHealth) * uint32(percent) / 100) : 0;
}

int32 Warlock::LifeTapMana(uint32 cost, int32 percent)
{
    if (percent <= 0)
    {
        return 0;
    }
    uint64 const mana = uint64(cost) * uint32(percent) / 100;
    return mana > uint64(INT32_MAX) ? INT32_MAX : int32(mana);
}

int32 Warlock::LifeTapManaPercent(int32 manaPercent, int32 improvedPercent)
{
    return improvedPercent > 0 ? manaPercent + improvedPercent : manaPercent;
}

int32 Warlock::ManaFeedShare(int32 mana, int32 percent)
{
    if (mana <= 0 || percent <= 0)
    {
        return 0;
    }
    uint64 const share = uint64(mana) * uint32(percent) / 100;
    return share > uint64(INT32_MAX) ? INT32_MAX : int32(share);
}

bool Warlock::LifeTapPays(uint32 health, uint32 cost)
{
    return health > cost;
}

int32 Warlock::LifeTapPay(Unit& warlock, int32 costPercent, int32 manaPercent)
{
    uint32 const cost = LifeTapCost(warlock.GetMaxHealth(), costPercent);
    int32 const mana = LifeTapMana(cost, manaPercent);
    if (mana <= 0 || !LifeTapPays(warlock.GetHealth(), cost))
    {
        return 0;
    }
    warlock.ModifyHealth(-int32(cost));
    return mana;
}
