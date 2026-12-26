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

#include "spells/classes/deathknight/ItemSpells.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/RuneService.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const OBLITERATE = 49020;
    uint32 const OBLITERATE_OFF_HAND = 66198;
    uint32 const SCOURGE_STRIKE_SHADOW = 70890;
    uint32 const RIME_RANKS[] = { 49188, 56822, 59057 };
    uint32 const FREEZING_FOG = 59052;

    /// The plain (not aura) value of effect `eff` of the set aura `spellId`, from the client data.
    int32 SetValue(uint32 spellId, SpellEffectIndex eff)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
        return spell ? spell->CalculateSimpleValue(eff) : 0;
    }

    /// 98971: the client's periodic dummy does nothing by itself; each tick casts 99055 on its holder.
    SpellHandlerOutcome<void> SmolderingRuneTick(PeriodicTickContext& ctx)
    {
        ctx.CastTriggeredByAura(ctx.target, DeathKnight::TIER_12_2P_POWER);
        return SpellHandlerOutcome<void>::Return();
    }

    /// 98970 taken off: Smoldering Rune goes with the set (the retail hotfix of 2011-08-04), at its holder's next
    /// update. Swapping one set piece for another, or a stat reset, takes 98970 off and puts it back before that
    /// update, so the time left is kept for the apply row below.
    SpellHandlerOutcome<void> SmolderingRuneSetRemoved(AuraRemoveContext& ctx)
    {
        if (SpellAuraHolder* rune = ctx.target.Auras().GetSpellAuraHolder(DeathKnight::TIER_12_2P_TICK))
        {
            AuraHandle handle(*rune);
            if (handle.Duration() > 0)
            {
                handle.ScriptWord(EFFECT_INDEX_0) = handle.Duration();
                handle.Expire();
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 98970 put on: a Smoldering Rune that its removal has just ended gets its time back.
    SpellHandlerOutcome<void> SmolderingRuneSetApplied(AuraApplyContext& ctx)
    {
        SpellAuraHolder* rune = ctx.real ? ctx.target.Auras().GetSpellAuraHolder(DeathKnight::TIER_12_2P_TICK) : NULL;
        if (rune)
        {
            AuraHandle handle(*rune);
            int32& left = handle.ScriptWord(EFFECT_INDEX_0);
            if (left > 0 && handle.Duration() == 0)
            {
                handle.Prolong(left);
            }
            left = 0;
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 49020, 66198, 70890: the hits tier 12's four pieces answers. Scourge Strike's weapon hit calls the same leaf
    /// from its own file (unholy/ScourgeStrike.cpp).
    SpellHandlerOutcome<void> FlamingTormentAfterHit(AfterHitContext& ctx)
    {
        DeathKnight::CastFlamingTorment(ctx);
        return SpellHandlerOutcome<void>::Return();
    }

    /// Rime with 105609: Freezing Fog holds two charges when the set's roll lands, else one, also over charges an
    /// earlier proc left (assumed). Without the set aura the engine casts it as it does.
    ProcOutcome RimeProc(OnProcContext& ctx)
    {
        if (!ctx.caster.Auras().HasAura(DeathKnight::TIER_13_DPS_2P))
        {
            return ProcOutcome::Continue();
        }

        ctx.CastTriggered(ctx.caster, FREEZING_FOG);
        if (SpellAuraHolder* fog = ctx.caster.Auras().GetSpellAuraHolder(FREEZING_FOG))
        {
            bool const lands = Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), DeathKnight::TIER_13_DPS_2P,
                                                       float(SetValue(DeathKnight::TIER_13_DPS_2P, EFFECT_INDEX_1)));
            AuraHandle(*fog).SetCharges(DeathKnight::FreezingFogCharges(lands));
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// 70656 follows its text, "whenever all your runes are on cooldown": any ability the client's proc flags let
    /// through gives Advantage while no rune is ready. The answer is final, so the effect's class mask, which lacks
    /// Obliterate and others, is not asked. Which abilities trigger it in retail is an inference from that text.
    SpellHandlerOutcome<bool> AllRunesSpentCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell && Runes::AllOnCooldown(ctx.owner));
    }
}

int32 DeathKnight::FlamingTormentPoints(uint32 damage, int32 percent)
{
    return percent > 0 ? int32(uint64(damage) * uint32(percent) / 100) : 0;
}

void DeathKnight::CastFlamingTorment(AfterHitContext& ctx)
{
    // the damage the hit dealt already holds the death knight's bonuses, so the Fire is a plain share of it
    // (Spells::DamageTakesNoDoneBonus lists 99000, which the client keeps from critical strikes)
    int32 const percent = HeldRankAmount(ctx.caster, { TIER_12_DPS_4P }, EFFECT_INDEX_0);
    int32 points[MAX_EFFECT_INDEX] = { FlamingTormentPoints(ctx.amount, percent), 0, 0 };
    if (points[0] > 0 && ctx.target.IsAlive())
    {
        ctx.CastTriggeredByAura(ctx.target, FLAMING_TORMENT, TIER_12_DPS_4P, EFFECT_INDEX_0, points);
    }
}

uint32 DeathKnight::FreezingFogCharges(bool lands)
{
    return lands ? 2 : 1;
}

int32 DeathKnight::RunicMasteryChance(bool quickened, bool readied, int32 readyChance, int32 corruptionChance)
{
    if (quickened)
    {
        return corruptionChance;
    }
    return readied ? readyChance : 0;
}

void DeathKnight::GrantRunicMastery(OnProcContext& ctx, bool quickened, bool readied)
{
    if (!ctx.caster.Auras().HasAura(TIER_13_DPS_4P))
    {
        return;
    }

    // 25% with a readied rune is assumed
    int32 const chance = RunicMasteryChance(quickened, readied,
                                            HeldRankAmount(ctx.caster, { TIER_13_DPS_4P }, EFFECT_INDEX_0),
                                            SetValue(TIER_13_DPS_4P, EFFECT_INDEX_1));
    if (chance > 0 && Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), TIER_13_DPS_4P, float(chance)))
    {
        ctx.CastTriggered(ctx.caster, RUNIC_MASTERY);
    }
}

uint32 DeathKnight::RegisterItemSpells(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, TIER_10_MELEE_4P, &AllRunesSpentCheckProc) ? 1 : 0;
    rows += RegisterScript<PeriodicTickHook>(registry, TIER_12_2P_TICK, &SmolderingRuneTick) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, TIER_12_2P, &SmolderingRuneSetRemoved) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, TIER_12_2P, &SmolderingRuneSetApplied) ? 1 : 0;
    for (uint32 spell : { OBLITERATE, SCOURGE_STRIKE_SHADOW, OBLITERATE_OFF_HAND })
    {
        rows += RegisterScript<AfterHitHook>(registry, spell, &FlamingTormentAfterHit) ? 1 : 0;
    }
    for (uint32 rank : RIME_RANKS)
    {
        rows += RegisterScript<OnProcHook>(registry, rank, &RimeProc) ? 1 : 0;
    }
    return rows;
}
