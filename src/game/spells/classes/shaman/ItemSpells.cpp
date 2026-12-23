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

#include "spells/classes/shaman/ItemSpells.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The old set and item spells, with what each casts: The Ten Storms' Lightning Shield (23551) and the free shield
    /// it gives (23552, whose hit is 27635), The Earthfury's Mana Surge (23572, energizing by 23571), The
    /// Earthshatterer's Totemic Power (28823), the Tier 6 trinket (40463, casting 40465 and 40466), and the T8 and T9
    /// Elemental and T10 Restoration bonuses (64928, 67228, 70808, casting 64930, 71824 and 70809).
    uint32 const TEN_STORMS_SHIELD_SET = 23551;
    uint32 const TEN_STORMS_SHIELD = 23552;
    uint32 const TEN_STORMS_SHIELD_HIT = 27635;
    uint32 const MANA_SURGE_SET = 23572;
    uint32 const MANA_SURGE = 23571;
    uint32 const TOTEMIC_POWER_SET = 28823;
    uint32 const TIER_6_TRINKET = 40463;
    uint32 const T8_ELEMENTAL_4P = 64928;
    uint32 const ELECTRIFIED = 64930;
    uint32 const T9_ELEMENTAL_4P = 67228;
    uint32 const T9_BURN = 71824;
    uint32 const T10_RESTORATION_4P = 70808;
    uint32 const T10_CHAINED_HEAL = 70809;

    SpellAuraProcResult CastResult(bool cast)
    {
        return cast ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED;
    }

    /// 23551: the unit casts 23552 at the unit healed; FAILED for an event with no other unit.
    ProcOutcome TenStormsShieldSetProc(OnProcContext& ctx)
    {
        if (!ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(CastResult(ctx.CastTriggered(*ctx.victim, TEN_STORMS_SHIELD)));
    }

    /// 23552: the unit casts 27635 at the attacker; FAILED for an event with no other unit.
    ProcOutcome TenStormsShieldProc(OnProcContext& ctx)
    {
        if (!ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(CastResult(ctx.CastTriggered(*ctx.victim, TEN_STORMS_SHIELD_HIT)));
    }

    /// 23572: the unit casts 23571 at himself, energizing 35 percent of the base cost of the heal that procced it, the
    /// spell's power-cost percentage of his base mana; FAILED without a proc spell and at 0.
    ProcOutcome ManaSurgeProc(OnProcContext& ctx)
    {
        if (!ctx.procSpell)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        uint32 const amount = Shaman::ManaSurgeAmount(ctx.procSpell->GetManaCostPercentage(), ctx.caster.GetCreateMana());
        if (!amount)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { int32(amount), 0, 0 };
        return ProcOutcome::Return(CastResult(ctx.CastTriggered(ctx.caster, MANA_SURGE, basePoints)));
    }

    /// 28823: the unit casts the buff of the unit healed's class at him (28824 to 28827); FAILED without a unit healed
    /// and for a class with no buff.
    ProcOutcome TotemicPowerProc(OnProcContext& ctx)
    {
        if (!ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        uint32 const buff = Shaman::TotemicPowerBuff(ctx.victim->getClass());
        if (!buff)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(CastResult(ctx.CastTriggered(*ctx.victim, buff)));
    }

    /// 40463: after Lightning Bolt or Healing Surge the unit casts 40465 at himself, after Stormstrike 40466, each with
    /// the chance Shaman::Tier6TrinketProc gives; FAILED without a proc spell, for another spell and for a failed roll.
    ProcOutcome Tier6TrinketOnProc(OnProcContext& ctx)
    {
        uint32 spellId = 0;
        uint32 chance = 0;
        if (!ctx.procSpell || !Shaman::Tier6TrinketProc(ctx.procSpell->ID, spellId, chance) || !roll_chance_i(int32(chance)))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(CastResult(ctx.CastTriggered(ctx.caster, spellId)));
    }

    /// The three set bonuses that cast a periodic spell for the aura's percent of the event's amount, split over its
    /// ticks, at the unit of the event; FAILED for an event with no other unit.
    ProcOutcome SetBonusDotProc(OnProcContext& ctx, uint32 spellId)
    {
        if (!ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] =
        {
            Shaman::SetBonusDotPoints(ctx.triggerAmount, ctx.damage, GetSpellAuraMaxTicks(spellId)), 0, 0
        };
        return ProcOutcome::Return(CastResult(ctx.CastTriggered(*ctx.victim, spellId, basePoints)));
    }

    /// 64928: Electrified (64930) on the enemy hit. 67228: 71824 on the enemy hit. 70808: Chained Heal (70809) on the
    /// unit healed.
    ProcOutcome T8Elemental4PProc(OnProcContext& ctx) { return SetBonusDotProc(ctx, ELECTRIFIED); }
    ProcOutcome T9Elemental4PProc(OnProcContext& ctx) { return SetBonusDotProc(ctx, T9_BURN); }
    ProcOutcome T10Restoration4PProc(OnProcContext& ctx) { return SetBonusDotProc(ctx, T10_CHAINED_HEAL); }

    /// Lightning Shield, Lightning Shield's set spell (28820) and Totemic Mastery's set spell (38443) with the aura it
    /// casts (38437).
    uint32 const LIGHTNING_SHIELD = 324;
    uint32 const LIGHTNING_SHIELD_SET = 28820;
    uint32 const TOTEMIC_MASTERY_SET = 38443;
    uint32 const TOTEMIC_MASTERY = 38437;

    /// Stormstrike (17364), the old Skyshatter set's bonus (38432, an override-class-scripts aura on Stormstrike) and
    /// the Agility buff it gives (38430).
    uint32 const STORMSTRIKE = 17364;
    uint32 const STORMSTRIKE_SET = 38432;
    uint32 const STORMSTRIKE_SET_BUFF = 38430;

    /// 28820: the tick takes the aura off its holder when he holds no Lightning Shield.
    SpellHandlerOutcome<void> LightningShieldSetTick(PeriodicTickContext& ctx)
    {
        if (!Shaman::LightningShieldSetKeeps(ctx.target.Auras().HasAura(LIGHTNING_SHIELD)))
        {
            ctx.target.Auras().RemoveAurasDueToSpell(LIGHTNING_SHIELD_SET);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// 38443: the tick casts 38437 at its holder, triggered by the aura, while all four totem slots are used, and takes it
    /// off him otherwise.
    SpellHandlerOutcome<void> TotemicMasterySetTick(PeriodicTickContext& ctx)
    {
        if (Shaman::TotemicMasteryCasts(ctx.target.IsAllTotemSlotsUsed()))
        {
            ctx.CastTriggeredByAura(ctx.target, TOTEMIC_MASTERY);
        }
        else
        {
            ctx.target.Auras().RemoveAurasDueToSpell(TOTEMIC_MASTERY);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// 17364: a Stormstrike cast gives its caster the set's Agility buff while he holds the set bonus.
    SpellHandlerOutcome<void> StormstrikeSetBuff(AfterCastContext& ctx)
    {
        if (Shaman::StormstrikeSetBuffs(ctx.caster.Auras().HasAura(STORMSTRIKE_SET)))
        {
            ctx.CastTriggered(ctx.caster, STORMSTRIKE_SET_BUFF);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterItemSpells(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<PeriodicTickHook>(registry, LIGHTNING_SHIELD_SET, &LightningShieldSetTick) ? 1 : 0;
    rows += RegisterScript<PeriodicTickHook>(registry, TOTEMIC_MASTERY_SET, &TotemicMasterySetTick) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, STORMSTRIKE, &StormstrikeSetBuff) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, TEN_STORMS_SHIELD_SET, &TenStormsShieldSetProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, TEN_STORMS_SHIELD, &TenStormsShieldProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, MANA_SURGE_SET, &ManaSurgeProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, TOTEMIC_POWER_SET, &TotemicPowerProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, TIER_6_TRINKET, &Tier6TrinketOnProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, T8_ELEMENTAL_4P, &T8Elemental4PProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, T9_ELEMENTAL_4P, &T9Elemental4PProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, T10_RESTORATION_4P, &T10Restoration4PProc) ? 1 : 0;
    return rows;
}

uint32 Shaman::ManaSurgeAmount(uint32 costPercent, uint32 baseMana)
{
    return uint32(uint64(baseMana) * costPercent * 35 / 10000);
}

uint32 Shaman::TotemicPowerBuff(uint8 classId)
{
    switch (classId)
    {
        case CLASS_PALADIN:
        case CLASS_PRIEST:
        case CLASS_SHAMAN:
        case CLASS_DRUID:
            return 28824;
        case CLASS_MAGE:
        case CLASS_WARLOCK:
            return 28825;
        case CLASS_HUNTER:
        case CLASS_ROGUE:
            return 28826;
        case CLASS_WARRIOR:
            return 28827;
        default:
            return 0;
    }
}

bool Shaman::Tier6TrinketProc(uint32 procSpellId, uint32& spellId, uint32& chance)
{
    switch (procSpellId)
    {
        case 8004:      // Healing Surge
            spellId = 40465;
            chance = 10;
            return true;
        case 403:       // Lightning Bolt
            spellId = 40465;
            chance = 15;
            return true;
        case 17364:     // Stormstrike
            spellId = 40466;
            chance = 50;
            return true;
        default:
            return false;
    }
}

int32 Shaman::SetBonusDotPoints(int32 percent, uint32 damage, uint32 ticks)
{
    if (!ticks)
    {
        return 0;
    }
    return int32(percent * damage / 100) / int32(ticks);
}

bool Shaman::LightningShieldSetKeeps(bool holdsLightningShield)
{
    return holdsLightningShield;
}

bool Shaman::TotemicMasteryCasts(bool allTotemSlotsUsed)
{
    return allTotemSlotsUsed;
}

bool Shaman::StormstrikeSetBuffs(bool holdsSetBonus)
{
    return holdsSetBonus;
}
