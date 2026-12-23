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

#include "spells/classes/paladin/retribution/HandOfLight.h"
#include "spells/data/SpellMgr.h"
#include "combat/SpellBonus.h"
#include "entities/unit/Unit.h"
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

    /// Hand of Light, the Retribution mastery: its first effect holds the mastery coefficient (2.1 a point of mastery),
    /// its second the dummy of the old percent (210).
    uint32 const HAND_OF_LIGHT = 76672;

    /// Hand of Light's hit: Holy damage of the base points the on-proc row gives it.
    uint32 const HAND_OF_LIGHT_HIT = 96172;

    /// The hits the mastery follows: Templar's Verdict, Crusader Strike and Divine Storm (the hit of each target).
    uint32 const PARENTS[] = { 85256, 35395, 53385 };

    /// 76672: the mastery follows the hits of its three spells that dealt damage or were absorbed (CheckProcContext::
    /// absorbed: the part of the hit the victim's absorbs took). The answer is final either way: true keeps the holder
    /// and skips the class-mask test of the proc, which the mastery's own mask does not fit, and false drops it.
    SpellHandlerOutcome<bool> HandOfLightCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(
            Paladin::HandOfLightFollows(ctx.procSpell ? ctx.procSpell->ID : 0, ctx.damage, ctx.absorbed));
    }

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

    /// 76672 effect 0: casts 96172 at the victim for the mastery's percent of the whole hit (its damage and its
    /// absorbed part), with the Holy-only damage percents of the paladin (Inquisition's) applied, rounded to the
    /// nearest point. Effect 1 (the dummy) and a hit with no victim or no points fail the proc.
    ProcOutcome HandOfLightProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }

        float const holy = ctx.caster.Auras().GetTotalAuraMultiplierByMiscValue(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE,
                                                                        SPELL_SCHOOL_MASK_HOLY);
        int32 const basePoints[MAX_EFFECT_INDEX] =
        {
            Paladin::HandOfLightDamage(MasteryPercent(ctx.caster, ctx.spell), ctx.damage + ctx.absorbed, holy), 0, 0
        };
        // a base point of 0 would keep the spell's own value (1): a part of a point is no hit
        if (basePoints[0] <= 0 || !ctx.CastTriggered(*ctx.victim, HAND_OF_LIGHT_HIT, basePoints))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Paladin::RegisterHandOfLight(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, HAND_OF_LIGHT, &HandOfLightCheckProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, HAND_OF_LIGHT, &HandOfLightProc) ? 1 : 0;
    return rows;
}

bool Paladin::HandOfLightFollows(uint32 spellId, uint32 damage, uint32 absorbed)
{
    for (uint32 parent : PARENTS)
    {
        if (spellId == parent)
        {
            return damage > 0 || absorbed > 0;
        }
    }
    return false;
}

int32 Paladin::HandOfLightDamage(float masteryPercent, uint32 hit, float holyMultiplier)
{
    if (masteryPercent <= 0.0f || holyMultiplier <= 0.0f || hit == 0)
    {
        return 0;
    }
    double const points = double(masteryPercent) / 100.0 * double(hit) * double(holyMultiplier);
    if (points >= double(std::numeric_limits<int32_t>::max()))
    {
        return std::numeric_limits<int32_t>::max();
    }
    return int32(std::floor(points + 0.5));
}
