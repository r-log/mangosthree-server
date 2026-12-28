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

#include "spells/classes/rogue/combat/BanditsGuile.h"
#include "data/dbc/DBCStores.h"
#include "entities/object/ObjectLookup.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "Utilities/Timer.h"

#include <cstddef>

namespace
{
    uint32 const SINISTER_STRIKE = 1752;
    uint32 const REVEALING_STRIKE = 84617;
    uint32 const REDIRECT = 73981;
    uint32 const SUCCESSES_A_LEVEL = 4;
    uint32 const MOST_SUCCESSES = 12;
    size_t const LEVELS = sizeof(Rogue::INSIGHTS) / sizeof(Rogue::INSIGHTS[0]);

    Rogue::Insight ReadInsight(AuraHandle& talent)
    {
        Rogue::Insight insight;
        insight.successes = uint32(talent.ScriptWord(EFFECT_INDEX_0));
        insight.renewedAt = uint32(talent.ScriptWord(EFFECT_INDEX_1));
        insight.target = uint32(talent.ScriptWord(EFFECT_INDEX_2));
        return insight;
    }

    void WriteInsight(AuraHandle& talent, Rogue::Insight const& insight)
    {
        talent.ScriptWord(EFFECT_INDEX_0) = int32(insight.successes);
        talent.ScriptWord(EFFECT_INDEX_1) = int32(insight.renewedAt);
        talent.ScriptWord(EFFECT_INDEX_2) = int32(insight.target);
    }

