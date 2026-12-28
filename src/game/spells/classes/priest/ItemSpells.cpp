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

#include "spells/classes/priest/ItemSpells.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const PRIEST_TIER_6_TRINKET[] = { 40438 };
    uint32 const ORACLE_HEALING_BONUS[] = { 26169 };
    uint32 const FROZEN_SHADOWEAVE[] = { 39372 };
    uint32 const GREATER_HEAL_TIER_3[] = { 28809 };
    uint32 const PRIEST_T10_HEALER_2P[] = { 70770 };
    uint32 const GREATER_HEAL_REFUND[] = { 37594 };

    /// What the auras cast.
    uint32 const TRINKET_AFTER_SHADOW_WORD_PAIN = 40441;
    uint32 const TRINKET_AFTER_RENEW = 40440;
    uint32 const ORACLE_HEAL = 26170;
    uint32 const FROZEN_SHADOWEAVE_HEAL = 39373;
    uint32 const GREATER_HEAL_BONUS = 28810;
    uint32 const BLESSED_HEALING = 70772;
    uint32 const EFFICIENCY = 37595;

    /// The spells the trinket's proc spell is told from: Shadow Word: Pain (589 and the creatures' 27605) and 8129,
    /// which the engine's mask 0x10 named for Renew and which is Mana Burn in the 4.3.4 data. The aura procs on Shadow
    /// Word: Pain's periodic damage (spell_proc_event 40438: family 6, mask 0x8040; Renew's heal ticks are refused), so
    /// 40441 fires and 40440 never does. The row tests ids where the engine tested the proc spell's mask bits; the two
    /// agree only with that world row (without it, the family 0 spells 97128, 98734 and 106218 would get 40441).
    uint32 const SHADOW_WORD_PAIN_A = 589;
    uint32 const SHADOW_WORD_PAIN_B = 27605;
    uint32 const MANA_BURN = 8129;

    /// 40438: Priest Tier 6 Trinket: the proc of its dummy effect: after Shadow Word: Pain (589, 27605) the unit casts
    /// 40441 at himself, after the spell the engine took for Renew (8129) 40440, triggered by the aura. FAILED for any
    /// other proc spell, or none; and for a cast the proc cooldown or a dead target refuses.
    ProcOutcome PriestTier6TrinketProc(OnProcContext& ctx)
    {
        if (!Priest::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        uint32 const spellId = Priest::TierSixTrinketSpell(ctx.procSpell ? ctx.procSpell->ID : 0);
        if (!spellId)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(Priest::CastProcSpell(ctx, ctx.caster, spellId));
    }

    /// 26169: Oracle Healing Bonus: the proc of its dummy effect: the unit casts 26170 at himself, triggered by the
    /// aura, for a tenth of the heal.
    ProcOutcome OracleHealingBonusProc(OnProcContext& ctx)
    {
        if (!Priest::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { Priest::OracleHealingPoints(ctx.damage), 0, 0 };
        return ProcOutcome::Return(Priest::CastProcSpell(ctx, ctx.caster, ORACLE_HEAL, basePoints));
    }

    /// 39372: Frozen Shadoweave: the proc of its dummy effect: after a frost or shadow spell the unit casts 39373 at
    /// himself, triggered by the aura, for the aura's percent of the damage. FAILED for a proc spell of no frost or
    /// shadow school, or none.
    ProcOutcome FrozenShadoweaveProc(OnProcContext& ctx)
    {
        if (!Priest::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.procSpell || !Priest::FrozenShadoweaveTakes(GetSpellSchoolMask(ctx.procSpell)))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { Priest::FrozenShadoweavePoints(ctx.damage, ctx.triggerAmount), 0, 0 };
        // a hit absorbed whole brings no damage, and a base point of 0 would keep the heal's own value
        if (basePoints[0] <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(Priest::CastProcSpell(ctx, ctx.caster, FROZEN_SHADOWEAVE_HEAL, basePoints));
    }

    /// 28809: Greater Heal (Vestments of Faith, Tier 3): the proc of its dummy effect: the unit casts 28810 at the
    /// unit healed, triggered by the aura. FAILED for an event with no other unit.
    ProcOutcome GreaterHealTier3Proc(OnProcContext& ctx)
    {
        if (!Priest::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(Priest::CastProcSpell(ctx, *ctx.victim, GREATER_HEAL_BONUS));
    }

    /// 70770: Item - Priest T10 Healer 2P Bonus: the proc of its dummy effect: the unit casts 70772 at the unit
    /// healed, triggered by the aura, for the aura's percent of the heal split over the ticks of 70772. FAILED for
    /// an event with no other unit.
    ProcOutcome PriestT10Healer2PProc(OnProcContext& ctx)
    {
        if (!Priest::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] =
        {
            Priest::BlessedHealingPoints(ctx.triggerAmount, ctx.damage, GetSpellAuraMaxTicks(BLESSED_HEALING)), 0, 0
        };
        return ProcOutcome::Return(Priest::CastProcSpell(ctx, *ctx.victim, BLESSED_HEALING, basePoints));
    }

    /// 37594: Greater Heal Refund (the Avatar Raiment's set bonus): the proc of its proc-trigger effect: a heal that
    /// brings the unit healed to full health, as it was not before, makes the engine's own cast of 37595 (Efficiency)
    /// at that unit (the proc is a positive spell's: the unit healed, not the priest: to file). FAILED for an event
    /// with no other unit, for one at full health and for a heal short of full.
    ProcOutcome GreaterHealRefundProc(OnProcContext& ctx)
    {
        if (!Priest::ProcEffectIs(ctx, SPELL_AURA_PROC_TRIGGER_SPELL))
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (!Priest::GreaterHealRefundFills(ctx.victim->GetHealth(), ctx.victim->GetMaxHealth(), ctx.damage))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(Priest::CastProcTriggerSpell(ctx, EFFICIENCY, NULL));
    }
}

uint32 Priest::RegisterItemSpells(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, PRIEST_TIER_6_TRINKET, &PriestTier6TrinketProc) +
           RegisterRanks<OnProcHook>(registry, ORACLE_HEALING_BONUS, &OracleHealingBonusProc) +
           RegisterRanks<OnProcHook>(registry, FROZEN_SHADOWEAVE, &FrozenShadoweaveProc) +
           RegisterRanks<OnProcHook>(registry, GREATER_HEAL_TIER_3, &GreaterHealTier3Proc) +
           RegisterRanks<OnProcHook>(registry, PRIEST_T10_HEALER_2P, &PriestT10Healer2PProc) +
           RegisterRanks<OnProcHook>(registry, GREATER_HEAL_REFUND, &GreaterHealRefundProc);
}

uint32 Priest::TierSixTrinketSpell(uint32 procSpellId)
{
    if (procSpellId == SHADOW_WORD_PAIN_A || procSpellId == SHADOW_WORD_PAIN_B)
    {
        return TRINKET_AFTER_SHADOW_WORD_PAIN;
    }
    return procSpellId == MANA_BURN ? TRINKET_AFTER_RENEW : 0;
}

bool Priest::GreaterHealRefundFills(uint32 health, uint32 maxHealth, uint32 heal)
{
    if (health == maxHealth)
    {
        return false;
    }
    return maxHealth - health <= heal;
}

bool Priest::FrozenShadoweaveTakes(uint32 schoolMask)
{
    return (schoolMask & (SPELL_SCHOOL_MASK_FROST | SPELL_SCHOOL_MASK_SHADOW)) != 0;
}

int32 Priest::OracleHealingPoints(uint32 damage)
{
    return int32(damage * 10 / 100);
}

int32 Priest::FrozenShadoweavePoints(uint32 damage, int32 percent)
{
    return int32(damage * percent / 100);
}

int32 Priest::BlessedHealingPoints(int32 percent, uint32 damage, uint32 ticks)
{
    return int32(percent * damage / 100) / int32(ticks);
}
