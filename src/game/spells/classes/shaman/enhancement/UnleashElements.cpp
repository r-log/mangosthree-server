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

#include "spells/classes/shaman/enhancement/UnleashElements.h"
#include "entities/Unit.h"

namespace
{
    typedef SpellHandlerOutcome<void> DummyOutcome;

    uint32 const UNLEASH_ELEMENTS = 73680;
    uint32 const UNLEASH_EARTH = 73684;
    uint32 const UNLEASH_LIFE = 73685;

    /// One imbue's unleash: the enchantment its imbue spell puts on the weapon and the spell Unleash Elements casts for it.
    struct Unleash
    {
        uint32 enchantment;
        uint32 spell;
    };

    Unleash const UNLEASHES[] =
    {
        { 283, 73681 },     // Windfury Weapon: Unleash Wind
        { 2, 73682 },       // Frostbrand Weapon: Unleash Frost
        { 5, 73683 },       // Flametongue Weapon: Unleash Flame
        { 3021, 73684 },    // Rockbiter Weapon: Unleash Earth
        { 3345, 73685 },    // Earthliving Weapon: Unleash Life
    };

    /// 73680 effect 0: for the weapon in each hand, main hand first, the caster casts the unleash of its imbue, each
    /// distinct imbue once, triggered. Unleash Life goes to the effect's target when it is a friend and to the caster
    /// otherwise; every other unleash goes to the effect's target when he may strike it (UnleashStrikes: a neutral
    /// creature too), and is not cast when there is none. A triggered cast starts the spell's own recovery (only
    /// Unleash Earth and Unleash Life hold one, 15 s), which the caster does not keep: it is taken off him again.
    DummyOutcome UnleashDummy(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return DummyOutcome::Continue();
        }
        uint32 spells[2];
        uint32 const count = Shaman::UnleashSpellsFor(ctx.TemporaryEnchantOf(BASE_ATTACK), ctx.TemporaryEnchantOf(OFF_ATTACK),
                                                      spells);
        if (!count)
        {
            return DummyOutcome::Continue();
        }
        Unit* const other = ctx.target && ctx.target != &ctx.caster && ctx.target->IsAlive() ? ctx.target : NULL;
        bool const strikes = other && Shaman::UnleashStrikes(other->IsTargetableForAttack(),
                                                             other->GetCharmerOrOwnerPlayerOrPlayerItself() != NULL,
                                                             ctx.caster.IsHostileTo(other),
                                                             ctx.caster.IsFriendlyTo(other));
        Unit* const enemy = strikes ? other : NULL;
        Unit& friendly = ctx.target && ctx.target->IsAlive() && ctx.caster.IsFriendlyTo(ctx.target) ? *ctx.target : ctx.caster;
        for (uint32 i = 0; i < count; ++i)
        {
            Unit* const to = Shaman::UnleashIsFriendly(spells[i]) ? &friendly : enemy;
            if (!to)
            {
                continue;
            }
            ctx.CastTriggered(*to, spells[i]);
            if (spells[i] == UNLEASH_EARTH || spells[i] == UNLEASH_LIFE)
            {
                ctx.caster.RemoveSpellCooldown(spells[i], true);
            }
        }
        return DummyOutcome::Continue();
    }
}

uint32 Shaman::RegisterUnleashElements(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, UNLEASH_ELEMENTS, &UnleashDummy) ? 1 : 0;
}

uint32 Shaman::UnleashSpellOf(uint32 enchantment)
{
    for (Unleash const& unleash : UNLEASHES)
    {
        if (unleash.enchantment == enchantment)
        {
            return unleash.spell;
        }
    }
    return 0;
}

bool Shaman::UnleashIsFriendly(uint32 spell)
{
    return spell == UNLEASH_LIFE;
}

bool Shaman::UnleashStrikes(bool attackable, bool playerControlled, bool hostile, bool friendly)
{
    return attackable && (playerControlled ? hostile : !friendly);
}

uint32 Shaman::UnleashSpellsFor(uint32 mainHand, uint32 offHand, uint32 (&spells)[2])
{
    uint32 count = 0;
    for (uint32 enchantment : { mainHand, offHand })
    {
        uint32 const spell = UnleashSpellOf(enchantment);
        if (spell && (count == 0 || spells[0] != spell))
        {
            spells[count++] = spell;
        }
    }
    return count;
}
