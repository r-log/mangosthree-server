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
 * @file Spell.cpp
 * @brief Spell casting and effect implementation
 *
 * This file implements the Spell class which handles spell casting:
 * - Spell validation and casting requirements
 * - Spell effect execution (damage, healing, summon, etc.)
 * - Spell targeting and area effects
 * - Spell cooldowns and resource costs
 * - Spell interruption and pushback
 * - Spell aura application
 * - Spell hit/miss calculations
 *
 * Spells are the primary combat mechanic in WoW, encompassing
 * abilities, talents, and item effects.
 *
 * @see Spell for the spell class
 * @see SpellAura for spell auras
 * @see SpellMgr for spell management
 */

#include "spells/pipeline/Spell.h"
#include "spells/pipeline/TargetingRules.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/data/tables/HealTables.h"
#include "spells/data/tables/ProcTables.h"
#include "spells/auras/SpellAuras.h"
#include "Database/DatabaseEnv.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "spells/data/SpellMgr.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "entities/player/Player.h"
#include "entities/unit/Unit.h"
#include "entities/object/ObjectLookup.h"
#include "Utilities/Singleton.h"
#include "data/dbc/SharedDefines.h"
#include "Utilities/Util.h"
#include "data/dbc/DB2Stores.h"
#include "data/world/DisableMgr.h"
#include "maps/Map.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/PreHitHook.h"
#include "ai/PetAssist.h"
#include "spells/SpellScriptQueries.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "combat/HostileRefManager.h"
#include "combat/DamageInfo.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/DamageTakenHook.h"

#include <vector>
#include <algorithm>

namespace
{
    /**
     * @brief Holds the armor-ignoring auras (aura 345) of a hit's own holder at 0 for as long as it lives.
     *
     * A spell whose hit puts an armor-ignoring aura on the unit it damages (Colossus Smash) is reckoned against the
     * unit's full armor: the aura starts with the caster's next attack (UnitCombat::CalcArmorReducedDamage sums the
     * amounts of the attacker's holders on the victim). The amounts are written straight into the auras, which nothing
     * but that sum reads, so nothing is sent to a client; the destructor puts them back.
     */
    class OwnBlowArmorHold
    {
        public:
            /// Holds every aura of `holder` that ignores armor; a NULL holder holds nothing.
            explicit OwnBlowArmorHold(SpellAuraHolder* holder) : m_count(0)
            {
                for (int32 i = 0; holder && i < MAX_EFFECT_INDEX; ++i)
                {
                    Aura* aura = holder->GetAuraByEffectIndex(SpellEffectIndex(i));
                    if (aura && aura->GetModifier()->m_auraname == SPELL_AURA_MOD_IGNORE_ARMOR_PCT)
                    {
                        m_auras[m_count] = aura;
                        m_amounts[m_count] = aura->GetModifier()->m_amount;
                        aura->GetModifier()->m_amount = 0;
                        ++m_count;
                    }
                }
            }

            ~OwnBlowArmorHold()
            {
                for (int32 i = 0; i < m_count; ++i)
                {
                    m_auras[i]->GetModifier()->m_amount = m_amounts[i];
                }
            }

        private:
            OwnBlowArmorHold(OwnBlowArmorHold const&);
            OwnBlowArmorHold& operator=(OwnBlowArmorHold const&);

            Aura* m_auras[MAX_EFFECT_INDEX];
            int32 m_amounts[MAX_EFFECT_INDEX];
            int32 m_count;
    };

    /// Whether `unit` holds `holder` among its holders of `spellId`: the pointer is compared, never read.
    bool UnitHoldsHolder(Unit const* unit, uint32 spellId, SpellAuraHolder const* holder)
    {
        if (!unit || !holder)
        {
            return false;
        }
        UnitAuras::SpellAuraHolderConstBounds bounds = unit->Auras().GetSpellAuraHolderBounds(spellId);
        for (UnitAuras::SpellAuraHolderMap::const_iterator iter = bounds.first; iter != bounds.second; ++iter)
        {
            if (iter->second == holder)
            {
                return true;
            }
        }
        return false;
    }

    /// The holder of a stealth aura of `unit` that a hit of `hitId` leaves on (Spells::HitTakesStealth); NULL when the
    /// hit takes every one.
    SpellAuraHolder* StealthThatStays(Unit& unit, uint32 hitId)
    {
        for (Aura* aura : unit.Auras().GetAurasByType(SPELL_AURA_MOD_STEALTH))
        {
            if (!Spells::HitTakesStealth(aura->GetId(), hitId))
            {
                return aura->GetHolder();
            }
        }
        return NULL;
    }

    /// Takes off `unit` Invisibility's fade (66) and every aura of the general invisibility (type 0); the other types
    /// are what a quest or a place hides him by.
    void RemoveInvisibility(Unit& unit)
    {
        std::vector<uint32> hiding(1, 66);
        for (Aura const* aura : unit.Auras().GetAurasByType(SPELL_AURA_MOD_INVISIBILITY))
        {
            if (aura->GetModifier()->m_miscvalue == 0)
            {
                hiding.push_back(aura->GetId());
            }
        }
        for (uint32 spellId : hiding)
        {
            unit.Auras().RemoveAurasDueToSpell(spellId);
        }
    }
}

