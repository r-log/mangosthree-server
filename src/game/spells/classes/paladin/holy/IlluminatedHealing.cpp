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

#include "spells/classes/paladin/holy/IlluminatedHealing.h"
#include "spells/data/SpellMgr.h"
#include "combat/SpellBonus.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <cmath>
#include <cstdint>
#include <limits>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Illuminated Healing, the Holy mastery: its first effect holds the mastery coefficient (1.5 a point of mastery),
    /// its second the dummy of the old percent (150).
    uint32 const ILLUMINATED_HEALING = 76669;

    /// The absorb a heal leaves, which stands once for each paladin that healed the unit (Spells::StandsPerCaster).
    uint32 const ILLUMINATED_SHIELD = 86273;

    /// Holy Radiance's pulse: the heal the aura of 82327 casts each second, which starts no proc of its own.
    uint32 const HOLY_RADIANCE_PULSE = 86452;

    /// The five heals the paladin's talents cast on him, which leave no absorb: Protector of the Innocent's three
    /// (94286, 94288, 94289) and Enlightened Judgements' two (87188, 87189).
    uint32 const TALENT_SELF_HEALS[] = { 87188, 87189, 94286, 94288, 94289 };

    /// The share of a third of the paladin's maximum health a shield may hold: its divisor.
    uint32 const SHIELD_CAP_DIVISOR = 3;

    /// What a heal does to the target's shield.
    struct ShieldPlan
    {
        enum Kind { NOTHING, UPDATED, CAST };

        ShieldPlan() : kind(NOTHING), points(0) {}

        Kind kind;                                  ///< NOTHING: no points to add; UPDATED: his holder took them
        int32 points;                               ///< CAST: the points of the shield to cast
    };

    /// The mastery's percent for `paladin`: the coefficient of the mastery effect (`mastery`'s first effect) times his
    /// mastery points, exact; 0 for a unit that is no player, which has no mastery points.
    float MasteryPercent(Unit const& paladin, SpellEntry const& mastery)
    {
        if (paladin.GetTypeId() != TYPEID_PLAYER)
        {
            return 0.0f;
        }
        float const coefficient = MasteryCoefficient(&mastery, mastery.GetSpellEffect(EFFECT_INDEX_0));
        return Combat::MasteryAmount(coefficient, paladin.GetFloatValue(PLAYER_MASTERY));
    }

    /// One body for both ways in: the shield of `paladin` on `target` for a heal of `wholeHeal` points (the heal after
    /// its crit and the target's modifiers, before the target's heal absorbs and overheal). When he holds a shield
    /// there already, the left of it is read, the points added, the sum held to a third of his maximum health, the
    /// amount set and the holder refreshed, in that order, so that the update the client gets carries the amount; the
    /// plan is then UPDATED. With none, the plan is CAST with the points of a new shield, which the caller casts.
    ShieldPlan Illuminate(Unit& paladin, Unit& target, SpellEntry const& mastery, uint32 wholeHeal)
    {
        ShieldPlan plan;
        int32 const added = Paladin::IlluminatedShield(MasteryPercent(paladin, mastery), wholeHeal);
        if (added <= 0)
        {
            return plan;
        }

        if (SpellAuraHolder* holder = target.Auras().GetSpellAuraHolder(ILLUMINATED_SHIELD, paladin.GetObjectGuid()))
        {
            AuraHandle shield(*holder);
            if (shield.HasEffect(EFFECT_INDEX_0))
            {
                int32 const kept = Paladin::IlluminatedShieldKept(shield.Amount(EFFECT_INDEX_0), added,
                                                                  paladin.GetMaxHealth());
                shield.SetAmount(EFFECT_INDEX_0, kept);
                shield.Refresh();
                plan.kind = ShieldPlan::UPDATED;
                return plan;
            }
        }

        // a base point of 0 would keep the spell's own value: a shield of no points is none
        int32 const points = Paladin::IlluminatedShieldKept(0, added, paladin.GetMaxHealth());
        if (points > 0)
        {
            plan.kind = ShieldPlan::CAST;
            plan.points = points;
        }
        return plan;
    }

    /// 76669 effect 0: the mastery's percent of the whole heal goes into the shield of the unit healed. Effect 1 (the
    /// dummy) and an event with no victim or no heal fail the proc.
    ProcOutcome IlluminatedHealingProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim || ctx.damage == 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }

        ShieldPlan const plan = Illuminate(ctx.caster, *ctx.victim, ctx.spell, ctx.damage);
        if (plan.kind == ShieldPlan::NOTHING)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (plan.kind == ShieldPlan::CAST)
        {
            int32 const basePoints[MAX_EFFECT_INDEX] = { plan.points, 0, 0 };
            if (!ctx.CastTriggered(*ctx.victim, ILLUMINATED_SHIELD, basePoints))
            {
                return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
            }
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// 76669, the check: the five heals of the paladin's talents leave no absorb (retail 4.3.4 sniff). The events of every
    /// other heal go on to the engine's own rules.
    SpellHandlerOutcome<bool> IlluminatedHealingCheckProc(CheckProcContext& ctx)
    {
        if (ctx.procSpell && Paladin::IsTalentSelfHeal(ctx.procSpell->ID))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    /// 86452, each heal: the pulses start no proc, so the same shield is made here, for the whole heal (what it
    /// healed and what the target's heal absorb took) of a caster that holds the mastery.
    SpellHandlerOutcome<void> HolyRadiancePulseAfterHit(AfterHitContext& ctx)
    {
        if (!ctx.heal || !ctx.caster.Auras().HasAura(ILLUMINATED_HEALING))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellEntry const* mastery = sSpellStore.LookupEntry(ILLUMINATED_HEALING);
        if (!mastery)
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        ShieldPlan const plan = Illuminate(ctx.caster, ctx.target, *mastery, ctx.amount + ctx.absorbed);
        if (plan.kind == ShieldPlan::CAST)
        {
            int32 const basePoints[MAX_EFFECT_INDEX] = { plan.points, 0, 0 };
            ctx.CastTriggered(ctx.target, ILLUMINATED_SHIELD, basePoints);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterIlluminatedHealing(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<OnProcHook>(registry, ILLUMINATED_HEALING, &IlluminatedHealingProc) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, ILLUMINATED_HEALING, &IlluminatedHealingCheckProc) ? 1 : 0;
    rows += RegisterScript<AfterHitHook>(registry, HOLY_RADIANCE_PULSE, &HolyRadiancePulseAfterHit) ? 1 : 0;
    return rows;
}

bool Paladin::IsTalentSelfHeal(uint32 spellId)
{
    for (uint32 heal : TALENT_SELF_HEALS)
    {
        if (heal == spellId)
        {
            return true;
        }
    }
    return false;
}

int32 Paladin::IlluminatedShield(float masteryPercent, uint32 wholeHeal)
{
    if (masteryPercent <= 0.0f || wholeHeal == 0)
    {
        return 0;
    }
    double const points = double(masteryPercent) / 100.0 * double(wholeHeal);
    if (points >= double(std::numeric_limits<int32_t>::max()))
    {
        return std::numeric_limits<int32_t>::max();
    }
    return int32(std::floor(points + 0.5));
}

int32 Paladin::IlluminatedShieldKept(int32 left, int32 added, uint32 casterMaxHealth)
{
    int64_t const total = int64_t(left) + int64_t(added);
    int64_t const cap = int64_t(casterMaxHealth / SHIELD_CAP_DIVISOR);
    return int32(total < cap ? total : cap);
}
