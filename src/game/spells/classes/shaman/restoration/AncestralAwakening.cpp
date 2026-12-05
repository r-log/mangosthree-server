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

#include "spells/classes/shaman/restoration/AncestralAwakening.h"
#include "entities/Unit.h"
#include "DBCStores.h"

#include <cstdint>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Ancestral Awakening, ranks 1 to 3: effect 0 is the dummy that holds the percent and procs.
    uint32 const ANCESTRAL_AWAKENING_RANKS[] = { 51556, 51557, 51558 };
    /// The spell the proc casts at the shaman: it picks the friend and casts the heal.
    uint32 const AWAKENING_PICK = 52759;
    /// The heal, cast at the friend 52759 picked.
    uint32 const AWAKENING_HEAL = 52752;
    /// The reach of the pick, in yards: the talent's text, "within 40 yards" (51556's description), where 52759's own
    /// radius is 50.
    float const AWAKENING_RANGE = 40.0f;
    /// The most units the raid fill is asked for before the range cut: a raid of 40 and their pets, so that the fill never
    /// cuts a unit within reach for one beyond it.
    uint32 const RAID_SIZE = 80;

    /// 51556, 51557, 51558 effect 0, on a critical heal of the five: 52759 is cast at the shaman with the rank's percent
    /// of the whole heal, overheal included. Another effect of the talent is left to the engine.
    ProcOutcome AncestralAwakeningProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        int32 const points[MAX_EFFECT_INDEX] = { Shaman::AncestralAwakeningAmount(ctx.triggerAmount, ctx.damage), 0, 0 };
        bool const cast = ctx.CastTriggered(ctx.caster, AWAKENING_PICK, points);
        return ProcOutcome::Return(cast ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }

    /// 52759 effect 0's targets: the raid or party and their pets, the shaman and his pet included, by health percent, the
    /// lowest first (the engine's fill, the one Circle of Healing takes), then only the first within 40 yards of the shaman.
    /// The list is final: the engine's own 50-yard pick of one unit is not run for this spell any more.
    SpellHandlerOutcome<void> AwakeningTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.RaidOrPartyByHealthWithPets(RAID_SIZE);
        Shaman::AwakeningPick(ctx.targets, ctx.caster, AWAKENING_RANGE);
        return SpellHandlerOutcome<void>::Return();
    }

    /// 52759 effect 0, once for the unit picked: 52752 is cast at it with the effect's value, the share of the whole heal.
    /// A value of 0 or less heals nothing. The effect ends.
    SpellHandlerOutcome<void> AwakeningEffect(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.target && ctx.value > 0)
        {
            int32 const points[MAX_EFFECT_INDEX] = { ctx.value, 0, 0 };
            ctx.CastTriggered(*ctx.target, AWAKENING_HEAL, points);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// 52752: the heal takes Deep Healing for its target's health. The spell has no family, so the engine's mastery loop,
    /// which reads the mastery's class mask, never fits it.
    SpellHandlerOutcome<void> AwakeningDone(DamageDoneContext& ctx)
    {
        ctx.doneTotalMod *= Shaman::DeepHealingMultiplier(ctx.caster, ctx.victim);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterAncestralAwakening(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<OnProcHook>(registry, ANCESTRAL_AWAKENING_RANKS, &AncestralAwakeningProc);
    rows += RegisterScript<SelectTargetsHook>(registry, AWAKENING_PICK, &AwakeningTargets) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, AWAKENING_PICK, &AwakeningEffect) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, AWAKENING_HEAL, &AwakeningDone) ? 1 : 0;
    return rows;
}

int32 Shaman::AncestralAwakeningAmount(int32 percent, uint32 heal)
{
    if (percent <= 0)
    {
        return 0;
    }
    int64_t const amount = int64_t(heal) * percent / 100;
    return amount > INT32_MAX ? INT32_MAX : int32(amount);
}

int Shaman::AwakeningPickIndex(std::vector<float> const& distances, float range)
{
    for (size_t i = 0; i < distances.size(); ++i)
    {
        if (distances[i] <= range)
        {
            return int(i);
        }
    }
    return -1;
}

void Shaman::AwakeningPick(std::list<Unit*>& targets, Unit const& caster, float range)
{
    std::vector<float> distances;
    for (Unit* unit : targets)
    {
        // the fill's own reach rule (InReach: both units mapped into one frame), as a distance of 0 in reach and beyond it
        // out; a unit that cannot be measured is out of range
        distances.push_back(unit && InReach(caster, *unit, range) ? 0.0f : range + 1.0f);
    }
    int const index = AwakeningPickIndex(distances, range);
    Unit* picked = NULL;
    if (index >= 0)
    {
        std::list<Unit*>::const_iterator at = targets.begin();
        std::advance(at, index);
        picked = *at;
    }
    targets.clear();
    if (picked)
    {
        targets.push_back(picked);
    }
}
