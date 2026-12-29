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

#include "spells/classes/deathknight/blood/BloodSetBonuses.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"
#include "Utilities/WorldClock.h"

#include <algorithm>
#include <cstdint>
#include <ctime>

namespace
{
    uint32 const ANTI_MAGIC_SHELL = 48707;
    uint32 const TIER_EIGHT_FOUR_PIECES = 64745;
    uint32 const TIER_EIGHT_PHYSICAL_GUARD = 64748;
    uint32 const TIER_TWELVE_TWO_PIECES = 98956;
    uint32 const TIER_TWELVE_FOUR_PIECES = 98966;
    uint32 const DANCING_RUNE_WEAPON_PARRY = 81256;
    uint32 const FLAMING_RUNE_WEAPON = 101162;
    uint32 const TIER_THIRTEEN_TWO_PIECES = 105552;
    uint32 const KISS_OF_DEATH = 105582;
    uint32 const TIER_THIRTEEN_FOUR_PIECES = 105587;
    uint32 const VAMPIRIC_BLOOD = 55233;
    uint32 const VAMPIRIC_BROOD = 105588;

    /// Tier 8's aura 109 on the shell carries a chance of -10, which never rolls; the guard is cast here.
    SpellHandlerOutcome<void> ShellGuards(AfterCastContext& ctx)
    {
        if (ctx.caster.Auras().HasAura(TIER_EIGHT_FOUR_PIECES))
        {
            ctx.CastTriggered(ctx.caster, TIER_EIGHT_PHYSICAL_GUARD);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Every landed melee attack, white or strike: the client's class mask holds Death Strike alone.
    SpellHandlerOutcome<bool> BurningBloodProcs(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(DeathKnight::LandedMeleeAttack(
            ctx.procFlag, ctx.procEx, ctx.procSpell != NULL, ctx.damage, ctx.absorbed));
    }

    SpellHandlerOutcome<void> RuneWeaponEnds(AuraRemoveContext& ctx)
    {
        if (ctx.mode != AURA_REMOVE_BY_STACK && ctx.mode != AURA_REMOVE_BY_DEATH && ctx.target.IsAlive() &&
            ctx.target.Auras().HasAura(TIER_TWELVE_FOUR_PIECES))
        {
            ctx.CastTriggered(ctx.target, FLAMING_RUNE_WEAPON);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The client's own proc would start on every hit taken: the damage-taken row below casts the spell.
    SpellHandlerOutcome<bool> KissOfDeathNoProc(CheckProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<bool>::Return(false);
    }

    /// A hit that takes him below the bonus's health percent, once in the seconds effect 1 holds. His own damage,
    /// falling, lava and drowning start nothing (assumed).
    SpellHandlerOutcome<void> KissOfDeath(DamageTakenContext& ctx)
    {
        if (&ctx.attacker == &ctx.victim ||
            !DeathKnight::FallsBelow(ctx.HealthBeforeHit(), ctx.victim.GetMaxHealth(), ctx.damage,
                                     uint32(ctx.aura.Amount(EFFECT_INDEX_0))))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const seconds = ctx.victim.Combat().CalculateSpellDamage(&ctx.victim, &ctx.spell, EFFECT_INDEX_1);
        // the gate is 105582's cooldown, asked last, so that a hit that does not cross leaves it alone
        DeathKnight::StartsOnceEvery(ctx.victim.Casting().GetSpellCooldownMgr(), KISS_OF_DEATH, WorldClock::NowUnixMs(),
                                     uint32(seconds), [&ctx]()
        {
            ctx.CastTriggeredFrom(ctx.victim, ctx.victim, KISS_OF_DEATH);
        });
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Cast at Vampiric Blood's launch: the client data refuses Vampiric Brood at a target that holds Vampiric Blood,
    /// and he holds it once that cast has landed. One cast while an older one stands (a cooldown reset) gives none.
    SpellHandlerOutcome<void> VampiricBloodBroods(LaunchContext& ctx)
    {
        if (ctx.caster.Auras().HasAura(TIER_THIRTEEN_FOUR_PIECES))
        {
            // Vampiric Brood has its own cooldown, which refuses a triggered cast too: a Vampiric Blood that returns
            // sooner than that must still reach the others.
            ctx.caster.Casting().RemoveSpellCooldown(VAMPIRIC_BROOD, false);
            ctx.CastTriggered(ctx.caster, VAMPIRIC_BROOD);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The bonus's share of what Vampiric Blood gives the caster, his glyph counted; the client's values when the
    /// caster or the bonus is not there. Effect 1 is a percent of maximum health, and its aura adds points.
    SpellHandlerOutcome<void> BroodAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 && ctx.effIndex != EFFECT_INDEX_1)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const share = ctx.caster ? DeathKnight::HeldRankAmount(*ctx.caster, { TIER_THIRTEEN_FOUR_PIECES },
                                                                     EFFECT_INDEX_0) : 0;
        SpellEntry const* blood = share ? sSpellStore.LookupEntry(VAMPIRIC_BLOOD) : NULL;
        if (blood)
        {
            ctx.amount = DeathKnight::VampiricBroodAmount(
                ctx.caster->Combat().CalculateSpellDamage(ctx.caster, blood, ctx.effIndex), share);
        }
        if (ctx.effIndex == EFFECT_INDEX_1)
        {
            // the maximum without another knight's Vampiric Brood, which this one is about to replace
            SpellAuraHolder* const old = ctx.target.Auras().GetSpellAuraHolder(VAMPIRIC_BROOD);
            int32 const given = old ? AuraHandle(*old).Amount(EFFECT_INDEX_1) : 0;
            int64_t const maximum = std::max<int64_t>(int64_t(ctx.target.GetMaxHealth()) - given, 0);
            ctx.amount = int32(maximum * std::max(ctx.amount, 0) / 100);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The points added to the maximum health are given as health too. At the end only the maximum falls and caps his
    /// health (assumed).
    SpellHandlerOutcome<void> BroodHeals(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            ctx.target.ModifyHealth(ctx.aura.Amount(EFFECT_INDEX_1));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 DeathKnight::VampiricBroodAmount(int32 effect, int32 share)
{
    return effect * share / 100;
}

uint32 DeathKnight::RegisterBloodSetBonuses(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<AfterCastHook>(registry, ANTI_MAGIC_SHELL, &ShellGuards) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, TIER_TWELVE_TWO_PIECES, &BurningBloodProcs) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, DANCING_RUNE_WEAPON_PARRY, &RuneWeaponEnds) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, TIER_THIRTEEN_TWO_PIECES, &KissOfDeathNoProc) ? 1 : 0;
    rows += RegisterScript<DamageTakenHook>(registry, TIER_THIRTEEN_TWO_PIECES, &KissOfDeath) ? 1 : 0;
    rows += RegisterScript<LaunchHook>(registry, VAMPIRIC_BLOOD, &VampiricBloodBroods) ? 1 : 0;
    rows += RegisterScript<AuraAmountHook>(registry, VAMPIRIC_BROOD, &BroodAmount) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, VAMPIRIC_BROOD, &BroodHeals) ? 1 : 0;
    return rows;
}