    /// Takes the debuff of `rogue` off the enemy that holds it, when one does.
    void DropDebuff(Unit& rogue)
    {
        UnitAuras::TrackedAuraTargetMap const& tracked =
            rogue.Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_SINGLE_TARGET);
        for (UnitAuras::TrackedAuraTargetMap::const_iterator i = tracked.begin(); i != tracked.end(); ++i)
        {
            if (i->first && i->first->ID == Rogue::INSIGHT_DEBUFF)
            {
                // the removal changes the map: the guid is copied and the walk ends here
                ObjectGuid const former = i->second;
                if (Unit* enemy = ObjectLookup::GetUnit(rogue, former))
                {
                    enemy->Auras().RemoveAurasByCasterSpell(Rogue::INSIGHT_DEBUFF, rogue.GetObjectGuid());
                }
                return;
            }
        }
    }

    /// `unit`'s aura of `spell` from `caster` with `left` ms to run, cast by `ctx` when it is not there. One that is
    /// there gets a whole duration only when it was renewed now; else its own time stands (a Redirect hands it over).
    template <class Context>
    SpellAuraHolder* Keep(Context& ctx, Unit& unit, uint32 spell, uint32 left, int32 const* basePoints)
    {
        ObjectGuid const caster = ctx.caster.GetObjectGuid();
        SpellAuraHolder* holder = unit.Auras().GetSpellAuraHolder(spell, caster);
        if (holder)
        {
            if (left == Rogue::INSIGHT_MS)
            {
                AuraHandle(*holder).RestartDuration();
            }
            return holder;
        }
        ctx.CastTriggered(unit, spell, basePoints);
        holder = unit.Auras().GetSpellAuraHolder(spell, caster);
        if (holder && left < Rogue::INSIGHT_MS)
        {
            AuraHandle held(*holder);
            held.Shorten(held.Duration() - int32(left));
        }
        return holder;
    }

    /// The auras of `insight` on the rogue (ctx.caster) and on `target`, the enemy it is about.
    template <class Context>
    void Show(Context& ctx, Unit& target, Rogue::Insight const& insight, uint32 nowMs)
    {
        Unit& rogue = ctx.caster;
        uint32 const left = Rogue::InsightLeft(insight, nowMs);
        uint32 const level = Rogue::InsightLevel(insight, nowMs);
        for (uint32 n = 0; n < LEVELS; ++n)
        {
            if (n + 1 != level)
            {
                rogue.Auras().RemoveAurasDueToSpell(Rogue::INSIGHTS[n]);
            }
        }
        if (!level)
        {
            DropDebuff(rogue);
            return;
        }

        SpellAuraHolder* const buff = Keep(ctx, rogue, Rogue::INSIGHTS[level - 1], left, NULL);
        if (!buff)
        {
            return;
        }
        // the level's percent is the client's dummy amount of its buff
        int32 const percent = AuraHandle(*buff).Amount(EFFECT_INDEX_0);
        int32 const points[MAX_EFFECT_INDEX] = { percent, percent, 0 };
        if (SpellAuraHolder* const debuff = Keep(ctx, target, Rogue::INSIGHT_DEBUFF, left, points))
        {
            AuraHandle held(*debuff);
            held.SetAmount(EFFECT_INDEX_0, percent);
            held.SetAmount(EFFECT_INDEX_1, percent);
        }
    }

    SpellHandlerOutcome<bool> StrikesCount(CheckProcContext& ctx)
    {
        uint32 const spell = ctx.procSpell ? ctx.procSpell->ID : 0;
        return SpellHandlerOutcome<bool>::Return(spell == SINISTER_STRIKE || spell == REVEALING_STRIKE);
    }

    SpellHandlerOutcome<SpellAuraProcResult> GuileProc(OnProcContext& ctx)
    {
        typedef SpellHandlerOutcome<SpellAuraProcResult> Outcome;
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return Outcome::Continue();
        }
        if (!ctx.victim)
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }

        uint32 const now = getMSTime();
        Rogue::Insight const before = ReadInsight(ctx.aura);
        Rogue::Insight const after =
            Rogue::AfterSuccess(before, Rogue::TargetKey(ctx.victim->GetObjectGuid().GetRawValue()), now);
        if (after.successes == before.successes && after.target == before.target &&
            after.renewedAt == before.renewedAt)
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }
        WriteInsight(ctx.aura, after);
        Show(ctx, *ctx.victim, after, now);
        return Outcome::Return(SPELL_AURA_PROC_OK);
    }

    /// The talent gone, so is what it gave: the rogue's buff and the debuff on his enemy.
    SpellHandlerOutcome<void> TalentGone(AuraRemoveContext& ctx)
    {
        for (uint32 insight : Rogue::INSIGHTS)
        {
            ctx.target.Auras().RemoveAurasDueToSpell(insight);
        }
        DropDebuff(ctx.target);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Redirect takes the insight along: level, count and time go over, only the enemy changes. Redirect.cpp has moved
    /// the points by now.
    SpellHandlerOutcome<void> RedirectInsight(AfterCastContext& ctx)
    {
        if (!ctx.enemiesHit || !ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellAuraHolder* talent = NULL;
        for (size_t n = sizeof(Rogue::BANDITS_GUILE_RANKS) / sizeof(Rogue::BANDITS_GUILE_RANKS[0]); n-- && !talent;)
        {
            talent = ctx.caster.Auras().GetSpellAuraHolder(Rogue::BANDITS_GUILE_RANKS[n], ctx.caster.GetObjectGuid());
        }
        if (!talent)
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        AuraHandle held(*talent);
        uint32 const now = getMSTime();
        Rogue::Insight insight = ReadInsight(held);
        if (!Rogue::InsightLeft(insight, now))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        insight.target = Rogue::TargetKey(ctx.target->GetObjectGuid().GetRawValue());
        WriteInsight(held, insight);
        Show(ctx, *ctx.target, insight, now);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Rogue::TargetKey(uint64 rawGuid)
{
    return uint32(rawGuid) ^ uint32(rawGuid >> 32);
}

Rogue::Insight Rogue::AfterSuccess(Insight const& now, uint32 target, uint32 nowMs)
{
    Insight next = now;
    if (target != now.target || !InsightLeft(now, nowMs))
    {
        next.successes = 1;
    }
    else if (now.successes >= MOST_SUCCESSES)
    {
        return next;
    }
    else
    {
        ++next.successes;
    }
    next.renewedAt = nowMs;
    next.target = target;
    return next;
}

uint32 Rogue::InsightLeft(Insight const& now, uint32 nowMs)
{
    // the unsigned difference holds across the clock's wrap
    uint32 const gone = nowMs - now.renewedAt;
    return now.successes && gone < INSIGHT_MS ? INSIGHT_MS - gone : 0;
}

uint32 Rogue::InsightLevel(Insight const& now, uint32 nowMs)
{
    return InsightLeft(now, nowMs) ? now.successes / SUCCESSES_A_LEVEL : 0;
}

uint32 Rogue::RegisterBanditsGuile(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, BANDITS_GUILE_RANKS, &StrikesCount);
    rows += RegisterRanks<OnProcHook>(registry, BANDITS_GUILE_RANKS, &GuileProc);
    rows += RegisterRanks<AuraRemoveHook>(registry, BANDITS_GUILE_RANKS, &TalentGone);
    rows += RegisterScript<AfterCastHook>(registry, REDIRECT, &RedirectInsight) ? 1 : 0;
    return rows;
}
