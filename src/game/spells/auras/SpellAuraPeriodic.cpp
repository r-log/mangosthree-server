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

/**
 * @file SpellAuras.cpp
 * @brief Spell aura implementation
 *
 * This file implements the SpellAura class which handles spell auras:
 * - Aura application and removal
 * - Aura effect processing (stat modifiers, DoTs, HoTs, etc.)
 * - Aura stacking rules
 * - Aura dispelling mechanics
 * - Aura periodic effects
 * - Aura duration management
 * - Aura visual effects
 *
 * Auras are persistent effects applied by spells that modify
 * unit stats, deal damage over time, or provide other benefits.
 *
 * @see SpellAura for the aura class
 * @see Spell for spell casting
 */

#include <cmath>
#include <vector>
#include "Platform/Define.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Pet.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/data/SpellMgr.h"
#include "entities/player/Player.h"
#include "entities/unit/Unit.h"
#include "spells/pipeline/Spell.h"
#include "spells/auras/SpellAuras.h"
#include "Utilities/Singleton.h"
#include "Utilities/Util.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "data/records/Language.h"
#include "spells/handlers/AuraPeriodicHandlers.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "entities/unit/UnitCombat.h"

#define NULL_AURA_SLOT 0xFF

/**
 * @brief Applies special proc-trigger spell setup for specific aura spells.
 *
 * @param apply True to apply the proc aura; false to remove it.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleAuraProcTriggerSpell(bool apply, bool Real)
{
    if (!Real)
    {
        return;
    }

    Unit* target = GetTarget();

    AuraProcTriggerContext ctx(this, target, apply);
    if (SpellHandlerRegistry::Game().Dispatch<AuraProcTriggerSite>(GetId(), ctx).IsReturn())
    {
        return;
    }
}

/**
 * @brief Applies or removes the tracked-unit dynamic flag.
 *
 * @param apply True to mark the unit as tracked; false to clear it.
 * @param Real Unused.
 */
void Aura::HandleAuraModStalked(bool apply, bool /*Real*/)
{
    // used by spells: Hunter's Mark, Mind Vision, Syndicate Tracker (MURP) DND
    if (apply)
    {
        GetTarget()->SetFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_TRACK_UNIT);
    }
    else
    {
        GetTarget()->RemoveFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_TRACK_UNIT);
    }
}

/*********************************************************/
/***                   PERIODIC                        ***/
/*********************************************************/

void Aura::HandlePeriodicTriggerSpell(bool apply, bool /*Real*/)
{
    m_isPeriodic = apply;

    Unit* target = GetTarget();

    if (!apply)
    {
        AuraPeriodicTriggerContext ctx(this, target);
        if (SpellHandlerRegistry::Game().Dispatch<AuraPeriodicTriggerSite>(GetId(), ctx).IsReturn())
        {
            return;
        }
    }
}

/**
 * @brief Enables or disables periodic trigger handling with an explicit value.
 *
 * @param apply True to enable periodic processing; false to disable it.
 * @param Real Unused.
 */
void Aura::HandlePeriodicTriggerSpellWithValue(bool apply, bool /*Real*/)
{
    m_isPeriodic = apply;
}

/**
 * @brief Enables or disables periodic energize processing.
 *
 * @param apply True to enable periodic processing; false to disable it.
 * @param Real Unused.
 */
void Aura::HandlePeriodicEnergize(bool apply, bool Real)
{
    if (!Real)
    {
        return;
    }

    Unit* target = GetTarget();

    // For prevent double apply bonuses
    bool loading = target->IsLoading();

    if (apply && !loading)
    {
        AuraPeriodicEnergizeContext ctx(this, target);
        if (SpellHandlerRegistry::Game().Dispatch<AuraPeriodicEnergizeSite>(GetId(), ctx).IsReturn())
        {
            return;
        }
    }

    m_isPeriodic = apply;
}

/**
 * @brief Enables or disables periodic power burn processing.
 *
 * @param apply True to enable periodic processing; false to disable it.
 * @param Real Unused.
 */
void Aura::HandleAuraPowerBurn(bool apply, bool /*Real*/)
{
    m_isPeriodic = apply;
}

void Aura::HandleAuraPeriodicDummy(bool apply, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    Unit* target = GetTarget();

    switch(GetSpellProto()->GetSpellFamilyName())
    {
        case SPELLFAMILY_ROGUE:
        {
            AuraPeriodicDummyRogueContext ctx(this, target, apply);
            if (SpellHandlerRegistry::Game().Dispatch<AuraPeriodicDummyRogueSite>(GetSpellProto()->ID, ctx).IsReturn())
            {
                return;
            }
            break;
        }
        default:
            break;
    }

    m_isPeriodic = apply;
}

/**
 * @brief Enables periodic healing and precalculates healing bonuses when applied.
 *
 * @param apply True to enable periodic healing; false to disable it.
 * @param Real Unused.
 */
void Aura::HandlePeriodicHeal(bool apply, bool /*Real*/)
{
    m_isPeriodic = apply;

    Unit* target = GetTarget();

    // For prevent double apply bonuses
    bool loading = target->IsLoading();

    // Custom damage calculation after
    if (apply)
    {
        if (loading)
        {
            return;
        }

        Unit* caster = GetCaster();
        if (!caster)
        {
            return;
        }

        // Gift of the Naaru (have diff spellfamilies)
        if (GetSpellProto()->SpellIconID == 329 && GetSpellProto()->SpellVisualID[0] == 7625)
        {
            int32 ap = int32(0.22f * caster->GetTotalAttackPowerValue(BASE_ATTACK));
            int32 holy = caster->Combat().SpellBaseDamageBonusDone(GetSpellSchoolMask(GetSpellProto()));
            if (holy < 0)
            {
                holy = 0;
            }
            holy = int32(holy * 377 / 1000);
            m_modifier.m_amount += ap > holy ? ap : holy;
        }
        // Lifeblood
        else if (GetSpellProto()->SpellIconID == 3088 && GetSpellProto()->SpellVisualID[0] == 8145)
        {
            int32 healthBonus = int32(0.0032f * caster->GetMaxHealth());
            m_modifier.m_amount += healthBonus;
        }

        m_modifier.m_amount = caster->Combat().SpellHealingBonusDone(target, GetSpellProto(), m_modifier.m_amount, DOT, GetStackAmount());

        // Rejuvenation
        if (GetSpellProto()->IsFitToFamily(SPELLFAMILY_DRUID, UI64LIT(0x0000000000000010)))
            if (caster->Auras().HasAura(64760))                     // Item - Druid T8 Restoration 4P Bonus
            {
                caster->CastCustomSpell(target, 64801, &m_modifier.m_amount, NULL, NULL, true, NULL);
            }
    }
}

