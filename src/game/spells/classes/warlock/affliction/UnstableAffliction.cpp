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
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <cstdint>

namespace
{
    /// Unstable Affliction.
    uint32 const UNSTABLE_AFFLICTION[] = { 30108 };

    /// The creatures' Unstable Afflictions (the Hellfire Warder's, the Bloodwarder Centurion's and the Cultist Shard
    /// Watcher's 34439, Hex Lord Malacrass's 35183): their own text reads "$*9;s1", nine times their periodic damage.
    uint32 const CREATURE_UNSTABLE_AFFLICTION[] = { 34439, 35183 };

    /// The backlash a dispel of it casts at the dispeller: a hit of school damage and a silence of 4 s. The client data
    /// keeps it from critting (its AttributesEx2 hold SPELL_ATTR_EX2_CANT_CRIT, which UnitCombat::IsSpellCrit reads first), as
    /// the 4.1.0 notes say it "can no longer be critical".
    uint32 const BACKLASH = 31117;

    /// The periodic damage effect of Unstable Affliction, the one the backlash is reckoned from and whose script word
    /// holds it.
    SpellEffectIndex const PERIODIC_EFFECT = EFFECT_INDEX_1;

    /// The periodic damage effect of the creatures' Unstable Afflictions.
    SpellEffectIndex const CREATURE_PERIODIC_EFFECT = EFFECT_INDEX_0;

    /// The nine ticks the text counts ("$*9;s2", the creatures' "$*9;s1") and the doubling of the 4.1.0 notes.
    int64 const TICKS_IN_THE_TEXT = 9;
    int64 const DOUBLING = 2;

    /// The dispeller casts the backlash at himself, triggered, with the aura's caster as the original caster, so the
    /// hit is the caster's (his done side applies once) and, being the dispeller's own cast at himself, it is not
    /// rolled against him (UnitCombat::SpellHitResult): a dispel always pays it. A `damage` of 0 or less leaves the
    /// spell its own value. When the aura's caster cannot be found, the cast finds no original caster either: the hit
    /// is the dispeller's own and the silence does not land, as before these rows.
    void CastBacklash(Unit& dispeller, int32 damage, ObjectGuid casterGuid)
    {
        dispeller.CastCustomSpell(&dispeller, BACKLASH, damage > 0 ? &damage : NULL, NULL, NULL, true, NULL, NULL,
                                  casterGuid);
    }

    /// 30108: the holder of Unstable Affliction is made, and its caster is known. The backlash a dispel will cast is
    /// reckoned now (Warlock::ReckonUnstableAfflictionBacklash) and kept in the word of the periodic effect, as a damage
    /// over time takes its caster's numbers at its application. The aura's amounts are 0 by the time a removal's row
    /// runs, so the word is the only place the number lives. Nothing at the call before the stacking checks, and nothing
    /// for a holder whose caster cannot be found: its word stays 0.
    SpellHandlerOutcome<void> UnstableAfflictionApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.aura.ScriptWord(PERIODIC_EFFECT) = Warlock::ReckonUnstableAfflictionBacklash(*ctx.caster, ctx.target,
                                                                                         ctx.spell);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 30108: the holder of Unstable Affliction leaves its target and a dispel took it (AURA_REMOVE_BY_DISPEL, the
    /// dispeller named by AuraRemoveContext::dispeller): the dispeller takes the backlash (31117) for the holder's caster
    /// (CastBacklash). The damage is the word times the caster's Shadow damage done multiplier (31117 takes no damage
    /// modifier of its own: SPELL_ATTR_EX6_NO_DMG_MODS); a word of 0 (a holder whose caster was not found at its
    /// application) is reckoned now when the caster is found, and a caster not found leaves the word alone. Nothing for
    /// any other removal: an expiry, a recast, a death, a cancel, or a holder no dispel took.
    SpellHandlerOutcome<void> UnstableAfflictionRemoved(AuraRemoveContext& ctx)
    {
        if (!ctx.dispeller || ctx.mode != AURA_REMOVE_BY_DISPEL)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 backlash = ctx.aura.ScriptWord(PERIODIC_EFFECT);
        if (ctx.caster)
        {
            if (backlash == 0)
            {
                backlash = Warlock::ReckonUnstableAfflictionBacklash(*ctx.caster, ctx.target, ctx.spell);
            }
            backlash = Warlock::UnstableAfflictionBacklashDone(backlash,
                ctx.caster->Auras().GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, GetSpellSchoolMask(&ctx.spell)));
        }
        CastBacklash(*ctx.dispeller, backlash, ctx.aura.CasterGuid());
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 34439, 35183: a creature's Unstable Affliction leaves its target and a dispel took it: the dispeller takes the
    /// backlash at nine times the spell's periodic damage (Warlock::CreatureUnstableAfflictionBacklash), for the
    /// creature. Nothing for any other removal.
    SpellHandlerOutcome<void> CreatureUnstableAfflictionRemoved(AuraRemoveContext& ctx)
    {
        if (!ctx.dispeller || ctx.mode != AURA_REMOVE_BY_DISPEL)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const periodic = ctx.spell.CalculateSimpleValue(CREATURE_PERIODIC_EFFECT);
        CastBacklash(*ctx.dispeller, Warlock::CreatureUnstableAfflictionBacklash(periodic), ctx.aura.CasterGuid());
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterUnstableAffliction(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraApplyHook>(registry, UNSTABLE_AFFLICTION, &UnstableAfflictionApplied) +
           RegisterRanks<AuraRemoveHook>(registry, UNSTABLE_AFFLICTION, &UnstableAfflictionRemoved) +
           RegisterRanks<AuraRemoveHook>(registry, CREATURE_UNSTABLE_AFFLICTION, &CreatureUnstableAfflictionRemoved);
}

int32 Warlock::UnstableAfflictionBacklash(int32 base, int32 spellPower, float coefficient)
{
    double const periodic = base > 0 ? double(base) : 0.0;
    double const power = spellPower > 0 && coefficient > 0.0f ? double(spellPower) * double(coefficient) : 0.0;
    double const backlash = double(DOUBLING * TICKS_IN_THE_TEXT) * periodic + double(TICKS_IN_THE_TEXT) * power;
    return backlash >= double(INT32_MAX) ? INT32_MAX : int32(backlash);
}

int32 Warlock::ReckonUnstableAfflictionBacklash(Unit& caster, Unit& target, SpellEntry const& spell)
{
    SpellEffectEntry const* periodic = spell.GetSpellEffect(PERIODIC_EFFECT);
    return UnstableAfflictionBacklash(caster.Combat().CalculateSpellDamage(&target, &spell, PERIODIC_EFFECT),
                                      caster.Combat().SpellBaseDamageBonusDone(GetSpellSchoolMask(&spell)),
                                      periodic ? periodic->EffectBonusCoefficient : 0.0f);
}

int32 Warlock::UnstableAfflictionBacklashDone(int32 word, float multiplier)
{
    if (word <= 0 || multiplier <= 0.0f)
    {
        return 0;
    }
    double const done = double(word) * double(multiplier);
    return done >= double(INT32_MAX) ? INT32_MAX : int32(done);
}

int32 Warlock::CreatureUnstableAfflictionBacklash(int32 periodic)
{
    int64 const backlash = periodic > 0 ? TICKS_IN_THE_TEXT * int64(periodic) : 0;
    return backlash > int64(INT32_MAX) ? INT32_MAX : int32(backlash);
}