/// The share of this hit's damage that the area damage cap leaves (Spells::AreaDamageShare), for a player's cast
/// only. The enemies counted are every one a capped effect of the spell took, the missed ones too.
static float AreaCapShare(Unit const* caster, SpellEntry const& spell, Spell::TargetList const& targets, uint32 targetMask)
{
    if (!caster || caster->GetTypeId() != TYPEID_PLAYER)
    {
        return 1.0f;
    }
    uint32 const capped = Spells::CappedAreaDamageEffects(spell) & targetMask;
    if (!capped)
    {
        return 1.0f;
    }
    uint32 enemies = 0;
    for (Spell::TargetList::const_iterator itr = targets.begin(); itr != targets.end(); ++itr)
    {
        if (itr->effectMask & capped)
        {
            ++enemies;
        }
    }
    return Spells::AreaDamageShare(enemies);
}

/**
 * @brief Applies all pending spell effects to a unit target entry.
 *
 * @param target The target info entry.
 */
void Spell::DoAllEffectOnTarget(TargetInfo* target)
{
    Player* const casterPlayer = m_caster->ToPlayer();

    if (target->processed)                                  // Check target
    {
        return;
    }
    target->processed = true;                               // Target checked in apply effects procedure

    // only the holder this target takes is marked ready at the end; one left from an earlier target is not this hit's
    m_spellAuraHolder = NULL;

    // Get mask of effects for target
    uint32 mask = target->effectMask;

    Unit* unit = m_caster->GetObjectGuid() == target->targetGUID ? m_caster : ObjectLookup::GetUnit(*m_caster, target->targetGUID);
    if (!unit)
    {
        PassChainPlace(*target, false);                     // a target gone keeps its place in a chain
        return;
    }

    // Get original caster (if exist) and calculate damage/healing from him data
    Unit* real_caster = GetAffectiveCaster();
    // FIXME: in case wild GO heal/damage spells will be used target bonuses
    Unit* caster = real_caster ? real_caster : m_caster;

    SpellMissInfo missInfo = target->missCondition;
    // Need init unitTarget by default unit (can changed in code on reflect)
    // Or on missInfo!=SPELL_MISS_NONE unitTarget undefined (but need in trigger subsystem)
    unitTarget = unit;

    // Reset damage/healing counter
    ResetEffectDamageAndHeal();
    m_hitMultiplier = 1.0f;
    m_hitInterruptedCast = false;

    // Fill base trigger info
    uint32 procAttacker = m_procAttacker;
    uint32 procVictim   = m_procVictim;
    uint32 procEx       = PROC_EX_NONE;

    // drop proc flags in case target not affected negative effects in negative spell
    // for example caster bonus or animation,
    // except miss case where will assigned PROC_EX_* flags later
    if (((procAttacker | procVictim) & NEGATIVE_TRIGGER_MASK) &&
            !(target->effectMask & m_negativeEffectMask) && missInfo == SPELL_MISS_NONE)
    {
        procAttacker = PROC_FLAG_NONE;
        procVictim   = PROC_FLAG_NONE;
    }

    float speed = Spells::FlightSpeed(*m_spellInfo, m_triggeredBySpellInfo);
    if (speed > 0.0f)
    {
        // mark effects that were already handled in Spell::HandleDelayedSpellLaunch on spell launch as processed
        for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            if (IsEffectHandledOnDelayedSpellLaunch(m_spellInfo, SpellEffectIndex(i)))
            {
                mask &= ~(1 << i);
            }
        }

        // maybe used in effects that are handled on hit
        m_damage += target->damage;
    }

    // the unit the hit lands on, and whether it held this caster's holder of the spell before the hit: an
    // armor-ignoring aura the hit puts on does not reach the hit's own blow (reckoned below)
    Unit* const hitUnit = missInfo == SPELL_MISS_NONE ? unit
                        : (missInfo == SPELL_MISS_REFLECT && target->reflectResult == SPELL_MISS_NONE ? m_caster : NULL);
    bool const heldBefore = hitUnit && real_caster && hitUnit->Auras().GetSpellAuraHolder(m_spellInfo->ID, real_caster->GetObjectGuid());

    if (missInfo == SPELL_MISS_NONE)                        // In case spell hit target, do all effect on that target
    {
        // a unit that became immune while the spell flew: the procs are told Immune, not a hit
        if (DoSpellHitOnUnit(unit, mask))
        {
            missInfo = SPELL_MISS_IMMUNE;
        }
    }
    else if (missInfo == SPELL_MISS_REFLECT)                // In case spell reflect from target, do all effect on caster (if hit)
    {
        if (target->reflectResult == SPELL_MISS_NONE)       // If reflected spell hit caster -> do all effect on him
        {
            DoSpellHitOnUnit(m_caster, mask);
            unitTarget = m_caster;
        }
    }
    else if (missInfo == SPELL_MISS_MISS || missInfo == SPELL_MISS_RESIST)
    {
        if (real_caster && real_caster != unit)
        {
            // can cause back attack (if detected)
            if (Spells::ResistDrawsIntoCombat(*m_spellInfo) && !IsPositiveSpell(m_spellInfo->ID) &&
                    m_caster->IsVisibleForOrDetect(unit, unit, false))
            {
                if (!unit->IsInCombat() && unit->GetTypeId() != TYPEID_PLAYER && unit->AI())
                {
                    unit->AI()->AttackedBy(real_caster);
                }

                unit->Combat().AddThreat(real_caster);
                unit->Combat().SetInCombatWith(real_caster);
                real_caster->Combat().SetInCombatWith(unit);
            }
        }
    }

    // hit, missed, dodged, parried, resisted or immune: the next target of a chain takes the next place's share
    PassChainPlace(*target, false);

    // a hit whose interrupt effect stopped a spell its target was casting tells the procs so
    uint32 const interruptEx = m_hitInterruptedCast ? uint32(PROC_EX_INTERRUPT) : uint32(PROC_EX_NONE);

    // All calculated do it!
    // Do healing and triggers
    if (m_healing)
    {
        // a percent heal crits only where the heal tables say it does (Spells::PercentHealCrits)
        bool const percentHeal = IsSpellHaveEffect(m_spellInfo, SPELL_EFFECT_HEAL_PCT);
        bool crit = real_caster && (!percentHeal || Spells::PercentHealCrits(m_spellInfo->ID)) &&
                    real_caster->Combat().IsSpellCrit(unitTarget, m_spellInfo, m_spellSchoolMask,
                                                      percentHeal ? m_attackType : BASE_ATTACK, HEAL);
        uint32 addhealth = m_healing;
        uint32 beforeTaken = m_healingBeforeTaken > 0 ? uint32(m_healingBeforeTaken) : 0;
        if (crit)
        {
            procEx |= PROC_EX_CRITICAL_HIT;
            addhealth = caster->Combat().SpellCriticalHealingBonus(m_spellInfo, addhealth, NULL);
            beforeTaken = caster->Combat().SpellCriticalHealingBonus(m_spellInfo, beforeTaken, NULL);
        }
        else
        {
            procEx |= PROC_EX_NORMAL_HIT;
        }
        procEx |= interruptEx;

        // the heal's procs see the whole heal: before the healed unit's heal absorbs and before overheal
        uint32 const wholeHeal = addhealth;
        uint32 absorb = 0;
        unitTarget->Combat().CalculateHealAbsorb(addhealth, &absorb);
        addhealth -= absorb;

        // Do triggers for unit (reflect triggers passed on hit phase for correct drop charge)
        if (m_canTrigger && missInfo != SPELL_MISS_REFLECT)
        {
            caster->Auras().ProcDamageAndSpell(unitTarget, real_caster ? procAttacker : uint32(PROC_FLAG_NONE), procVictim, procEx, wholeHeal, m_attackType, m_spellInfo, 0, beforeTaken);
        }

        int32 gain = caster->Combat().DealHeal(unitTarget, addhealth, m_spellInfo, crit, absorb);

        // what the heal was worth after the absorbs and what the unit took of it: a heal an absorb ate is not overheal
        uint32 const taken = gain > 0 ? uint32(gain) : 0;
        // a reflected spell has no after-hit: it lands on its own caster, whom the scripts would take for the target
        if (missInfo != SPELL_MISS_REFLECT)
        {
            AfterHitContext afterHealCtx(*caster, *unitTarget, *m_spellInfo, addhealth, crit, absorb, 0, true,
                                         &m_scriptWord, taken < addhealth ? addhealth - taken : 0);
            SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(m_spellInfo->ID, afterHealCtx);
        }

        if (real_caster)
        {
            unitTarget->Combat().GetHostileRefManager().threatAssist(real_caster, float(gain) * 0.5f * sSpellMgr.GetSpellThreatMultiplier(m_spellInfo), m_spellInfo);
        }
    }
    // Do damage and triggers
    else if (m_damage)
    {
        // Fill base damage struct (unitTarget - is real spell target)
        SpellNonMeleeDamage damageInfo(caster, unitTarget, m_spellInfo->ID, m_spellSchoolMask);
        float takenInHit = 0.0f;
        float lowHealthInHit = 0.0f;

        if (speed > 0.0f)
        {
            damageInfo.damage = m_damage;
            damageInfo.HitInfo = target->HitInfo;
            takenInHit = target->damageTakenMultiplier;
            lowHealthInHit = target->lowHealthMultiplier;
        }
        // Add bonuses and fill damageInfo struct
        else
        {
            // the blow of a hit that has just put an armor-ignoring aura on its target (Colossus Smash) is reckoned
            // against the full armor: the aura stands for the caster's next attack. An aura the target held before the
            // hit stays in force.
            OwnBlowArmorHold ownBlow(!heldBefore && real_caster && UnitHoldsHolder(hitUnit, m_spellInfo->ID, m_spellAuraHolder)
                                         ? m_spellAuraHolder : NULL);
            caster->Combat().CalculateSpellDamage(&damageInfo, m_damage, m_spellInfo, m_attackType, &m_scriptWord);
            // a chain's jump, a script's share or the area cap cuts the whole hit, spell power share included
            float const share = m_hitMultiplier * AreaCapShare(real_caster, *m_spellInfo, m_UniqueTargetInfo, target->effectMask);
            if (share != 1.0f)
            {
                damageInfo.damage = uint32(damageInfo.damage * share);
            }
            takenInHit = Spells::DamageTakenMultiplier(*unitTarget, *caster, *m_spellInfo);
            lowHealthInHit = Spells::LowHealthDamageMultiplier(*caster, *unitTarget, *m_spellInfo);
        }

        unitTarget->Combat().CalculateAbsorbResistBlock(caster, &damageInfo, m_spellInfo);

        caster->Combat().DealDamageMods(damageInfo.target, damageInfo.damage, &damageInfo.absorb);

        // Send log damage message to client
        caster->Combat().SendSpellNonMeleeDamageLog(&damageInfo);

        procEx = createProcExtendMask(&damageInfo, missInfo) | interruptEx;
        procVictim |= PROC_FLAG_TAKEN_ANY_DAMAGE;

        // the hit is not yet off the health while its procs deal their own damage; a heal a proc of the target's holds
        // is cast after it
        Spells::AfterDamageCasts after(*unitTarget);
        {
            Spells::PendingHit pending(*unitTarget, damageInfo.damage);

            // Do triggers for unit (reflect triggers passed on hit phase for correct drop charge)
            if ((m_canTrigger || Spells::HitStartsTargetProcs(m_spellInfo->ID)) && missInfo != SPELL_MISS_REFLECT)
            {
                uint32 const attackerFlags = m_canTrigger && real_caster ? procAttacker : uint32(PROC_FLAG_NONE);
                caster->Auras().ProcDamageAndSpell(unitTarget, attackerFlags, procVictim,
                                           procEx, damageInfo.damage, m_attackType, m_spellInfo, damageInfo.absorb, 0, false,
                                           takenInHit);
            }

            // trigger weapon enchants for weapon based spells; exclude spells that stop attack, because may break CC
            if (casterPlayer && m_spellInfo->GetEquippedItemClass() == ITEM_CLASS_WEAPON &&
                !m_spellInfo->HasAttribute(SPELL_ATTR_STOP_ATTACK_TARGET))
            {
                casterPlayer->CastItemCombatSpell(unitTarget, m_attackType);
            }
        }

        caster->Combat().DealSpellDamage(&damageInfo, true);

        if (caster != unitTarget && (damageInfo.damage || damageInfo.absorb))
        {
            unitTarget->Combat().m_spellAttacker.Note(caster->GetObjectGuid());
        }

        if (missInfo != SPELL_MISS_REFLECT)
        {
            AfterHitContext afterDamageCtx(*caster, *unitTarget, *m_spellInfo, damageInfo.damage,
                                           (damageInfo.HitInfo & SPELL_HIT_TYPE_CRIT) != 0, damageInfo.absorb,
                                           damageInfo.resist, false, &m_scriptWord);
            afterDamageCtx.takenInHit = takenInHit;
            afterDamageCtx.lowHealthInHit = lowHealthInHit;
            SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(m_spellInfo->ID, afterDamageCtx);
        }
    }
    // Passive spell hits/misses or active spells only misses (only triggers if proc flags set)
    else if (procAttacker || procVictim)
    {
        // Fill base damage struct (unitTarget - is real spell target)
        SpellNonMeleeDamage damageInfo(caster, unitTarget, m_spellInfo->ID, m_spellSchoolMask);
        procEx = createProcExtendMask(&damageInfo, missInfo) | interruptEx;
        // Do triggers for unit (reflect triggers passed on hit phase for correct drop charge)
        if (m_canTrigger && missInfo != SPELL_MISS_REFLECT)
        {
            caster->Auras().ProcDamageAndSpell(unit, real_caster ? procAttacker : uint32(PROC_FLAG_NONE), procVictim, procEx, 0, m_attackType, m_spellInfo);
        }
    }

    // Call scripted function for AI if this spell is casted upon a creature
    if (unit->GetTypeId() == TYPEID_UNIT)
    {
        // cast at creature (or GO) quest objectives update at successful cast finished (+channel finished)
        // ignore pets or autorepeat/melee casts for speed (not exist quest for spells (hm... )
        if (real_caster && !unit->IsPet() && !IsAutoRepeat() && !IsNextMeleeSwingSpell() && !IsChannelActive())
        {
            if (Player* p = real_caster->GetCharmerOrOwnerPlayerOrPlayerItself())
            {
                p->RewardPlayerAndGroupAtCast(unit, m_spellInfo->ID);
            }
        }

        if (unit->AI())
        {
            unit->AI()->SpellHit(m_caster, m_spellInfo);
        }
    }

    // Call scripted function for AI if this spell is casted by a creature
    if (m_caster->GetTypeId() == TYPEID_UNIT && m_caster->AI())
    {
        m_caster->AI()->SpellHitTarget(unit, m_spellInfo);
    }
    if (real_caster && real_caster != m_caster && real_caster->GetTypeId() == TYPEID_UNIT && real_caster->AI())
    {
        real_caster->AI()->SpellHitTarget(unit, m_spellInfo);
    }

    // the hit's own damage or a hook may have taken the holder off again (a killing blow deletes it at once), so it is
    // marked only while the unit that took it still holds it
    if (m_spellAuraHolder)
    {
        Unit* const holderUnit = missInfo == SPELL_MISS_REFLECT ? m_caster : unit;
        UnitAuras::SpellAuraHolderBounds bounds = holderUnit->Auras().GetSpellAuraHolderBounds(m_spellInfo->ID);
        for (UnitAuras::SpellAuraHolderMap::iterator iter = bounds.first; iter != bounds.second; ++iter)
        {
            if (iter->second == m_spellAuraHolder)
            {
                m_spellAuraHolder->SetState(SPELLAURAHOLDER_STATE_READY);
                break;
            }
        }
    }
}