void Aura::HandleDamagePercentTaken(bool apply, bool /*Real*/)
{
    m_isPeriodic = apply;
}

/**
 * @brief Enables periodic damage and precalculates damage bonuses when applied.
 *
 * @param apply True to enable periodic damage; false to disable it.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandlePeriodicDamage(bool apply, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    m_isPeriodic = apply;

    Unit* target = GetTarget();
    SpellEntry const* spellProto = GetSpellProto();
    SpellClassOptionsEntry const* classOptions = spellProto->GetSpellClassOptions();

    // For prevent double apply bonuses
    bool loading = target->IsLoading();

    // Custom damage calculation after
    if (apply)
    {
        if (loading)
        {
            return;
        }

        Unit* caster = GetCaster();
        if (!caster)
        {
            return;
        }

        if (!classOptions)
        {
            return;
        }

        switch (classOptions->SpellClassSet)
        {
            case SPELLFAMILY_DRUID:
            {
                // Rip
                if (classOptions->SpellClassMask & UI64LIT(0x000000000000800000))
                {
                    Player* casterPlayer = caster->ToPlayer();
                    if (!casterPlayer)
                    {
                        break;
                    }

                    // 0.01*$AP*cp
                    uint8 cp = casterPlayer->GetComboPoints();

                    // Idol of Feral Shadows. Cant be handled as SpellMod in SpellAura:Dummy due its dependency from CPs
                    UnitAuras::AuraList const& dummyAuras = caster->Auras().GetAurasByType(SPELL_AURA_DUMMY);
                    for (UnitAuras::AuraList::const_iterator itr = dummyAuras.begin(); itr != dummyAuras.end(); ++itr)
                    {
                        if ((*itr)->GetId() == 34241)
                        {
                            m_modifier.m_amount += cp * (*itr)->GetModifier()->m_amount;
                            break;
                        }
                    }
                    m_modifier.m_amount += int32(caster->GetTotalAttackPowerValue(BASE_ATTACK) * cp / 100);
                }
                break;
            }
            case SPELLFAMILY_ROGUE:
            {
                // Rupture
                if (classOptions->SpellClassMask & UI64LIT(0x000000000000100000))
                {
                    Player* casterPlayer = caster->ToPlayer();
                    if (!casterPlayer)
                    {
                        break;
                    }
                    // 1 point : ${($m1+$b1*1+0.015*$AP)*4} damage over 8 secs
                    // 2 points: ${($m1+$b1*2+0.024*$AP)*5} damage over 10 secs
                    // 3 points: ${($m1+$b1*3+0.03*$AP)*6} damage over 12 secs
                    // 4 points: ${($m1+$b1*4+0.03428571*$AP)*7} damage over 14 secs
                    // 5 points: ${($m1+$b1*5+0.0375*$AP)*8} damage over 16 secs
                    float AP_per_combo[6] = {0.0f, 0.015f, 0.024f, 0.03f, 0.03428571f, 0.0375f};
                    uint8 cp = casterPlayer->GetComboPoints();
                    if (cp > 5) cp = 5;
                    {
                        m_modifier.m_amount += int32(caster->GetTotalAttackPowerValue(BASE_ATTACK) * AP_per_combo[cp]);
                    }
                }
                break;
            }
            default:
                break;
        }

        if (m_modifier.m_auraname == SPELL_AURA_PERIODIC_DAMAGE)
        {
            // the amount a re-application carries is the one before this step, so the new aura's step is its only one
            m_tickAmountBeforeDone = m_modifier.m_amount;

            // SpellDamageBonusDone for magic spells
            uint32 dmgClass = spellProto->GetDmgClass();
            if (dmgClass == SPELL_DAMAGE_CLASS_NONE || dmgClass == SPELL_DAMAGE_CLASS_MAGIC)
            {
                m_modifier.m_amount = caster->Combat().SpellDamageBonusDone(target, GetSpellProto(), m_modifier.m_amount, DOT, GetStackAmount());
            }
            // MeleeDamagebonusDone for weapon based spells
            else
            {
                WeaponAttackType attackType = GetWeaponAttackType(GetSpellProto());
                m_modifier.m_amount = caster->Combat().MeleeDamageBonusDone(target, m_modifier.m_amount, attackType, GetSpellProto(), DOT, GetStackAmount());
            }
        }
    }
    // remove time effects
    else
    {
        // Parasitic Shadowfiend - handle summoning of two Shadowfiends on DoT expire
        if (spellProto->ID == 41917)
        {
            target->CastSpell(target, 41915, true);
        }
    }
}

/**
 * @brief Enables or disables periodic percentage-based damage processing.
 *
 * @param apply True to enable periodic processing; false to disable it.
 * @param Real Unused.
 */
void Aura::HandlePeriodicDamagePCT(bool apply, bool /*Real*/)
{
    m_isPeriodic = apply;
}

/**
 * @brief Enables periodic health leech and precalculates spell bonuses when applied.
 *
 * @param apply True to enable periodic leeching; false to disable it.
 * @param Real Unused.
 */
void Aura::HandlePeriodicLeech(bool apply, bool /*Real*/)
{
    m_isPeriodic = apply;

    // For prevent double apply bonuses
    bool loading = GetTarget()->IsLoading();

    // Custom damage calculation after
    if (apply)
    {
        if (loading)
        {
            return;
        }

        Unit* caster = GetCaster();
        if (!caster)
        {
            return;
        }

        m_modifier.m_amount = caster->Combat().SpellDamageBonusDone(GetTarget(), GetSpellProto(), m_modifier.m_amount, DOT, GetStackAmount());
    }
}

/**
 * @brief Enables or disables periodic mana leech processing.
 *
 * @param apply True to enable periodic processing; false to disable it.
 * @param Real Unused.
 */
void Aura::HandlePeriodicManaLeech(bool apply, bool /*Real*/)
{
    m_isPeriodic = apply;
}

/**
 * @brief Enables periodic health funnel processing and precalculates bonuses when applied.
 *
 * @param apply True to enable periodic processing; false to disable it.
 * @param Real Unused.
 */
void Aura::HandlePeriodicHealthFunnel(bool apply, bool /*Real*/)
{
    m_isPeriodic = apply;

    // For prevent double apply bonuses
    bool loading = GetTarget()->IsLoading();

    // Custom damage calculation after
    if (apply)
    {
        if (loading)
        {
            return;
        }

        Unit* caster = GetCaster();
        if (!caster)
        {
            return;
        }

        m_modifier.m_amount = caster->Combat().SpellDamageBonusDone(GetTarget(), GetSpellProto(), m_modifier.m_amount, DOT, GetStackAmount());
    }
}

