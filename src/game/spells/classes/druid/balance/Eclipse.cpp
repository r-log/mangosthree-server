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

/**
 * @file Eclipse.cpp
 * @brief The energy of the Eclipse bar and the rows that follow the two Eclipses.
 */

#include "spells/classes/druid/balance/Eclipse.h"
#include "spells/classes/druid/balance/AstralAlignment.h"
#include "spells/classes/druid/balance/NaturesGrace.h"
#include "spells/classes/druid/balance/Sunfire.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/PowerAmount.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    uint32 const WRATH = 5176;
    uint32 const STARSURGE = 78674;
    uint32 const ECLIPSES[] = { 48517, 48518 };
    uint32 const EUPHORIA_RANKS[] = { 81062, 81061 };   ///< the higher rank first
    uint32 const SET_TIER_12_FOUR = 99049;
    uint32 const SUDDEN_ECLIPSE = 46832;                ///< Gladiator's Wildhide, four pieces

    uint32 const NUKE_ENERGY = 89265;
    uint32 const STARSURGE_ENERGY = 86605;
    uint32 const WILDHIDE_ENERGY = 95746;
    uint32 const EUPHORIA_ENERGY = 81069;

    /// Starfire's share of the tier 12 bonus, from the client's text of 99049 ("your Starfire generates 5 additional
    /// Solar Energy"); the spell has no effect that holds it (effect 1 holds Wrath's 3).
    int32 const TIER_12_STARFIRE = 5;

    /// The mechanics that follow the Eclipses, called in this order: append a line, never register an Eclipse again.
    Druid::EclipseWatcher const WATCHERS[] =
    {
        { &Druid::SunfireBegins, &Druid::SunfireEnds },
        { &Druid::NaturesGraceReady, NULL },
        { &Druid::AstralAlignmentBegins, NULL },
    };

    /// `caster` casts an energy line of `amount`, signed: solar above 0, lunar below. The mastery's driver is named as
    /// the trigger: a spell without a speed takes its trigger's, and the nuke's would pay an update late.
    void Energize(AfterHitContext& ctx, uint32 spellId, int32 amount)
    {
        int32 basePoints[MAX_EFFECT_INDEX] = { amount, 0, 0 };
        ctx.CastTriggeredByAura(ctx.caster, spellId, Druid::ECLIPSE_MASTERY_DRIVER, EFFECT_INDEX_0, basePoints);
    }

    Outcome WrathHit(AfterHitContext& ctx)
    {
        Druid::NukeEnergy(ctx, -1);
        return Outcome::Continue();
    }

    /// Starsurge gives its energy the way the bar travels; it is never doubled.
    Outcome StarsurgeHit(AfterHitContext& ctx)
    {
        if (&ctx.target != &ctx.caster && Druid::HasEclipseBar(ctx.caster))
        {
            int32 const energy = ctx.caster.Combat().CalculateSpellDamage(&ctx.caster, &ctx.spell, EFFECT_INDEX_1);
            Energize(ctx, STARSURGE_ENERGY, energy * Druid::EclipseWayOf(ctx.caster));
        }
        return Outcome::Continue();
    }

    Outcome EclipseBegins(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            for (Druid::EclipseWatcher const& watcher : WATCHERS)
            {
                if (watcher.begins)
                {
                    watcher.begins(ctx, ctx.spell.ID == Druid::ECLIPSE_SOLAR);
                }
            }
        }
        return Outcome::Continue();
    }

    Outcome EclipseEnded(AuraRemoveContext& ctx)
    {
        for (Druid::EclipseWatcher const& watcher : WATCHERS)
        {
            if (watcher.ends)
            {
                watcher.ends(ctx, ctx.spell.ID == Druid::ECLIPSE_SOLAR);
            }
        }
        return Outcome::Continue();
    }

    /// "While not in an Eclipse state": only a druid with the bar.
    SpellHandlerOutcome<bool> OutsideAnEclipse(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(Druid::HasEclipseBar(ctx.owner) && !Druid::HoldsEclipse(ctx.owner));
    }

    /// The bonus gives solar or lunar energy, "whichever is more beneficial": the way the bar travels. The 6 s are the
    /// proc row's cooldown.
    SpellHandlerOutcome<SpellAuraProcResult> SuddenEclipse(OnProcContext& ctx)
    {
        int32 const amount = Druid::EclipseWayOf(ctx.caster) > 0
            ? ctx.aura.Amount(EFFECT_INDEX_0)
            : -ctx.caster.Combat().CalculateSpellDamage(&ctx.caster, &ctx.spell, EFFECT_INDEX_1);
        int32 basePoints[MAX_EFFECT_INDEX] = { amount, 0, 0 };
        bool const cast = ctx.CastTriggered(ctx.caster, WILDHIDE_ENERGY, basePoints);
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(cast ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

int32 Druid::EclipseWay(bool lunarReached, bool solarReached, int32 bar)
{
    if (lunarReached)
    {
        return 1;
    }
    if (solarReached)
    {
        return -1;
    }
    return bar < 0 ? -1 : 1;
}

int32 Druid::EclipseWayOf(Unit const& druid)
{
    return EclipseWay(druid.Auras().HasAura(LUNAR_REACHED), druid.Auras().HasAura(SOLAR_REACHED),
                      SignedPower(druid, POWER_ECLIPSE));
}

bool Druid::HasEclipseBar(Unit const& druid)
{
    return druid.HasSpell(STARSURGE);
}

bool Druid::HoldsEclipse(Unit const& druid)
{
    return druid.Auras().HasAura(ECLIPSE_SOLAR) || druid.Auras().HasAura(ECLIPSE_LUNAR);
}

bool Druid::EuphoriaMayDouble(bool inEclipse, int32 way, int32 bar)
{
    return !inEclipse && way * bar <= EUPHORIA_REACH;
}

uint32 Druid::EuphoriaOf(Unit const& druid)
{
    for (uint32 rank : EUPHORIA_RANKS)
    {
        if (druid.Auras().HasAura(rank))
        {
            return rank;
        }
    }
    return 0;
}

Druid::WrathCount Druid::CountWrath(int32 counter, int32 shares)
{
    int32 const total = counter + shares;
    WrathCount const count = { total >= 3 ? 1 : 0, total >= 3 ? total - 3 : total };
    return count;
}

int32* Druid::WrathCounter(Unit const& druid)
{
    SpellAuraHolder* driver = druid.Auras().GetSpellAuraHolder(ECLIPSE_MASTERY_DRIVER);
    return driver ? &AuraHandle(*driver).ScriptWord(EFFECT_INDEX_0) : NULL;
}

void Druid::NukeEnergy(AfterHitContext& ctx, int32 toward)
{
    Unit& druid = ctx.caster;
    // a reflected nuke gives nothing, nor does one against the direction a marker holds the bar to
    bool const marked = druid.Auras().HasAura(LUNAR_REACHED) || druid.Auras().HasAura(SOLAR_REACHED);
    if (&ctx.target == &druid || !HasEclipseBar(druid) || (marked && toward != EclipseWayOf(druid)))
    {
        return;
    }

    bool const inEclipse = HoldsEclipse(druid);
    int32 energy = druid.Combat().CalculateSpellDamage(&druid, &ctx.spell, EFFECT_INDEX_1);
    int32 setShares = 0;
    if (!inEclipse)
    {
        if (SpellAuraHolder* set = druid.Auras().GetSpellAuraHolder(SET_TIER_12_FOUR))
        {
            energy += toward < 0 ? AuraHandle(*set).Amount(EFFECT_INDEX_0) : TIER_12_STARFIRE;
            setShares = 1;
        }
    }

    bool doubled = false;
    if (uint32 const euphoria = EuphoriaOf(druid))
    {
        if (EuphoriaMayDouble(inEclipse, EclipseWayOf(druid), SignedPower(druid, POWER_ECLIPSE)))
        {
            SpellAuraHolder* talent = druid.Auras().GetSpellAuraHolder(euphoria);
            int32 const chance = AuraHandle(*talent).Amount(EFFECT_INDEX_0);
            doubled = Combat::ProcChanceLands(druid.GetObjectGuid(), euphoria, float(chance));
        }
    }

    // Wrath's third share of a point: its own, the doubled one and the tier bonus's each count
    int32 extra = 0;
    if (ctx.spell.ID == WRATH)
    {
        if (int32* counter = WrathCounter(druid))
        {
            WrathCount const count = CountWrath(*counter, 1 + (doubled ? 1 : 0) + setShares);
            *counter = count.counter;
            extra = count.extra;
        }
    }

    Energize(ctx, NUKE_ENERGY, toward * (energy + extra));
    if (doubled)
    {
        Energize(ctx, EUPHORIA_ENERGY, toward * energy);
    }
}

uint32 Druid::RegisterEclipse(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AfterHitHook>(registry, WRATH, &WrathHit) ? 1 : 0;
    rows += RegisterScript<AfterHitHook>(registry, STARSURGE, &StarsurgeHit) ? 1 : 0;
    rows += RegisterRanks<AuraApplyHook>(registry, ECLIPSES, &EclipseBegins);
    rows += RegisterRanks<AuraRemoveHook>(registry, ECLIPSES, &EclipseEnded);
    rows += RegisterScript<CheckProcHook>(registry, SUDDEN_ECLIPSE, &OutsideAnEclipse) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, SUDDEN_ECLIPSE, &SuddenEclipse) ? 1 : 0;
    return rows;
}