/**
 * @brief Processes spell hit logic and aura application for a unit target.
 *
 * @param unit The unit that was hit.
 * @param effectMask The set of effects to process.
 * @return True when the unit had become immune to the spell while it flew, and nothing was done.
 */
bool Spell::DoSpellHitOnUnit(Unit* unit, uint32 effectMask)
{
    if (!unit)
    {
        return false;
    }

    Unit* realCaster = GetAffectiveCaster();

    // Recheck immune (only for delayed spells). A spell of damage alone has no effect left here, as its damage was
    // reckoned at launch, and the unit takes none of it either.
    float speed = Spells::FlightSpeed(*m_spellInfo, m_triggeredBySpellInfo);
    if (speed && (
                unit->Auras().IsImmunedToDamage(GetSpellSchoolMask(m_spellInfo)) ||
                unit->IsImmuneToSpell(m_spellInfo, unit == realCaster)))
    {
        if (realCaster)
        {
            realCaster->Combat().SendSpellMiss(unit, m_spellInfo->ID, SPELL_MISS_IMMUNE);
        }

        ResetEffectDamageAndHeal();
        return true;
    }

    if (!effectMask)
    {
        // A bolt of damage alone has its damage still to land, so it takes the two rechecks below too: a target turned
        // non-attackable while it flew, and one that is friendly again after a duel's end. Nothing else of the hit is
        // done for it here.
        if (speed > 0.0f && realCaster && realCaster != unit &&
                ((unit->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) &&
                  unit->GetCharmerOrOwnerGuid() != m_caster->GetObjectGuid()) ||
                 (realCaster->IsFriendlyTo(unit) && !IsPositiveSpell(m_spellInfo->ID))))
        {
            realCaster->Combat().SendSpellMiss(unit, m_spellInfo->ID, SPELL_MISS_EVADE);
            ResetEffectDamageAndHeal();
        }
        // and his Assist pet hears of it, as of a hit with an effect left (Auto Shot is damage alone), when the two see
        // each other
        else if (speed > 0.0f && m_damage > 0 && realCaster && realCaster != unit && unit->IsAlive() &&
                 Spells::DrawsIntoCombat(*m_spellInfo) && !IsPositiveSpell(m_spellInfo->ID) &&
                 unit->IsVisibleForOrDetect(m_caster, m_caster, false) &&
                 m_caster->IsVisibleForOrDetect(unit, unit, false))
        {
            Pets::NotifyOwnerAttacked(*realCaster, *unit);
        }
        return false;
    }

    if (Player* unitPlayer = unit->ToPlayer())
    {
        unitPlayer->GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_BE_SPELL_TARGET, m_spellInfo->ID);
        unitPlayer->GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_BE_SPELL_TARGET2, m_spellInfo->ID);
    }

    if (Player* realCasterPlayer = realCaster ? realCaster->ToPlayer() : NULL)
    {
        realCasterPlayer->GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_CAST_SPELL2, m_spellInfo->ID, 0, unit);
    }

    if (realCaster && realCaster != unit)
    {
        // Recheck  UNIT_FLAG_NON_ATTACKABLE for delayed spells
        if (speed > 0.0f &&
                unit->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) &&
                unit->GetCharmerOrOwnerGuid() != m_caster->GetObjectGuid())
        {
            realCaster->Combat().SendSpellMiss(unit, m_spellInfo->ID, SPELL_MISS_EVADE);
            ResetEffectDamageAndHeal();
            return false;
        }

        if (!realCaster->IsFriendlyTo(unit))
        {
            // for delayed spells ignore not visible explicit target
            if (speed > 0.0f && unit == m_targets.getUnitTarget() &&
                    !unit->IsVisibleForOrDetect(m_caster, m_caster, false))
            {
                realCaster->Combat().SendSpellMiss(unit, m_spellInfo->ID, SPELL_MISS_EVADE);
                ResetEffectDamageAndHeal();
                return false;
            }

            // a stealth that this hit does not take off stays through both removals below
            SpellAuraHolder* const stays = StealthThatStays(*unit, m_spellInfo->ID);

            // not break stealth by cast targeting
            if (!m_spellInfo->HasAttribute(SPELL_ATTR_EX_NOT_BREAK_STEALTH) && !Spells::IsUnnoticed(m_spellInfo->ID))
            {
                unit->Auras().RemoveSpellsCausingAura(SPELL_AURA_MOD_STEALTH, stays);
            }
            if (Spells::EndsInvisibility(m_spellInfo->ID) && unit->GetTypeId() == TYPEID_PLAYER)
            {
                RemoveInvisibility(*unit);
            }

            // can cause back attack (if detected), stealth removed at Spell::cast if spell break it
            if (Spells::DrawsIntoCombat(*m_spellInfo) && !IsPositiveSpell(m_spellInfo->ID) &&
                    m_caster->IsVisibleForOrDetect(unit, unit, false))
            {
                // use speedup check to avoid re-remove after above lines
                if (m_spellInfo->HasAttribute(SPELL_ATTR_EX_NOT_BREAK_STEALTH))
                {
                    unit->Auras().RemoveSpellsCausingAura(SPELL_AURA_MOD_STEALTH, stays);
                }

                // caster can be detected but have stealth aura
                m_caster->Auras().RemoveSpellsCausingAura(SPELL_AURA_MOD_STEALTH);

                if (!unit->IsStandState() && !unit->Blocked(Motion::ReasonStunned))
                {
                    unit->SetStandState(UNIT_STAND_STATE_STAND);
                }

                if (!unit->IsInCombat() && unit->GetTypeId() != TYPEID_PLAYER && unit->AI())
                {
                    unit->Combat().AttackedBy(realCaster);
                }

                unit->Combat().AddThreat(realCaster);
                unit->Combat().SetInCombatWith(realCaster);
                realCaster->Combat().SetInCombatWith(unit);
                if (Spells::CountsAsOwnerAttack(*m_spellInfo))
                {
                    Pets::NotifyOwnerAttacked(*realCaster, *unit);
                }

                if (Player* attackedPlayer = unit->GetCharmerOrOwnerPlayerOrPlayerItself())
                {
                    realCaster->SetContestedPvP(attackedPlayer);
                }
            }
        }
        else
        {
            // ignore negative spells (after duel end) for friendly targets: a delayed spell still on its way, and a
            // cast the duel's end has already cancelled (an off-hand or repeated strike ended it) but whose own hit
            // is still to come
            if ((speed > 0.0f || m_spellState == SPELL_STATE_FINISHED) && !IsPositiveSpell(m_spellInfo->ID))
            {
                realCaster->Combat().SendSpellMiss(unit, m_spellInfo->ID, SPELL_MISS_EVADE);
                ResetEffectDamageAndHeal();
                return false;
            }

            // assisting case, healing and resurrection
            if (unit->hasUnitState(UNIT_STAT_ATTACK_PLAYER))
            {
                realCaster->SetContestedPvP();
            }

            if (unit->IsInCombat() && Spells::DrawsIntoCombat(*m_spellInfo))
            {
                realCaster->Combat().SetInCombatState(unit->Combat().GetCombatTimer() > 0);
                unit->Combat().GetHostileRefManager().threatAssist(realCaster, 0.0f, m_spellInfo);
            }
        }
    }

    // Get Data Needed for Diminishing Returns, some effects may have multiple auras, so this must be done on spell hit,
    // not aura add
    m_diminishGroup = GetDiminishingReturnsGroupForSpell(m_spellInfo, m_triggeredByAuraSpell);
    m_diminishLevel = unit->Auras().GetDiminishing(m_diminishGroup);
    // Increase Diminishing on unit, current informations for actually casts will use values above
    if ((GetDiminishingReturnsGroupType(m_diminishGroup) == DRTYPE_PLAYER && unit->GetTypeId() == TYPEID_PLAYER) ||
        GetDiminishingReturnsGroupType(m_diminishGroup) == DRTYPE_ALL)
        {
            unit->Auras().IncrDiminishing(m_diminishGroup);
        }
    // A spell that also counts in the shared group takes the deeper of the two levels, and raises both
    DiminishingGroup const sharedGroup =
        GetSharedDiminishingGroup(m_spellInfo, m_diminishGroup, unit->GetTypeId() == TYPEID_PLAYER);
    if (sharedGroup != DIMINISHING_NONE)
    {
        m_diminishLevel = std::max(m_diminishLevel, unit->Auras().GetDiminishing(sharedGroup));
        unit->Auras().IncrDiminishing(sharedGroup);
    }

    // Apply additional spell effects to target
    CastPreCastSpells(unit);
    if (SpellHandlerRegistry::Game().Find<PreHitHook>(m_spellInfo->ID))
    {
        PreHitContext preHit(*m_caster, *unit, *m_spellInfo, m_CastItem, &effectMask,
                             m_triggeredBySpellInfo ? m_triggeredBySpellInfo->ID : 0, m_targets.getUnitTarget(),
                             &m_hitMultiplier);
        SpellHandlerRegistry::Game().Dispatch<PreHitHook>(m_spellInfo->ID, preHit);
    }

    if (IsSpellAppliesAura(m_spellInfo, effectMask))
    {
        m_spellAuraHolder = CreateSpellAuraHolder(m_spellInfo, unit, realCaster, m_CastItem, m_triggeredBySpellInfo);
        m_spellAuraHolder->setDiminishGroup(m_diminishGroup);
    }
    else
    {
        m_spellAuraHolder = NULL;
    }

    for (int effectNumber = 0; effectNumber < MAX_EFFECT_INDEX; ++effectNumber)
    {
        if (effectMask & (1 << effectNumber))
        {
            HandleEffects(unit, NULL, NULL, SpellEffectIndex(effectNumber), m_damageMultipliers[effectNumber]);
        }
    }

    // now apply all created auras
    if (m_spellAuraHolder)
    {
        // normally shouldn't happen
        if (!m_spellAuraHolder->IsEmptyHolder())
        {
            int32 duration = m_spellAuraHolder->GetAuraMaxDuration();
            int32 originalDuration = duration;

            if (duration > 0)
            {
                int32 limitduration = GetDiminishingReturnsLimitDuration(m_diminishGroup, m_spellInfo);
                // by whom the spell is cast, not the unit it is cast through: a unit made to cast on itself
                unit->Auras().ApplyDiminishingToDuration(m_diminishGroup, duration, realCaster ? realCaster : m_caster,
                                                         m_diminishLevel, limitduration, m_spellFlags & SPELL_FLAG_REFLECTED);

                // Fully diminished
                if (duration == 0)
                {
                    if (realCaster)
                    {
                        realCaster->Combat().SendSpellMiss(unit, m_spellInfo->ID, SPELL_MISS_IMMUNE);
                    }
                    delete m_spellAuraHolder;
                    m_spellAuraHolder = NULL;
                    return false;
                }
            }

            duration = unit->Auras().CalculateAuraDuration(m_spellInfo, effectMask, duration, m_caster, this);

            if (duration != originalDuration)
            {
                m_spellAuraHolder->SetAuraMaxDuration(duration);
                m_spellAuraHolder->SetAuraDuration(duration);
            }

            // a refused add has deleted the holder, merged it into the one the unit holds or queued it for deletion:
            // nothing is left to mark
            if (!unit->Auras().AddSpellAuraHolder(m_spellAuraHolder))
            {
                m_spellAuraHolder = NULL;
            }
        }
        else
        {
            delete m_spellAuraHolder;
            m_spellAuraHolder = NULL;
        }
    }
    return false;
}