/*********************************************************/
/***                  MODIFY STATS                     ***/
/*********************************************************/

/********************************/
/***        RESISTANCE        ***/
/********************************/

/**
 * @brief Applies or removes an exclusive resistance (aura 143) amount: of every aura-143 effect on a school the unit
 * carries the highest amount only, so a racial resistance, Mark of the Wild and Shadow Protection never add up.
 *
 * For each school of the mask the unit's base resistance, and a player's buff field, change by the difference the
 * effect makes to the highest amount among the unit's effects of that school (Spells::ExclusiveChange): all of its
 * amount while it is the highest, the part by which it passes the next one, nothing under a higher one; and the other
 * way on removal, so that the next highest comes back as the highest leaves. The effect itself is skipped in the
 * unit's list, which holds it while it is applied and drops it before it is removed. A negative amount carries in full.
 *
 * @param apply True to apply the amount; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleAuraModResistanceExclusive(bool apply, bool /*Real*/)
{
    Unit* const target = GetTarget();
    UnitAuras::AuraList const& exclusive = target->Auras().GetAurasByType(SPELL_AURA_MOD_RESISTANCE_EXCLUSIVE);
    for (int8 x = SPELL_SCHOOL_NORMAL; x < MAX_SPELL_SCHOOL; ++x)
    {
        if (!(m_modifier.m_miscvalue & int32(1 << x)))
        {
            continue;
        }

        // the amounts the unit's other effects of this school hold
        std::vector<int32> others;
        for (UnitAuras::AuraList::const_iterator itr = exclusive.begin(); itr != exclusive.end(); ++itr)
        {
            if (*itr != this && ((*itr)->GetModifier()->m_miscvalue & int32(1 << x)))
            {
                others.push_back((*itr)->GetModifier()->m_amount);
            }
        }

        int32 const change = Spells::ExclusiveChange(others.data(), others.size(), m_modifier.m_amount, apply);
        if (!change)
        {
            continue;
        }
        target->HandleStatModifier(UnitMods(UNIT_MOD_RESISTANCE_START + x), BASE_VALUE, float(change), true);
        if (target->GetTypeId() == TYPEID_PLAYER)
        {
            target->ApplyResistanceBuffModsMod(SpellSchools(x), m_positive, float(change), true);
        }
    }
}

/**
 * @brief Applies or removes flat resistance modifiers.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleAuraModResistance(bool apply, bool /*Real*/)
{
    for (int8 x = SPELL_SCHOOL_NORMAL; x < MAX_SPELL_SCHOOL; ++x)
    {
        if (m_modifier.m_miscvalue & int32(1 << x))
        {
            GetTarget()->HandleStatModifier(UnitMods(UNIT_MOD_RESISTANCE_START + x), TOTAL_VALUE, float(m_modifier.m_amount), apply);
            if (GetTarget()->GetTypeId() == TYPEID_PLAYER || GetTarget()->IsPet())
            {
                GetTarget()->ApplyResistanceBuffModsMod(SpellSchools(x), m_positive, float(m_modifier.m_amount), apply);
            }
        }
    }
}

/**
 * @brief Applies or removes percentage modifiers to base resistances.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleAuraModBaseResistancePCT(bool apply, bool /*Real*/)
{
    // only players have base stats
    if (GetTarget()->GetTypeId() != TYPEID_PLAYER)
    {
        // pets only have base armor
        if (GetTarget()->IsPet() && (m_modifier.m_miscvalue & SPELL_SCHOOL_MASK_NORMAL))
        {
            GetTarget()->HandleStatModifier(UNIT_MOD_ARMOR, BASE_PCT, float(m_modifier.m_amount), apply);
        }
    }
    else
    {
        for (int8 x = SPELL_SCHOOL_NORMAL; x < MAX_SPELL_SCHOOL; ++x)
        {
            if (m_modifier.m_miscvalue & int32(1 << x))
            {
                GetTarget()->HandleStatModifier(UnitMods(UNIT_MOD_RESISTANCE_START + x), BASE_PCT, float(m_modifier.m_amount), apply);
            }
        }
    }
}

/**
 * @brief Applies or removes percentage modifiers to total resistances.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleModResistancePercent(bool apply, bool /*Real*/)
{
    Unit* target = GetTarget();

    for (int8 i = SPELL_SCHOOL_NORMAL; i < MAX_SPELL_SCHOOL; ++i)
    {
        if (m_modifier.m_miscvalue & int32(1 << i))
        {
            target->HandleStatModifier(UnitMods(UNIT_MOD_RESISTANCE_START + i), TOTAL_PCT, float(m_modifier.m_amount), apply);
            if (target->GetTypeId() == TYPEID_PLAYER || target->IsPet())
            {
                target->ApplyResistanceBuffModsPercentMod(SpellSchools(i), true, float(m_modifier.m_amount), apply);
                target->ApplyResistanceBuffModsPercentMod(SpellSchools(i), false, float(m_modifier.m_amount), apply);
            }
        }
    }
}

/**
 * @brief Applies or removes flat modifiers to base resistances.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleModBaseResistance(bool apply, bool /*Real*/)
{
    // only players have base stats
    if (GetTarget()->GetTypeId() != TYPEID_PLAYER)
    {
        // only pets have base stats
        if (GetTarget()->IsPet() && (m_modifier.m_miscvalue & SPELL_SCHOOL_MASK_NORMAL))
        {
            GetTarget()->HandleStatModifier(UNIT_MOD_ARMOR, TOTAL_VALUE, float(m_modifier.m_amount), apply);
        }
    }
    else
    {
        for (int i = SPELL_SCHOOL_NORMAL; i < MAX_SPELL_SCHOOL; ++i)
            if (m_modifier.m_miscvalue & (1 << i))
            {
                GetTarget()->HandleStatModifier(UnitMods(UNIT_MOD_RESISTANCE_START + i), TOTAL_VALUE, float(m_modifier.m_amount), apply);
            }
    }
}

/********************************/
/***           STAT           ***/
/********************************/

