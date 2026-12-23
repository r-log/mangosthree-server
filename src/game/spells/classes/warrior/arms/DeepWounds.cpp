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

#include "spells/classes/warrior/arms/DeepWounds.h"
#include "spells/classes/warrior/arms/BloodFrenzy.h"
#include "spells/data/SpellMgr.h"
#include "combat/SpellBonus.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitCombat.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 12834, 12849, 12867: the ranks of Deep Wounds.
    uint32 const DEEP_WOUNDS_RANKS[] = { 12834, 12849, 12867 };

    /// The ticks the bleed (12721) deals: its duration over its periodic effect's period; 0 when the spell store has
    /// no 12721 or its effect no period.
    uint32 BleedTicks()
    {
        SpellEntry const* bleed = sSpellStore.LookupEntry(Warrior::DEEP_WOUNDS_BLEED);
        SpellEffectEntry const* effect = bleed ? bleed->GetSpellEffect(EFFECT_INDEX_0) : NULL;
        int32 const duration = GetSpellDuration(bleed);
        if (!effect || !effect->EffectAuraPeriod || duration <= 0)
        {
            return 0;
        }
        return uint32(duration) / effect->EffectAuraPeriod;
    }

    /// The weapon's average damage as the field holds it, with the bonuses of his auras: the off hand's pair when he
    /// dual-wields and the main hand's swing timer is the longer, else the main hand's.
    float WeaponAverage(Unit& warrior)
    {
        if (warrior.Combat().haveOffhandWeapon() && warrior.Combat().getAttackTimer(BASE_ATTACK) > warrior.Combat().getAttackTimer(OFF_ATTACK))
        {
            return (warrior.GetFloatValue(UNIT_FIELD_MINOFFHANDDAMAGE) + warrior.GetFloatValue(UNIT_FIELD_MAXOFFHANDDAMAGE)) / 2;
        }
        return (warrior.GetFloatValue(UNIT_FIELD_MINDAMAGE) + warrior.GetFloatValue(UNIT_FIELD_MAXDAMAGE)) / 2;
    }

    /// 12834, 12849, 12867, their first effect: a critical strike of a living victim casts the bleed at him with the
    /// rank's share of the weapon's average damage a tick. A tick of 0 casts nothing (a bleed of one point a tick would
    /// replace a running one), and the proc fails.
    ProcOutcome DeepWoundsProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        if (!(ctx.procEx & PROC_EX_CRITICAL_HIT) || !ctx.victim || !ctx.victim->IsAlive())
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const tick = Warrior::DeepWoundsTick(WeaponAverage(ctx.caster), ctx.spell.ID, BleedTicks());
        if (tick <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { tick, 0, 0 };
        return ProcOutcome::Return(ctx.CastTriggered(*ctx.victim, Warrior::DEEP_WOUNDS_BLEED, basePoints)
                                       ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }

    /// 12721, its removal: when the warrior holds no other bleed on the unit (Rend's 94009), his Blood Frenzy debuffs
    /// on it go (Warrior::EndBloodFrenzyAfterLastBleed). The removal's boosts run after it.
    SpellHandlerOutcome<void> DeepWoundsRemoved(AuraRemoveContext& ctx)
    {
        Warrior::EndBloodFrenzyAfterLastBleed(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterDeepWounds(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<OnProcHook>(registry, DEEP_WOUNDS_RANKS, &DeepWoundsProc);
    rows += RegisterScript<AuraRemoveHook>(registry, DEEP_WOUNDS_BLEED, &DeepWoundsRemoved) ? 1 : 0;
    return rows;
}

uint32 Warrior::DeepWoundsPercent(uint32 rankSpellId)
{
    switch (rankSpellId)
    {
        case 12834: return 16;
        case 12849: return 32;
        case 12867: return 48;
        default:    return 0;
    }
}

int32 Warrior::DeepWoundsTick(float weaponAverage, uint32 rankSpellId, uint32 ticks)
{
    uint32 const percent = DeepWoundsPercent(rankSpellId);
    return percent ? Combat::DotShareTick(weaponAverage, percent, ticks) : 0;
}