/**
 * @brief Applies all pending spell effects to a game object target entry.
 *
 * @param target The game object target info entry.
 */
void Spell::DoAllEffectOnTarget(GOTargetInfo* target)
{
    if (target->processed)                                  // Check target
    {
        return;
    }
    target->processed = true;                               // Target checked in apply effects procedure

    uint32 effectMask = target->effectMask;
    if (!effectMask)
    {
        return;
    }

    GameObject* go = m_caster->GetMap()->GetGameObject(target->targetGUID);
    if (!go)
    {
        return;
    }

    for (int effectNumber = 0; effectNumber < MAX_EFFECT_INDEX; ++effectNumber)
    {
        if (effectMask & (1 << effectNumber))
        {
            HandleEffects(NULL, NULL, go, SpellEffectIndex(effectNumber));
        }
    }

    // cast at creature (or GO) quest objectives update at successful cast finished (+channel finished)
    // ignore autorepeat/melee casts for speed (not exist quest for spells (hm... )
    if (!IsAutoRepeat() && !IsNextMeleeSwingSpell() && !IsChannelActive())
    {
        if (Player* p = m_caster->GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            p->RewardPlayerAndGroupAtCast(go, m_spellInfo->ID);
        }
    }
}

/**
 * @brief Applies all pending spell effects to an item target entry.
 *
 * @param target The item target info entry.
 */