void Aura::HandleAuraModStat(bool apply, bool /*Real*/)
{
    if (m_modifier.m_miscvalue < -2 || m_modifier.m_miscvalue > 4)
    {
        sLog.outError("WARNING: Spell %u effect %u have unsupported misc value (%i) for SPELL_AURA_MOD_STAT ", GetId(), GetEffIndex(), m_modifier.m_miscvalue);
        return;
    }

    for (int32 i = STAT_STRENGTH; i < MAX_STATS; ++i)
    {
        // -1 or -2 is all stats ( misc < -2 checked in function beginning )
        if (m_modifier.m_miscvalue < 0 || m_modifier.m_miscvalue == i)
        {
            // m_target->ApplyStatMod(Stats(i), m_modifier.m_amount,apply);
            GetTarget()->HandleStatModifier(UnitMods(UNIT_MOD_STAT_START + i), TOTAL_VALUE, float(m_modifier.m_amount), apply);
            if (GetTarget()->GetTypeId() == TYPEID_PLAYER || GetTarget()->IsPet())
            {
                GetTarget()->ApplyStatBuffMod(Stats(i), float(m_modifier.m_amount), apply);
            }
        }
    }
}

/**
 * @brief Applies or removes percentage modifiers to player base stats.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleModPercentStat(bool apply, bool /*Real*/)
{
    if (m_modifier.m_miscvalue < -1 || m_modifier.m_miscvalue > 4)
    {
        sLog.outError("WARNING: Misc Value for SPELL_AURA_MOD_PERCENT_STAT not valid");
        return;
    }

    // only players have base stats
    if (GetTarget()->GetTypeId() != TYPEID_PLAYER)
    {
        return;
    }

    for (int32 i = STAT_STRENGTH; i < MAX_STATS; ++i)
    {
        if (m_modifier.m_miscvalue == i || m_modifier.m_miscvalue == -1)
        {
            GetTarget()->HandleStatModifier(UnitMods(UNIT_MOD_STAT_START + i), BASE_PCT, float(m_modifier.m_amount), apply);
        }
    }
}

/**
 * @brief Refreshes player spell damage and healing data derived from stats.
 *
 * @param apply Unused.
 * @param Real Unused.
 */
void Aura::HandleModSpellDamagePercentFromStat(bool /*apply*/, bool /*Real*/)
{
    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    // Magic damage modifiers implemented in UnitCombat::SpellDamageBonusDone
    // This information for client side use only
    // Recalculate bonus
    targetPlayer->UpdateSpellDamageAndHealingBonus();
}

/**
 * @brief Refreshes player healing data derived from stats.
 *
 * @param apply Unused.
 * @param Real Unused.
 */
void Aura::HandleModSpellHealingPercentFromStat(bool /*apply*/, bool /*Real*/)
{
    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    // Recalculate bonus
    targetPlayer->UpdateSpellDamageAndHealingBonus();
}

void Aura::HandleAuraModDispelResist(bool apply, bool Real)
{
    if (!Real || !apply)
    {
        return;
    }

    if (GetId() == 33206)
    {
        GetTarget()->CastSpell(GetTarget(), 44416, true, NULL, this, GetCasterGuid());
    }
}

void Aura::HandleModSpellDamagePercentFromAttackPower(bool /*apply*/, bool /*Real*/)
{
    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    // Magic damage modifiers implemented in UnitCombat::SpellDamageBonusDone
    // This information for client side use only
    // Recalculate bonus
    targetPlayer->UpdateSpellDamageAndHealingBonus();
}

void Aura::HandleModSpellHealingPercentFromAttackPower(bool /*apply*/, bool /*Real*/)
{
    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    // Recalculate bonus
    targetPlayer->UpdateSpellDamageAndHealingBonus();
}

/**
 * @brief Refreshes player healing bonus data exposed to the client.
 *
 * @param apply Unused.
 * @param Real Unused.
 */
void Aura::HandleModHealingDone(bool /*apply*/, bool /*Real*/)
{
    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }
    // implemented in UnitCombat::SpellHealingBonusDone
    // this information is for client side only
    targetPlayer->UpdateSpellDamageAndHealingBonus();
}

/**
 * @brief Applies or removes percentage modifiers to total stats and preserves health ratios when required.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleModTotalPercentStat(bool apply, bool /*Real*/)
{
    if (!m_modifier.m_amount)
    {
        return;
    }

    Unit* target = GetTarget();
    uint32 miscValueB = GetSpellEffect()->EffectMiscValue_1;

    // save current and max HP before applying aura
    uint32 curHPValue = target->GetHealth();
    uint32 maxHPValue = target->GetMaxHealth();

    for (int32 i = STAT_STRENGTH; i < MAX_STATS; ++i)
    {
        if ((miscValueB & (1 << i)) || miscValueB == 0)
        {
            target->HandleStatModifier(UnitMods(UNIT_MOD_STAT_START + i), TOTAL_PCT, float(m_modifier.m_amount), apply);
            if (target->GetTypeId() == TYPEID_PLAYER || target->IsPet())
            {
                target->ApplyStatPercentBuffMod(Stats(i), float(m_modifier.m_amount), apply);
            }
        }
    }

    // recalculate current HP/MP after applying aura modifications (only for spells with 0x10 flag)
    if ((miscValueB & (1 << STAT_STAMINA)) && maxHPValue > 0 && GetSpellProto()->HasAttribute(SPELL_ATTR_ABILITY))
    {
        uint32 newHPValue = uint32(float(target->GetMaxHealth()) / maxHPValue * curHPValue);
        target->SetHealth(newHPValue);
    }
}

/**
 * @brief Refreshes armor-from-stat style resistance data for players.
 *
 * @param apply Unused.
 * @param Real Unused.
 */
void Aura::HandleAuraModResistenceOfStatPercent(bool /*apply*/, bool /*Real*/)
{
    if (GetTarget()->GetTypeId() != TYPEID_PLAYER)
    {
        return;
    }

    if (m_modifier.m_miscvalue != SPELL_SCHOOL_MASK_NORMAL)
    {
        // support required adding replace UpdateArmor by loop by UpdateResistence at intellect update
        // and include in UpdateResistence same code as in UpdateArmor for aura mod apply.
        sLog.outError("Aura SPELL_AURA_MOD_RESISTANCE_OF_STAT_PERCENT(182) need adding support for non-armor resistances!");
        return;
    }

    // Recalculate Armor
    GetTarget()->UpdateArmor();
}

/********************************/
/***      HEAL & ENERGIZE     ***/
/********************************/
void Aura::HandleAuraModTotalHealthPercentRegen(bool apply, bool /*Real*/)
{
    m_isPeriodic = apply;
}

/**
 * @brief Enables periodic total mana regeneration using a one-second tick when needed.
 *
 * @param apply True to enable the periodic effect; false to disable it.
 * @param Real Unused.
 */
void Aura::HandleAuraModTotalManaPercentRegen(bool apply, bool /*Real*/)
{
    if (m_modifier.periodictime == 0)
    {
        m_modifier.periodictime = 1000;
    }

    if (!GetSpellProto()->HasAttribute(SPELL_ATTR_EX5_START_PERIODIC_AT_APPLY))
    {
        m_periodicTimer = m_modifier.periodictime;
    }

    m_isPeriodic = apply;
}

