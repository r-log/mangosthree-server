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

#include "spells/classes/warlock/affliction/DrainSoul.h"
#include "spells/classes/warlock/affliction/EverlastingAffliction.h"
#include "spells/classes/warlock/affliction/Pandemic.h"
#include "entities/unit/Unit.h"
#include "Utilities/Util.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Drain Soul: the channel whose target's death pays.
    uint32 const DRAIN_SOUL[] = { 1120 };

    /// Drain Soul's reward, an energize of 3 Soul Shards (the client's text: "the caster gains 3 Soul Shards").
    uint32 const DRAIN_SOUL_SHARDS = 79264;

    /// Glyph of Drain Soul, the aura the glyph puts on the warlock, and the energize it names: 10% of his maximum
    /// mana ("$58068s1% of your total mana").
    uint32 const GLYPH_OF_DRAIN_SOUL = 58070;
    uint32 const GLYPH_OF_DRAIN_SOUL_MANA = 58068;

    /// Drain Soul's execute: a tick at a victim at or below the percent of its third effect (25) is multiplied by this
    /// factor, the client's text "double the normal damage".
    uint32 const EXECUTE_FACTOR = 2;

    /// Everlasting Affliction's and Pandemic's script spells, which the caster casts at the victim of a damaging tick
    /// when the talent's chance rolls: the first refreshes his Corruption on it, the second his Unstable Affliction.
    uint32 const EVERLASTING_REFRESH = 47422;
    uint32 const PANDEMIC_REFRESH = 92931;

    /// 1120: Drain Soul's holder leaves its target. When the target's death took it and the kill yields experience or
    /// honor to the player that cast it (Warlock::KillPaysAtRemoval), the warlock casts the shards at himself, and the
    /// glyph's mana when he holds the glyph, each triggered, with the holder's caster as the original caster
    /// (AuraRemoveContext::CastTriggeredFrom). Nothing for any other removal, for a holder whose caster is not found
    /// and for a caster who is no player. The holder's own boosts run after it.
    SpellHandlerOutcome<void> DrainSoulRemoved(AuraRemoveContext& ctx)
    {
        if (!Warlock::KillPaysAtRemoval(ctx))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit& warlock = *ctx.caster;
        ctx.CastTriggeredFrom(warlock, warlock, DRAIN_SOUL_SHARDS);
        if (warlock.Auras().HasAura(GLYPH_OF_DRAIN_SOUL))
        {
            ctx.CastTriggeredFrom(warlock, warlock, GLYPH_OF_DRAIN_SOUL_MANA);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 1120: Drain Soul's tick. A tick of the damage effect at a victim at or below the percent of the spell's third
    /// effect (25) deals double (Warlock::DrainSoulTick), read as the tick is dealt, before the target's damage-taken
    /// step and the crit: a victim that falls to that percent during the channel takes double from its next tick on.
    /// Then, for a tick that deals damage (Warlock::DrainSoulTickRefreshes), two rolls: Pandemic's chance, when the
    /// victim's health is below that percent (Warlock::PandemicBelow, the health the tick found), casts 92931 at the
    /// victim, and Everlasting Affliction's chance casts 47422 at it, each triggered by the channel's spell as a cast of
    /// the warlock's own. The tick itself is the engine's.
    SpellHandlerOutcome<void> DrainSoulTicked(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || ctx.dummy)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const health = ctx.target.GetHealth();
        uint32 const maxHealth = ctx.target.GetMaxHealth();
        int32 const percent = ctx.spell.CalculateSimpleValue(EFFECT_INDEX_2);
        ctx.amount = Warlock::DrainSoulTick(ctx.amount, health, maxHealth, percent);
        if (!Warlock::DrainSoulTickRefreshes(ctx.amount, ctx.caster != NULL))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit& warlock = *ctx.caster;
        if (Warlock::PandemicBelow(health, maxHealth, percent) && Warlock::RefreshRolls(Warlock::PandemicChanceOf(warlock)))
        {
            warlock.CastSpell(&ctx.target, PANDEMIC_REFRESH, true, NULL, NULL, ObjectGuid(), &ctx.spell);
        }
        if (Warlock::RefreshRolls(Warlock::EverlastingChance(Warlock::EverlastingRank(warlock))))
        {
            warlock.CastSpell(&ctx.target, EVERLASTING_REFRESH, true, NULL, NULL, ObjectGuid(), &ctx.spell);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterDrainSoul(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraRemoveHook>(registry, DRAIN_SOUL, &DrainSoulRemoved) +
           RegisterRanks<PeriodicTickHook>(registry, DRAIN_SOUL, &DrainSoulTicked);
}

uint32 Warlock::DrainSoulExecuteFactor(uint32 health, uint32 maxHealth, int32 percent)
{
    if (!maxHealth || percent < 0)
    {
        return 1;
    }
    return uint64(health) * 100 <= uint64(maxHealth) * uint64(percent) ? EXECUTE_FACTOR : 1;
}

uint32 Warlock::DrainSoulTick(uint32 amount, uint32 health, uint32 maxHealth, int32 percent)
{
    uint64 const dealt = uint64(amount) * DrainSoulExecuteFactor(health, maxHealth, percent);
    return dealt > 0xFFFFFFFFu ? 0xFFFFFFFFu : uint32(dealt);
}

bool Warlock::DrainSoulTickRefreshes(uint32 amount, bool casterFound)
{
    return amount > 0 && casterFound;
}

bool Warlock::RefreshRolls(int32 percent)
{
    if (percent <= 0)
    {
        return false;
    }
    return percent >= 100 || roll_chance_i(percent);
}