void Spell::DoAllEffectOnTarget(ItemTargetInfo* target)
{
    uint32 effectMask = target->effectMask;
    if (!target->item || !effectMask)
    {
        return;
    }

    for (int effectNumber = 0; effectNumber < MAX_EFFECT_INDEX; ++effectNumber)
        if (effectMask & (1 << effectNumber))
        {
            HandleEffects(NULL, target->item, NULL, SpellEffectIndex(effectNumber));
        }
}

/**
 * @brief Precomputes delayed launch damage data for a unit target.
 *
 * @param target The target info entry.
 */
void Spell::HandleDelayedSpellLaunch(TargetInfo* target)
{
    // Get mask of effects for target
    uint32 mask = target->effectMask;

    Unit* unit = m_caster->GetObjectGuid() == target->targetGUID ? m_caster : ObjectLookup::GetUnit(*m_caster, target->targetGUID);
    if (!unit)
    {
        PassChainPlace(*target, true);                      // a target gone keeps its place in a chain
        return;
    }

    // Get original caster (if exist) and calculate damage/healing from him data
    Unit* real_caster = GetAffectiveCaster();
    // FIXME: in case wild GO heal/damage spells will be used target bonuses
    Unit* caster = real_caster ? real_caster : m_caster;

    SpellMissInfo missInfo = target->missCondition;
    // Need init unitTarget by default unit (can changed in code on reflect)
    // Or on missInfo!=SPELL_MISS_NONE unitTarget undefined (but need in trigger subsystem)
    unitTarget = unit;

    // Reset damage/healing counter
    m_damage = 0;
    m_healing = 0; // healing maybe not needed at this point
    m_healingBeforeTaken = 0;
    m_hitMultiplier = 1.0f;

    // Fill base damage struct (unitTarget - is real spell target)
    SpellNonMeleeDamage damageInfo(caster, unitTarget, m_spellInfo->ID, m_spellSchoolMask);

    // keep damage amount for reflected spells
    if (missInfo == SPELL_MISS_NONE || (missInfo == SPELL_MISS_REFLECT && target->reflectResult == SPELL_MISS_NONE))
    {
        for (int32 effectNumber = 0; effectNumber < MAX_EFFECT_INDEX; ++effectNumber)
        {
            if (mask & (1 << effectNumber) && IsEffectHandledOnDelayedSpellLaunch(m_spellInfo, SpellEffectIndex(effectNumber)))
            {
                HandleEffects(unit, NULL, NULL, SpellEffectIndex(effectNumber), m_damageMultipliers[effectNumber]);
            }
        }

        if (m_damage > 0)
        {
            caster->Combat().CalculateSpellDamage(&damageInfo, m_damage, m_spellInfo, m_attackType, &m_scriptWord);
            // a chain's jump or the area cap cuts the whole hit, spell power share included
            float const share = m_hitMultiplier * AreaCapShare(real_caster, *m_spellInfo, m_UniqueTargetInfo, target->effectMask);
            if (share != 1.0f)
            {
                damageInfo.damage = uint32(damageInfo.damage * share);
            }
            target->damageTakenMultiplier = Spells::DamageTakenMultiplier(*unit, *caster, *m_spellInfo);
            target->lowHealthMultiplier = Spells::LowHealthDamageMultiplier(*caster, *unit, *m_spellInfo);
        }
    }

    target->damage = damageInfo.damage;
    target->HitInfo = damageInfo.HitInfo;
    PassChainPlace(*target, true);
}