void Aura::HandleModRegen(bool apply, bool /*Real*/)        // eating
{
    if (m_modifier.periodictime == 0)
    {
        m_modifier.periodictime = 5000;
    }

    if (!GetSpellProto()->HasAttribute(SPELL_ATTR_EX5_START_PERIODIC_AT_APPLY))
    {
        m_periodicTimer = 5000;
    }

    m_isPeriodic = apply;
}

void Aura::HandleModPowerRegen(bool apply, bool Real)       // drinking
{
    if (!Real)
    {
        return;
    }

    Powers pt = GetTarget()->GetPowerType();
    if (m_modifier.periodictime == 0)
    {
        // Anger Management (only spell use this aura for rage) pays every 2 s like the other regeneration
        // auras (the retail 4.3.4 sniff, build 15595: in-combat steps of +6.83 every 2 s)
        m_modifier.periodictime = 2000;
    }

    // the first tick comes after one period for rage, after 5 s for the others
    m_periodicTimer = (pt == POWER_RAGE) ? int32(m_modifier.periodictime) : 5000;

    Player* targetPlayer = GetTarget()->ToPlayer();
    if (targetPlayer && m_modifier.m_miscvalue == POWER_MANA)
    {
        targetPlayer->UpdateManaRegen();
    }

    m_isPeriodic = apply;
}

/**
 * @brief Refreshes player mana regeneration after percentage-based regen changes.
 *
 * @param apply Unused.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleModPowerRegenPCT(bool /*apply*/, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    // Update manaregen value
    if (m_modifier.m_miscvalue == POWER_MANA)
    {
        targetPlayer->UpdateManaRegen();
    }
}

void Aura::HandleModManaRegen(bool /*apply*/, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    // Note: an increase in regen does NOT cause threat.
    targetPlayer->UpdateManaRegen();
}

void Aura::HandleComprehendLanguage(bool apply, bool /*Real*/)
{
    if (apply)
    {
        GetTarget()->SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_COMPREHEND_LANG);
    }
    else
    {
        GetTarget()->RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_COMPREHEND_LANG);
    }
}

/**
 * @brief Applies or removes maximum health increases, including special temporary-health cases.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleAuraModIncreaseHealth(bool apply, bool Real)
{
    Unit* target = GetTarget();

    AuraIncreaseHealthContext ctx(this, target, apply, Real);
    if (SpellHandlerRegistry::Game().Dispatch<AuraIncreaseHealthSite>(GetId(), ctx).IsReturn())
    {
        return;
    }
}

void  Aura::HandleAuraModIncreaseMaxHealth(bool apply, bool /*Real*/)
{
    Unit* target = GetTarget();
    uint32 oldhealth = target->GetHealth();
    double healthPercentage = target->GetMaxHealth() ? (double)oldhealth / (double)target->GetMaxHealth() : 0.0;

    target->HandleStatModifier(UNIT_MOD_HEALTH, TOTAL_VALUE, float(m_modifier.m_amount), apply);

    // refresh percentage
    if (oldhealth > 0)
    {
        uint32 newhealth = uint32(ceil((double)target->GetMaxHealth() * healthPercentage));
        if (newhealth == 0)
        {
            newhealth = 1;
        }

        target->SetHealth(newhealth);
    }
}

/**
 * @brief Applies or removes a flat increase to the current power type's maximum value.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleAuraModIncreaseEnergy(bool apply, bool Real)
{
    Unit* target = GetTarget();
    Powers powerType = target->GetPowerType();
    if (int32(powerType) != m_modifier.m_miscvalue)
    {
        return;
    }

    UnitMods unitMod = UnitMods(UNIT_MOD_POWER_START + powerType);

    // Special case with temporary increase max/current power (percent)
    if (GetId() == 64904)                                   // Hymn of Hope
    {
        if (Real)
        {
            uint32 val = target->GetPower(powerType);
            target->HandleStatModifier(unitMod, TOTAL_PCT, float(m_modifier.m_amount), apply);
            target->SetPower(powerType, apply ? val * (100 + m_modifier.m_amount) / 100 : val * 100 / (100 + m_modifier.m_amount));
        }
        return;
    }

    // generic flat case
    target->HandleStatModifier(unitMod, TOTAL_VALUE, float(m_modifier.m_amount), apply);
}

/**
 * @brief Applies or removes a percentage increase to the current power type.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleAuraModIncreaseEnergyPercent(bool apply, bool /*Real*/)
{
    Powers powerType = GetTarget()->GetPowerType();
    if (int32(powerType) != m_modifier.m_miscvalue)
    {
        return;
    }

    UnitMods unitMod = UnitMods(UNIT_MOD_POWER_START + powerType);

    GetTarget()->HandleStatModifier(unitMod, TOTAL_PCT, float(m_modifier.m_amount), apply);
}

/**
 * @brief Applies or removes a percentage increase to maximum health.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleAuraModIncreaseHealthPercent(bool apply, bool /*Real*/)
{
    Unit* target = GetTarget();

    target->HandleStatModifier(UNIT_MOD_HEALTH, TOTAL_PCT, float(m_modifier.m_amount), apply);

    // spell special cases when current health set to max value
    if (IsHealthToMaxAura(GetId()))
    {
        target->SetHealth(target->GetMaxHealth());
    }
}

void Aura::HandleAuraIncreaseBaseHealthPercent(bool apply, bool /*Real*/)
{
    GetTarget()->HandleStatModifier(UNIT_MOD_HEALTH, BASE_PCT, float(m_modifier.m_amount), apply);
}

/********************************/
/***          FIGHT           ***/
/********************************/

void Aura::HandleAuraModParryPercent(bool /*apply*/, bool /*Real*/)
{
    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    targetPlayer->UpdateParryPercentage();
}

/**
 * @brief Refreshes player dodge percentage after aura changes.
 *
 * @param apply Unused.
 * @param Real Unused.
 */
void Aura::HandleAuraModDodgePercent(bool /*apply*/, bool /*Real*/)
{
    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    targetPlayer->UpdateDodgePercentage();
    // sLog.outError("BONUS DODGE CHANCE: + %f", float(m_modifier.m_amount));
}

/**
 * @brief Refreshes player block percentage after aura changes.
 *
 * @param apply Unused.
 * @param Real Unused.
 */
void Aura::HandleAuraModBlockChancePercent(bool /*apply*/, bool /*Real*/)
{
    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    targetPlayer->UpdateBlockPercentage();
    // sLog.outError("BONUS BLOCK CHANCE: + %f", float(m_modifier.m_amount));
}

