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

#include "spells/classes/warlock/affliction/UnstableAffliction.h"
#include "spells/data/SpellMgr.h"
#include "entities/Unit.h"

#include <cstdint>

namespace
{
    /// Unstable Affliction.
    uint32 const UNSTABLE_AFFLICTION[] = { 30108 };

    /// The backlash a dispel of it casts at the dispeller: a hit of school damage and a silence of 4 s.
    uint32 const BACKLASH[] = { 31117 };

    /// The periodic damage effect of Unstable Affliction, the one the backlash is reckoned from and whose script word
    /// holds it.
    SpellEffectIndex const PERIODIC_EFFECT = EFFECT_INDEX_1;

    /// 30108: the holder of Unstable Affliction is made, and its caster is known. The backlash a dispel will cast is
    /// reckoned now and kept in the word of the periodic effect: the effect's value at the caster's level, before his
    /// spell power (Unit::CalculateSpellDamage, as the aura's own amount starts from it), and his Shadow spell power
    /// (Unit::SpellBaseDamageBonusDone of the spell's school), which Warlock::UnstableAfflictionBacklash joins. The
    /// aura's amounts are 0 by the time a removal's row runs, so the word is the only place the number lives. Nothing at
    /// the call before the stacking checks, and nothing for a holder whose caster cannot be found: its word stays 0.
    SpellHandlerOutcome<void> UnstableAfflictionApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const base = ctx.caster->CalculateSpellDamage(&ctx.target, &ctx.spell, PERIODIC_EFFECT);
        int32 const spellPower = ctx.caster->SpellBaseDamageBonusDone(GetSpellSchoolMask(&ctx.spell));
        ctx.aura.ScriptWord(PERIODIC_EFFECT) = Warlock::UnstableAfflictionBacklash(base, spellPower);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 30108: the holder of Unstable Affliction leaves its target and a dispel took it (AURA_REMOVE_BY_DISPEL, the
    /// dispeller named by AuraRemoveContext::dispeller): the target casts the backlash (31117) at the dispeller,
    /// triggered, for the holder's caster (AuraRemoveContext::CastTriggered), so the cast is the caster's and his Shadow
    /// Mastery applies to it. The word is the damage (31117's first effect holds no coefficient, so the engine adds no
    /// spell power to it); a word of 0 casts the spell with its own value, and its silence in either case. Nothing for
    /// any other removal: an expiry, a recast, a death, a cancel, or a holder no dispel took.
    SpellHandlerOutcome<void> UnstableAfflictionRemoved(AuraRemoveContext& ctx)
    {
        if (!ctx.dispeller || ctx.mode != AURA_REMOVE_BY_DISPEL)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const points[MAX_EFFECT_INDEX] = { ctx.aura.ScriptWord(PERIODIC_EFFECT), 0, 0 };
        ctx.CastTriggered(*ctx.dispeller, BACKLASH[0], points);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 31117: the backlash never crits (the 4.1.0 notes: it "can no longer be critical"): its crit chance is 0 whatever
    /// the warlock's, the victim's and the aura's add.
    SpellHandlerOutcome<void> BacklashCritChance(CritChanceContext& ctx)
    {
        ctx.critChance = 0.0f;
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The nine ticks the text counts ("$*9;s2"), the doubling of the 4.1.0 notes, and the coefficient of the periodic
    /// effect's second row (0.2, in hundredths) the spell power part takes.
    int64 const TICKS_IN_THE_TEXT = 9;
    int64 const DOUBLING = 2;
    int64 const SPELL_POWER_HUNDREDTHS = 20;
}

uint32 Warlock::RegisterUnstableAffliction(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraApplyHook>(registry, UNSTABLE_AFFLICTION, &UnstableAfflictionApplied) +
           RegisterRanks<AuraRemoveHook>(registry, UNSTABLE_AFFLICTION, &UnstableAfflictionRemoved) +
           RegisterRanks<CritChanceHook>(registry, BACKLASH, &BacklashCritChance);
}

int32 Warlock::UnstableAfflictionBacklash(int32 base, int32 spellPower)
{
    int64 const periodic = base > 0 ? int64(base) : 0;
    int64 const power = spellPower > 0 ? int64(spellPower) : 0;
    int64 const backlash = DOUBLING * TICKS_IN_THE_TEXT * periodic + TICKS_IN_THE_TEXT * SPELL_POWER_HUNDREDTHS * power / 100;
    return backlash > int64(INT32_MAX) ? INT32_MAX : int32(backlash);
}