/**
 * @brief Moves the chain effects' multipliers past one target of the list.
 *
 * A chain's cut goes by the target's place in line, not by who was hit: every target an effect selected moves that
 * effect's multiplier once, whether the spell landed on it or it missed, dodged, parried, resisted, reflected or was
 * immune (a 2012 theorycraft model reckons it so). An effect of a bolt that is computed at its launch moves there, any
 * other at the target's hit.
 *
 * @param target The target whose place is passed.
 * @param atLaunch True from the launch of a bolt, false from the hit.
 */
void Spell::PassChainPlace(TargetInfo const& target, bool atLaunch)
{
    // the speed Spell::cast and the hit tell a bolt by
    float const speed = Spells::FlightSpeed(*m_spellInfo, m_triggeredBySpellInfo);
    Unit* const realCaster = GetAffectiveCaster();
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* spellEffect = m_spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (!spellEffect || !(m_applyMultiplierMask & target.selectedMask & (1 << i)) ||
            (speed > 0.0f && IsEffectHandledOnDelayedSpellLaunch(m_spellInfo, SpellEffectIndex(i))) != atLaunch)
        {
            continue;
        }
        float multiplier = spellEffect->EffectChainAmplitude;
        if (realCaster)
        {
            if (SpellModMgr* modOwner = realCaster->GetSpellMods())
            {
                modOwner->ApplySpellMod(m_spellInfo->ID, SPELLMOD_EFFECT_PAST_FIRST, multiplier);
            }
        }
        m_damageMultipliers[i] *= multiplier;
    }
}

/**
 * @brief Initializes per-effect damage multipliers and chain-target modifiers.
 */
void Spell::InitializeDamageMultipliers()
{
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* spellEffect = m_spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (!spellEffect)
        {
            continue;
        }
        if (spellEffect->Effect == 0)
        {
            continue;
        }

        uint32 EffectChainTarget = spellEffect->EffectChainTargets;
        if (Unit* realCaster = GetAffectiveCaster())
            if (SpellModMgr* modOwner = realCaster->GetSpellMods())
            {
                modOwner->ApplySpellMod(m_spellInfo->ID, SPELLMOD_JUMP_TARGETS, EffectChainTarget);
            }

        m_damageMultipliers[i] = 1.0f;
        if ((spellEffect->ImplicitTarget_0 == TARGET_CHAIN_DAMAGE || spellEffect->ImplicitTarget_0 == TARGET_CHAIN_HEAL) &&
            (EffectChainTarget > 1))
        {
            m_applyMultiplierMask |= (1 << i);
        }
    }
}