/**
 * @brief Refreshes player mana regeneration rules after regen-interrupt changes.
 *
 * @param apply Unused.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleAuraModRegenInterrupt(bool /*apply*/, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    targetPlayer->UpdateManaRegen();
}

/**
 * @brief Applies or removes melee and ranged critical strike bonuses.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleAuraModCritPercent(bool apply, bool Real)
{
    Unit* target = GetTarget();

    Player* targetPlayer = target->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    // apply item specific bonuses for already equipped weapon
    if (Real)
    {
        for (int i = 0; i < MAX_ATTACK; ++i)
            if (Item* pItem = targetPlayer->GetWeaponForAttack(WeaponAttackType(i), true, false))
            {
                targetPlayer->_ApplyWeaponDependentAuraCritMod(pItem, WeaponAttackType(i), this, apply);
            }
    }

    // mods must be applied base at equipped weapon class and subclass comparison
    // with spell->EquippedItemClass and  EquippedItemSubClassMask and EquippedItemInventoryTypeMask
    // m_modifier.m_miscvalue comparison with item generated damage types

    if (GetSpellProto()->GetEquippedItemClass() == -1)
    {
        targetPlayer->HandleBaseModValue(CRIT_PERCENTAGE,         FLAT_MOD, float(m_modifier.m_amount), apply);
        targetPlayer->HandleBaseModValue(OFFHAND_CRIT_PERCENTAGE, FLAT_MOD, float(m_modifier.m_amount), apply);
        targetPlayer->HandleBaseModValue(RANGED_CRIT_PERCENTAGE,  FLAT_MOD, float(m_modifier.m_amount), apply);
    }
    else
    {
        // done in Player::_ApplyWeaponDependentAuraMods
    }
}

/**
 * @brief Applies or removes melee and ranged hit chance modifiers.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleModHitChance(bool apply, bool /*Real*/)
{
    Unit* target = GetTarget();

    if (Player* targetPlayer = target->ToPlayer())
    {
        targetPlayer->UpdateMeleeHitChances();
        targetPlayer->UpdateRangedHitChances();
    }
    else
    {
        target->Combat().m_modMeleeHitChance += apply ? m_modifier.m_amount : (-m_modifier.m_amount);
        target->Combat().m_modRangedHitChance += apply ? m_modifier.m_amount : (-m_modifier.m_amount);
    }
}

/**
 * @brief Applies or removes spell hit chance modifiers.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleModSpellHitChance(bool apply, bool /*Real*/)
{
    if (Player* targetPlayer = GetTarget()->ToPlayer())
    {
        targetPlayer->UpdateSpellHitChances();
    }
    else
    {
        GetTarget()->Combat().m_modSpellHitChance += apply ? m_modifier.m_amount : (-m_modifier.m_amount);
    }
}

/**
 * @brief Applies or removes spell critical strike chance bonuses.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleModSpellCritChance(bool apply, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    if (Player* targetPlayer = GetTarget()->ToPlayer())
    {
        targetPlayer->UpdateAllSpellCritChances();
    }
    else
    {
        GetTarget()->Combat().m_baseSpellCritChance += apply ? m_modifier.m_amount : (-m_modifier.m_amount);
    }
}

/**
 * @brief Refreshes per-school spell critical strike chance for players.
 *
 * @param apply Unused.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleModSpellCritChanceShool(bool /*apply*/, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    for (int school = SPELL_SCHOOL_NORMAL; school < MAX_SPELL_SCHOOL; ++school)
        if (m_modifier.m_miscvalue & (1 << school))
        {
            targetPlayer->UpdateSpellCritChance(school);
        }
}

/********************************/
/***         ATTACK SPEED     ***/
/********************************/

/**
 * @brief Whether another caster's holder of the aura's spell already stands for this speed change.
 *
 * Holders of one spell from different casters that stand side by side (two death knights' Frost Fever or Necrotic
 * Strike) change the unit's speeds once: the first applies the change and the last takes it back. When every aura is
 * taken off and put back without being added or removed (`real` false), the first holder of the spell does both.
 *
 * @param aura The aura being applied or removed.
 * @param real The handler's Real.
 * @return True when this aura must leave the speeds alone.
 */
static bool OtherCastersHolderCarries(Aura& aura, bool real)
{
    if (IsPassiveSpell(aura.GetSpellProto()))
    {
        return false;
    }
    UnitAuras::SpellAuraHolderBounds const bounds = aura.GetTarget()->Auras().GetSpellAuraHolderBounds(aura.GetId());
    for (UnitAuras::SpellAuraHolderMap::const_iterator itr = bounds.first; itr != bounds.second; ++itr)
    {
        if (itr->second == aura.GetHolder())
        {
            if (!real)
            {
                break;
            }
        }
        else if (itr->second->GetCasterGuid() != aura.GetCasterGuid() &&
                 itr->second->GetAuraByEffectIndex(aura.GetEffIndex()))
        {
            return true;
        }
    }
    return false;
}

/**
 * @brief Whether another holder on the aura's target already carries the raid's spell haste (Spells::IsRaidSpellHaste).
 *
 * The first such holder moves the target's cast time and the last one to leave moves it back; all of them hold 5.
 * While all auras are taken off and put back without being added or removed (`real` false), the first one held does both.
 */
static bool OtherHolderCarriesRaidSpellHaste(Aura& aura, bool real)
{
    UnitAuras::AuraList const& auras = aura.GetTarget()->Auras().GetAurasByType(SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK);
    for (Aura const* other : auras)
    {
        if (other->GetHolder() == aura.GetHolder())
        {
            if (!real)
            {
                return false;
            }
        }
        else if (Spells::IsRaidSpellHaste(other->GetId()))
        {
            return true;
        }
    }
    return false;
}

void Aura::HandleModCastingSpeed(bool apply, bool Real)
{
    // Moonkin Aura, Mind Quickening and Wrath of Air are one haste for a raid, whoever gives them
    if (Spells::IsRaidSpellHaste(GetId()) && OtherHolderCarriesRaidSpellHaste(*this, Real))
    {
        return;
    }
    // several knights' Necrotic Strikes slow their target's casts once
    if (GetId() == 73975 && OtherCastersHolderCarries(*this, Real))
    {
        return;
    }
    GetTarget()->ApplyCastTimePercentMod(float(m_modifier.m_amount), apply);
}

void Aura::HandleModMeleeRangedSpeedPct(bool apply, bool Real)
{
    if (OtherCastersHolderCarries(*this, Real))
    {
        return;
    }
    Unit* target = GetTarget();
    target->ApplyAttackTimePercentMod(BASE_ATTACK, float(m_modifier.m_amount), apply);
    target->ApplyAttackTimePercentMod(OFF_ATTACK, float(m_modifier.m_amount), apply);
    target->ApplyAttackTimePercentMod(RANGED_ATTACK, float(m_modifier.m_amount), apply);
}

