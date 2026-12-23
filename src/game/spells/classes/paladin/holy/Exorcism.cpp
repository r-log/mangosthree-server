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

#include "spells/classes/paladin/holy/Exorcism.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    uint32 const EXORCISM = 879;
    /// Glyph of Exorcism: its first effect holds the percent of the hit the damage over time adds.
    uint32 const GLYPH_OF_EXORCISM = 54934;

    /// The share of the greater of spell power and attack power Exorcism's first effect adds, from 879's text:
    /// "(m1 + M1) / 2 + 0.344 x the greater of spell power and attack power".
    float const POWER_SHARE = 0.344f;

    /// 879 effect 0: the value takes the power share. The effect holds no coefficient of its own, so the engine's done
    /// step adds none; the done percents follow as for any hit.
    SpellHandlerOutcome<void> ExorcismValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.value += Paladin::ExorcismPowerShare(ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK),
                                                 ctx.caster.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY));
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 879: the damage over time (the second effect) belongs to Glyph of Exorcism; a caster who holds none puts none on
    /// the unit the hit reaches.
    SpellHandlerOutcome<void> ExorcismPreHit(PreHitContext& ctx)
    {
        if (!ctx.caster.Auras().HasAura(GLYPH_OF_EXORCISM))
        {
            ctx.SkipEffect(EFFECT_INDEX_1);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 879, after the hit: with the glyph, the tick of the caster's holder on the target is the glyph's percent of the
    /// hit (its absorbed and resisted parts too) over the holder's ticks. The holder stands by now: the engine puts a
    /// cast's aura on its target before it deals the damage (Spell::DoAllEffectOnTarget). A hit that left no holder
    /// (the damage over time was skipped, or the target is immune to it) changes nothing. The hit this row reads is
    /// the dealt one, after the target's taken percents, which each tick takes again: no context holds the hit before
    /// that step, so the glyph's part follows the taken percents twice (a known gap).
    SpellHandlerOutcome<void> ExorcismAfterHit(AfterHitContext& ctx)
    {
        SpellAuraHolder* glyph = ctx.caster.Auras().GetSpellAuraHolder(GLYPH_OF_EXORCISM);
        SpellAuraHolder* holder = ctx.target.Auras().GetSpellAuraHolder(EXORCISM, ctx.caster.GetObjectGuid());
        if (!glyph || !holder)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        AuraHandle const percent(*glyph);
        AuraHandle tick(*holder);
        int32 const period = tick.Period(EFFECT_INDEX_1);
        if (!tick.HasEffect(EFFECT_INDEX_1) || period <= 0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const hit = ctx.amount + ctx.absorbed + ctx.resisted;
        tick.SetAmount(EFFECT_INDEX_1, Paladin::ExorcismGlyphTick(hit, percent.Amount(EFFECT_INDEX_0),
                                                                  tick.MaxDuration() / period));
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 879: against a Demon or an Undead the hit always crits (the client's text names the hit: a tick of the glyph's
    /// damage over time rolls its own chance).
    SpellHandlerOutcome<void> ExorcismCrit(CritChanceContext& ctx)
    {
        if (ctx.damageType == SPELL_DIRECT_DAMAGE && Paladin::ExorcismAlwaysCrits(ctx.victim.GetCreatureTypeMask()))
        {
            ctx.critChance = 100.0f;
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 879 at the cast's end: the roll of Divine Purpose, once for a cast that landed on an enemy.
    SpellHandlerOutcome<void> ExorcismAfterCast(AfterCastContext& ctx)
    {
        Paladin::RollDivinePurpose(ctx, true);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterExorcism(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<EffectValueHook>(registry, EXORCISM, &ExorcismValue) ? 1 : 0;
    rows += RegisterScript<PreHitHook>(registry, EXORCISM, &ExorcismPreHit) ? 1 : 0;
    rows += RegisterScript<AfterHitHook>(registry, EXORCISM, &ExorcismAfterHit) ? 1 : 0;
    rows += RegisterScript<CritChanceHook>(registry, EXORCISM, &ExorcismCrit) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, EXORCISM, &ExorcismAfterCast) ? 1 : 0;
    return rows;
}

int32 Paladin::ExorcismPowerShare(float attackPower, int32 spellPower)
{
    float const greater = std::max(attackPower, float(std::max(spellPower, 0)));
    return int32(POWER_SHARE * greater);
}

int32 Paladin::ExorcismGlyphTick(uint32 hit, int32 percent, int32 ticks)
{
    if (ticks <= 0 || percent <= 0)
    {
        return 0;
    }
    return int32(uint64(hit) * uint64(percent) / 100 / uint64(ticks));
}

bool Paladin::ExorcismAlwaysCrits(uint32 creatureTypeMask)
{
    return (creatureTypeMask & CREATURE_TYPEMASK_DEMON_OR_UNDEAD) != 0;
}