void Aura::HandleModCombatSpeedPct(bool apply, bool /*Real*/)
{
    Unit* target = GetTarget();
    target->ApplyCastTimePercentMod(float(m_modifier.m_amount), apply);
    target->ApplyAttackTimePercentMod(BASE_ATTACK, float(m_modifier.m_amount), apply);
    target->ApplyAttackTimePercentMod(OFF_ATTACK, float(m_modifier.m_amount), apply);
    target->ApplyAttackTimePercentMod(RANGED_ATTACK, float(m_modifier.m_amount), apply);
}

/**
 * @brief Applies or removes haste effects to main-hand attack speed.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleModAttackSpeed(bool apply, bool /*Real*/)
{
    GetTarget()->ApplyAttackTimePercentMod(BASE_ATTACK, float(m_modifier.m_amount), apply);
}

/**
 * @brief Applies or removes haste effects to both melee attack speeds.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleModMeleeSpeedPct(bool apply, bool /*Real*/)
{
    Unit* target = GetTarget();
    target->ApplyAttackTimePercentMod(BASE_ATTACK, float(m_modifier.m_amount), apply);
    target->ApplyAttackTimePercentMod(OFF_ATTACK, float(m_modifier.m_amount), apply);
}

/**
 * @brief Applies or removes haste effects to ranged attack speed.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleAuraModRangedHaste(bool apply, bool /*Real*/)
{
    GetTarget()->ApplyAttackTimePercentMod(RANGED_ATTACK, float(m_modifier.m_amount), apply);
}

/**
 * @brief Applies or removes ammo-based ranged haste when the equipped weapon uses ammunition.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleRangedAmmoHaste(bool apply, bool /*Real*/)
{
    if (GetTarget()->GetTypeId() != TYPEID_PLAYER)
    {
        return;
    }
    GetTarget()->ApplyAttackTimePercentMod(RANGED_ATTACK, float(m_modifier.m_amount), apply);
}

/********************************/
/***        ATTACK POWER      ***/
/********************************/

void Aura::HandleAuraModAttackPower(bool apply, bool /*Real*/)
{
    GetTarget()->HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, float(m_modifier.m_amount), apply);
}

/**
 * @brief Applies or removes flat ranged attack power bonuses.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleAuraModRangedAttackPower(bool apply, bool /*Real*/)
{
    if ((GetTarget()->getClassMask() & CLASSMASK_WAND_USERS) != 0)
    {
        return;
    }

    GetTarget()->HandleStatModifier(UNIT_MOD_ATTACK_POWER_RANGED, TOTAL_VALUE, float(m_modifier.m_amount), apply);
}

/**
 * @brief Applies or removes percentage modifiers to melee attack power.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleAuraModAttackPowerPercent(bool apply, bool /*Real*/)
{
    // UNIT_FIELD_ATTACK_POWER_MULTIPLIER = multiplier - 1
    GetTarget()->HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_PCT, float(m_modifier.m_amount), apply);
}

/**
 * @brief Applies or removes percentage modifiers to ranged attack power.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleAuraModRangedAttackPowerPercent(bool apply, bool /*Real*/)
{
    if ((GetTarget()->getClassMask() & CLASSMASK_WAND_USERS) != 0)
    {
        return;
    }

    // UNIT_FIELD_RANGED_ATTACK_POWER_MULTIPLIER = multiplier - 1
    GetTarget()->HandleStatModifier(UNIT_MOD_ATTACK_POWER_RANGED, TOTAL_PCT, float(m_modifier.m_amount), apply);
}

void Aura::HandleAuraModAttackPowerOfArmor(bool /*apply*/, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    // Recalculate bonus
    if (GetTarget()->GetTypeId() == TYPEID_PLAYER)
    {
        GetTarget()->UpdateAttackPowerAndDamage(false);
    }
}
/********************************/
/***        DAMAGE BONUS      ***/
/********************************/
void Aura::HandleModDamageDone(bool apply, bool Real)
{
    Unit* target = GetTarget();

    // apply item specific bonuses for already equipped weapon
    Player* targetPlayer = target->ToPlayer();
    if (Real && targetPlayer)
    {
        for (int i = 0; i < MAX_ATTACK; ++i)
            if (Item* pItem = targetPlayer->GetWeaponForAttack(WeaponAttackType(i), true, false))
            {
                targetPlayer->_ApplyWeaponDependentAuraDamageMod(pItem, WeaponAttackType(i), this, apply);
            }
    }

    // m_modifier.m_miscvalue is bitmask of spell schools
    // 1 ( 0-bit ) - normal school damage (SPELL_SCHOOL_MASK_NORMAL)
    // 126 - full bitmask all magic damages (SPELL_SCHOOL_MASK_MAGIC) including wands
    // 127 - full bitmask any damages
    //
    // mods must be applied base at equipped weapon class and subclass comparison
    // with spell->EquippedItemClass and  EquippedItemSubClassMask and EquippedItemInventoryTypeMask
    // m_modifier.m_miscvalue comparison with item generated damage types

    SpellEquippedItemsEntry const* equippedItems = GetSpellProto()->GetSpellEquippedItems();

    if ((m_modifier.m_miscvalue & SPELL_SCHOOL_MASK_NORMAL) != 0)
    {
        // apply generic physical damage bonuses including wand case
        if (!equippedItems || equippedItems->EquippedItemClass == -1 || target->GetTypeId() != TYPEID_PLAYER)
        {
            target->HandleStatModifier(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_VALUE, float(m_modifier.m_amount), apply);
            target->HandleStatModifier(UNIT_MOD_DAMAGE_OFFHAND, TOTAL_VALUE, float(m_modifier.m_amount), apply);
            target->HandleStatModifier(UNIT_MOD_DAMAGE_RANGED, TOTAL_VALUE, float(m_modifier.m_amount), apply);
        }
        else
        {
            // done in Player::_ApplyWeaponDependentAuraMods
        }

        if (target->GetTypeId() == TYPEID_PLAYER)
        {
            if (m_positive)
            {
                target->ApplyModUInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS, m_modifier.m_amount, apply);
            }
            else
            {
                target->ApplyModUInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_NEG, m_modifier.m_amount, apply);
            }
        }
    }

    // Skip non magic case for speedup
    if ((m_modifier.m_miscvalue & SPELL_SCHOOL_MASK_MAGIC) == 0)
    {
        return;
    }

    if ( equippedItems && (equippedItems->EquippedItemClass != -1 || equippedItems->EquippedItemInvTypes != 0) )
    {
        // wand magic case (skip generic to all item spell bonuses)
        // done in Player::_ApplyWeaponDependentAuraMods

        // Skip item specific requirements for not wand magic damage
        return;
    }

    // Magic damage modifiers implemented in UnitCombat::SpellDamageBonusDone
    // This information for client side use only
    if (target->GetTypeId() == TYPEID_PLAYER)
    {
        if (m_positive)
        {
            for (int i = SPELL_SCHOOL_HOLY; i < MAX_SPELL_SCHOOL; ++i)
            {
                if ((m_modifier.m_miscvalue & (1 << i)) != 0)
                {
                    target->ApplyModUInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS + i, m_modifier.m_amount, apply);
                }
            }
        }
        else
        {
            for (int i = SPELL_SCHOOL_HOLY; i < MAX_SPELL_SCHOOL; ++i)
            {
                if ((m_modifier.m_miscvalue & (1 << i)) != 0)
                {
                    target->ApplyModUInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_NEG + i, m_modifier.m_amount, apply);
                }
            }
        }
        Pet* pet = target->GetPet();
        if (pet)
        {
            pet->UpdateAttackPowerAndDamage();
        }
    }
}

/**
 * @brief Applies or removes percentage damage bonuses for physical and magical damage.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleModDamagePercentDone(bool apply, bool Real)
{
    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "AURA MOD DAMAGE type:%u negative:%u", m_modifier.m_miscvalue, m_positive ? 0 : 1);
    Unit* target = GetTarget();

    // a mastery's percent with its fraction; taking it off reads the value it was put on with (UpdateMasteryAuras)
    float const amount = ExactAmount();

    // apply item specific bonuses for already equipped weapon
    Player* targetPlayer = target->ToPlayer();
    if (Real && targetPlayer)
    {
        for (int i = 0; i < MAX_ATTACK; ++i)
            if (Item* pItem = targetPlayer->GetWeaponForAttack(WeaponAttackType(i), true, false))
            {
                targetPlayer->_ApplyWeaponDependentAuraDamageMod(pItem, WeaponAttackType(i), this, apply);
            }
    }

    // m_modifier.m_miscvalue is bitmask of spell schools
    // 1 ( 0-bit ) - normal school damage (SPELL_SCHOOL_MASK_NORMAL)
    // 126 - full bitmask all magic damages (SPELL_SCHOOL_MASK_MAGIC) including wand
    // 127 - full bitmask any damages
    //
    // mods must be applied base at equipped weapon class and subclass comparison
    // with spell->EquippedItemClass and  EquippedItemSubClassMask and EquippedItemInventoryTypeMask
    // m_modifier.m_miscvalue comparison with item generated damage types

    SpellEquippedItemsEntry const* equippedItems = GetSpellProto()->GetSpellEquippedItems();

    if ((m_modifier.m_miscvalue & SPELL_SCHOOL_MASK_NORMAL) != 0)
    {
        // apply generic physical damage bonuses including wand case
        if (!equippedItems || equippedItems->EquippedItemClass == -1 || target->GetTypeId() != TYPEID_PLAYER)
        {
            target->HandleStatModifier(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT, amount, apply);
            target->HandleStatModifier(UNIT_MOD_DAMAGE_OFFHAND, TOTAL_PCT, amount, apply);
            target->HandleStatModifier(UNIT_MOD_DAMAGE_RANGED, TOTAL_PCT, amount, apply);
        }
        else
        {
            // done in Player::_ApplyWeaponDependentAuraMods
        }
        // For show in client
        if (target->GetTypeId() == TYPEID_PLAYER)
        {
            target->ApplyModSignedFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT, amount / 100.0f, apply);
        }
    }

    // Skip non magic case for speedup
    if ((m_modifier.m_miscvalue & SPELL_SCHOOL_MASK_MAGIC) == 0)
    {
        return;
    }

    if ( equippedItems && (equippedItems->EquippedItemClass != -1 || equippedItems->EquippedItemInvTypes != 0) )
    {
        // wand magic case (skip generic to all item spell bonuses)
        // done in Player::_ApplyWeaponDependentAuraMods

        // Skip item specific requirements for not wand magic damage
        return;
    }

    // Magic damage percent modifiers implemented in UnitCombat::SpellDamageBonusDone
    // Send info to client
    if (target->GetTypeId() == TYPEID_PLAYER)
        for (int i = SPELL_SCHOOL_HOLY; i < MAX_SPELL_SCHOOL; ++i)
        {
            target->ApplyModSignedFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT + i, amount / 100.0f, apply);
        }
}

/**
 * @brief Applies or removes percentage damage bonuses to offhand attacks.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleModOffhandDamagePercent(bool apply, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "AURA MOD OFFHAND DAMAGE");

    GetTarget()->HandleStatModifier(UNIT_MOD_DAMAGE_OFFHAND, TOTAL_PCT, float(m_modifier.m_amount), apply);
}

/********************************/
/***        POWER COST        ***/
/********************************/

void Aura::HandleModPowerCostPCT(bool apply, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    float amount = m_modifier.m_amount / 100.0f;
    for (int i = 0; i < MAX_SPELL_SCHOOL; ++i)
        if (m_modifier.m_miscvalue & (1 << i))
        {
            GetTarget()->ApplyModSignedFloatValue(UNIT_FIELD_POWER_COST_MULTIPLIER + i, amount, apply);
        }
}

/**
 * @brief Applies or removes flat spell power cost modifiers by school.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleModPowerCost(bool apply, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    for (int i = 0; i < MAX_SPELL_SCHOOL; ++i)
        if (m_modifier.m_miscvalue & (1 << i))
        {
            GetTarget()->ApplyModInt32Value(UNIT_FIELD_POWER_COST_MODIFIER + i, m_modifier.m_amount, apply);
        }
}

void Aura::HandleNoReagentUseAura(bool /*Apply*/, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }
    Unit* target = GetTarget();
    if (target->GetTypeId() != TYPEID_PLAYER)
    {
        return;
    }

    ClassFamilyMask mask;
    UnitAuras::AuraList const& noReagent = target->Auras().GetAurasByType(SPELL_AURA_NO_REAGENT_USE);
    for (UnitAuras::AuraList::const_iterator i = noReagent.begin(); i !=  noReagent.end(); ++i)
    {
        mask |= (*i)->GetAuraSpellClassMask();
    }

    target->SetUInt64Value(PLAYER_NO_REAGENT_COST_1 + 0, mask.Flags);
    target->SetUInt32Value(PLAYER_NO_REAGENT_COST_1 + 2, mask.Flags2);
}
