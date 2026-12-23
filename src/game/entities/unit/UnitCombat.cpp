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

#include "Utilities/MathDefines.h"
#include "entities/Unit.h"
#include "combat/ForcedMeleeOutcome.h"
#include "combat/HitInheritance.h"
#include "combat/MagicResistance.h"
#include "combat/MeleeChances.h"
#include "combat/Rage.h"
#include "combat/WeaponDamage.h"
#include "Log/Log.h"
#include "combat/CombatNotices.h"
#include "ai/PetAssist.h"
#include "data/world/ObjectMgr.h"
#include "maps/GridMap.h"
#include "Utilities/ObjectGuid.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/DamageTables.h"
#include "data/world/QuestDef.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/Creature.h"
#include "entities/motion/MotionMaster.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/auras/SpellAuras.h"
#include "Formulas.h"
#include "Utilities/Util.h"
#include "maps/GridNotifiersImpl.h"
#include "movement/MoveSpline.h"
#include "Time/GameTime.h"
#include "maps/Map.h"
#include "entities/player/ClientCallbacks.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "HostileRefManager.h"
#include "DamageInfo.h"

#include <math.h>
#include <stdarg.h>

namespace
{
    /// A player's melee attack on a creature (not a pet): the skill-difference terms of the dodge and the parry roll,
    /// in hundredths of a percent, become what lifts the creature's base chances to Combat::CreatureAvoidanceAgainstPlayer's
    /// for the levels it stands above him. Any other pair keeps the terms it was given. The level difference is held to
    /// 0..3 (the plan's clamp), so a creature below the player's level now dodges and parries a flat 5.0%, where the old
    /// skill term gave 5.0% less 0.2% a level below him. A roll applies the term only to a creature that can avoid at
    /// all (Combat::AvoidanceRollChance).
    void AvoidanceAgainstPlayer(Unit const* attacker, Unit const* victim, int32& dodgeTerm, int32& parryTerm)
    {
        if (!Combat::AvoidanceFromLevelsApplies(attacker->GetTypeId() == TYPEID_PLAYER, victim->GetTypeId() == TYPEID_UNIT,
                                                victim->IsPet()))
        {
            return;
        }
        Combat::CreatureAvoidance const avoidance =
            Combat::CreatureAvoidanceAgainstPlayer(int32(victim->GetLevelForTarget(attacker)) - int32(attacker->getLevel()));
        dodgeTerm = Combat::CREATURE_BASE_AVOIDANCE - avoidance.dodge;
        parryTerm = Combat::CREATURE_BASE_AVOIDANCE - avoidance.parry;
    }
}

/**
 * @brief Performs one melee attack update against a victim.
 *
 * @param pVictim The attack victim.
 * @param attType The attack type to use.
 * @param extra True when this is an extra attack proc.
 */
void Unit::AttackerStateUpdate(Unit* pVictim, WeaponAttackType attType, bool extra)
{
    if (CannotReact() || HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED))
    {
        return;
    }

    if (!pVictim->IsAlive())
    {
        return;
    }

    if (IsNonMeleeSpellCasted(false))
    {
        return;
    }

    if (attType == RANGED_ATTACK)
    {
        return;                                              // ignore ranged case
    }

    uint32 extraAttacks = m_extraAttacks;

    // melee attack spell casted at main hand attack only
    if (attType == BASE_ATTACK && m_currentSpells[CURRENT_MELEE_SPELL])
    {
        m_currentSpells[CURRENT_MELEE_SPELL]->cast();

        // not recent extra attack only at any non extra attack (melee spell case)
        if (!extra && extraAttacks)
        {
            while (m_extraAttacks)
            {
                AttackerStateUpdate(pVictim, BASE_ATTACK, true);
                if (m_extraAttacks > 0)
                {
                    --m_extraAttacks;
                }
            }
        }
        return;
    }

    Auras().RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_MELEE_ATTACK);

    // attack can be redirected to another target
    pVictim = SelectMagnetTarget(pVictim);

    CalcDamageInfo damageInfo;
    CalculateMeleeDamage(pVictim, &damageInfo, attType);
    DealDamageMods(pVictim, damageInfo.damage, &damageInfo.absorb);
    // A white swing of a rage user pays its rage by the weapon's base speed (combat/Rage.h). The swing's packet shows
    // the rage on every swing of a rage user, 0 on a miss (retail 4.3.4 sniff, a missed swing carries the flag and 0)
    if (GetTypeId() == TYPEID_PLAYER && GetPowerType() == POWER_RAGE && (attType == BASE_ATTACK || attType == OFF_ATTACK))
    {
        damageInfo.HitInfo |= HITINFO_UNK22;
        if (uint32 const swingRage = Combat::SwingRage(damageInfo))
        {
            ModifyPower(POWER_RAGE, int32(swingRage));
        }
    }
    // Send log damage message to client
    SendAttackStateUpdate(&damageInfo);
    Auras().ProcDamageAndSpell(damageInfo.target, damageInfo.procAttacker, damageInfo.procVictim, damageInfo.procEx,
                       damageInfo.damage, damageInfo.attackType, NULL, damageInfo.absorb);
    if (damageInfo.hitOutCome != MELEE_HIT_EVADE && damageInfo.hitOutCome != MELEE_HIT_MISS &&
        damageInfo.hitOutCome != MELEE_HIT_DODGE && damageInfo.hitOutCome != MELEE_HIT_PARRY)
    {
        Pets::NotifyOwnerAttacked(*this, *damageInfo.target);
    }
    DealMeleeDamage(&damageInfo, true);

    if (GetTypeId() == TYPEID_PLAYER)
        DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "AttackerStateUpdate: (Player) %u attacked %u (TypeId: %u) for %u dmg, absorbed %u, blocked %u, resisted %u.",
                         GetGUIDLow(), pVictim->GetGUIDLow(), pVictim->GetTypeId(), damageInfo.damage, damageInfo.absorb, damageInfo.blocked_amount, damageInfo.resist);
    else
        DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "AttackerStateUpdate: (NPC)    %u attacked %u (TypeId: %u) for %u dmg, absorbed %u, blocked %u, resisted %u.",
                         GetGUIDLow(), pVictim->GetGUIDLow(), pVictim->GetTypeId(), damageInfo.damage, damageInfo.absorb, damageInfo.blocked_amount, damageInfo.resist);

    if (Unit* owner = GetOwner())
    {
        if (owner->GetTypeId() == TYPEID_UNIT)
        {
            owner->SetInCombatWith(pVictim);
            owner->AddThreat(pVictim);
            pVictim->SetInCombatWith(owner);
        }
    }
    for (GuidSet::const_iterator itr = m_guardianPets.begin(); itr != m_guardianPets.end(); ++itr)
    {
        if (Unit* pet = (Unit*)GetMap()->GetPet(*itr))
        {
            pet->SetInCombatWith(pVictim);
            pet->AddThreat(pVictim);
            pVictim->SetInCombatWith(pet);
        }
    }

    // if damage pVictim call AI reaction
    pVictim->AttackedBy(this);

    // extra attack only at any non extra attack (normal case)
    if (!extra && extraAttacks)
    {
        while (m_extraAttacks)
        {
            AttackerStateUpdate(pVictim, BASE_ATTACK, true);
            if (m_extraAttacks > 0)
            {
                --m_extraAttacks;
            }
        }
    }
}

/**
 * @brief Rolls a melee hit outcome using current combat chances.
 *
 * @param pVictim The victim being attacked.
 * @param attType The attack type to evaluate.
 * @return The resulting melee hit outcome.
 */
MeleeHitOutcome Unit::RollMeleeOutcomeAgainst(const Unit* pVictim, WeaponAttackType attType) const
{
    // This is only wrapper

    // Miss chance based on melee
    float miss_chance = MeleeMissChanceCalc(pVictim, attType);

    // Critical hit chance
    float crit_chance = GetUnitCriticalChance(attType, pVictim);

    // stunned target can not dodge and this is check in GetUnitDodgeChance() (returned 0 in this case)
    float dodge_chance = pVictim->GetUnitDodgeChance();
    float block_chance = pVictim->GetUnitBlockChance();
    float parry_chance = pVictim->GetUnitParryChance();

    // Useful if want to specify crit & miss chances for melee, else it could be removed
    DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "MELEE OUTCOME: miss %f crit %f dodge %f parry %f block %f", miss_chance, crit_chance, dodge_chance, parry_chance, block_chance);

    return RollMeleeOutcomeAgainst(pVictim, attType, int32(crit_chance * 100), int32(miss_chance * 100), int32(dodge_chance * 100), int32(parry_chance * 100), int32(block_chance * 100));
}

/**
 * @brief Rolls a melee hit outcome using explicit precomputed chances.
 *
 * @param pVictim The victim being attacked.
 * @param attType The attack type to evaluate.
 * @param crit_chance The critical chance in hundredths of a percent.
 * @param miss_chance The miss chance in hundredths of a percent.
 * @param dodge_chance The dodge chance in hundredths of a percent.
 * @param parry_chance The parry chance in hundredths of a percent.
 * @param block_chance The block chance in hundredths of a percent.
 * @return The resulting melee hit outcome.
 */
MeleeHitOutcome Unit::RollMeleeOutcomeAgainst(const Unit* pVictim, WeaponAttackType attType, int32 crit_chance, int32 miss_chance, int32 dodge_chance, int32 parry_chance, int32 block_chance) const
{
    if (pVictim->IsInEvadeMode())
    {
        return MELEE_HIT_EVADE;
    }

    // a fixture's forced outcome (null outside a harness run); the roll tells no chance (-1)
    Combat::ForcedOutcome forced = Combat::ForcedOutcome::Hit;
    if (Combat::TakeForcedOutcome(GetObjectGuid(), pVictim->GetObjectGuid(), Combat::ForcedRoll::WhiteSwing, forced,
                                  -1))
    {
        switch (forced)
        {
            case Combat::ForcedOutcome::Miss:
                return MELEE_HIT_MISS;
            case Combat::ForcedOutcome::Dodge:
                return MELEE_HIT_DODGE;
            case Combat::ForcedOutcome::Parry:
                return MELEE_HIT_PARRY;
            case Combat::ForcedOutcome::Block:
                return MELEE_HIT_BLOCK;
            case Combat::ForcedOutcome::Crit:
                return MELEE_HIT_CRIT;
            case Combat::ForcedOutcome::Hit:
            case Combat::ForcedOutcome::Resist:     // a magic roll's answer: a white swing reads it as a plain hit
                break;
        }
        return MELEE_HIT_NORMAL;
    }

    int32 attackerMaxSkillValueForLevel = GetMaxSkillValueForLevel(pVictim);
    int32 victimMaxSkillValueForLevel = pVictim->GetMaxSkillValueForLevel(this);

    // bonus from skills is 0.04%
    int32 skillBonus  = 4 * (attackerMaxSkillValueForLevel - victimMaxSkillValueForLevel);
    int32 sum = 0, tmp = 0;
    int32 roll = urand(0, 10000);

    // a player against a creature: the dodge and parry terms come from the creature's level above his, not from skill
    int32 dodgeSkillBonus = skillBonus;
    int32 parrySkillBonus = skillBonus;
    AvoidanceAgainstPlayer(this, pVictim, dodgeSkillBonus, parrySkillBonus);

    DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "RollMeleeOutcomeAgainst: skill bonus of %d for attacker", skillBonus);
    DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "RollMeleeOutcomeAgainst: rolled %d, miss %d, dodge %d, parry %d, block %d, crit %d",
                     roll, miss_chance, dodge_chance, parry_chance, block_chance, crit_chance);

    tmp = miss_chance;

    if (tmp > 0 && roll < (sum += tmp))
    {
        DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "RollMeleeOutcomeAgainst: MISS");
        return MELEE_HIT_MISS;
    }

    // always crit against a sitting target (except 0 crit chance)
    if (pVictim->GetTypeId() == TYPEID_PLAYER && crit_chance > 0 && !pVictim->IsStandState())
    {
        DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "RollMeleeOutcomeAgainst: CRIT (sitting victim)");
        return MELEE_HIT_CRIT;
    }

    bool from_behind = !pVictim->Where().HasInArc(this->Where(), M_PI_F);

    if (from_behind)
    {
        DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "RollMeleeOutcomeAgainst: attack came from behind.");
    }

    // Dodge chance

    // only players can't dodge if attacker is behind
    if (pVictim->GetTypeId() != TYPEID_PLAYER || !from_behind)
    {
        // The victim's own chance decides whether it can dodge at all; the level or skill term and the attacker's
        // expertise rating then come off together, so expertise cannot wipe out the term
        bool const canDodge = dodge_chance > 0;
        dodge_chance = Combat::AvoidanceRollChance(dodge_chance, dodgeSkillBonus, GetMeleeRollExpertiseReduction(attType));

        // Modify dodge chance by attacker SPELL_AURA_MOD_COMBAT_RESULT_CHANCE
        dodge_chance += Auras().GetTotalAuraModifierByMiscValue(SPELL_AURA_MOD_COMBAT_RESULT_CHANCE, VICTIMSTATE_DODGE) * 100;

        tmp = dodge_chance;
        if (canDodge                                        // check if unit _can_ dodge
                && (tmp > 0)
                && roll < (sum += tmp))
        {
            DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "RollMeleeOutcomeAgainst: DODGE <%d, %d)", sum - tmp, sum);
            return MELEE_HIT_DODGE;
        }
    }

    // parry chances
    // check if attack comes from behind, nobody can parry or block if attacker is behind if not have
    if (!from_behind || pVictim->Auras().HasAuraType(SPELL_AURA_MOD_PARRY_FROM_BEHIND_PERCENT))
    {
        if (parry_chance > 0 && pVictim->MayParry())
        {
            // the victim's own chance decided it can parry; the term and the attacker's expertise rating come off together
            parry_chance = Combat::AvoidanceRollChance(parry_chance, parrySkillBonus, GetMeleeRollExpertiseReduction(attType));

            // if (from_behind) -- only 100% currently and not 100% sure way value apply
            //    parry_chance = int32(parry_chance * (pVictim->GetTotalAuraMultiplier(SPELL_AURA_MOD_PARRY_FROM_BEHIND_PERCENT) - 1);

            if (parry_chance > 0 &&                         // check if unit _can_ parry
                (roll < (sum += parry_chance)))
            {
                DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "RollMeleeOutcomeAgainst: PARRY <%d, %d)", sum - parry_chance, sum);
                return MELEE_HIT_PARRY;
            }
        }
    }

    // Cata 4.0.1: glancing chance = 6% + 1.2% per skill point of (victim_max_skill - attacker_max_skill),
    // capped at 40%. Yields 6%/12%/18%/24% at +0/+1/+2/+3 levels and 40% at the +6 NPC ceiling.
    // Only white melee from a player/pet attacker against a higher-level mob can glance.
    if (attType != RANGED_ATTACK &&
        (GetTypeId() == TYPEID_PLAYER || IsPet()) &&
        pVictim->GetTypeId() != TYPEID_PLAYER && !pVictim->IsPet() &&
        getLevel() < pVictim->GetLevelForTarget(this))
    {
        // cap possible value (with bonuses > max skill)
        int32 skill = attackerMaxSkillValueForLevel;

        tmp = 600 + (victimMaxSkillValueForLevel - skill) * 120;
        tmp = tmp > 4000 ? 4000 : tmp;
        if (roll < (sum += tmp))
        {
            DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "RollMeleeOutcomeAgainst: GLANCING <%d, %d)", sum - tmp, sum);
            return MELEE_HIT_GLANCING;
        }
    }

    // block chances
    // check if attack comes from behind, nobody can parry or block if attacker is behind
    if (!from_behind)
    {
        if (pVictim->MayBlock())
        {
            tmp = block_chance;
            if ((tmp > 0)                                   // check if unit _can_ block
                && ((tmp -= skillBonus) > 0)
                && (roll < (sum += tmp)))
            {
                DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "RollMeleeOutcomeAgainst: BLOCK <%d, %d)", sum - tmp, sum);
                return MELEE_HIT_BLOCK;
            }
        }
    }

    // Critical chance
    tmp = crit_chance;

    if (tmp > 0 && roll < (sum += tmp))
    {
        DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "RollMeleeOutcomeAgainst: CRIT <%d, %d)", sum - tmp, sum);
        return MELEE_HIT_CRIT;
    }

    // Crushing blow (post-3.0.2 rules, retained through Cata 4.3.4).
    // Mobs can crush only if 4+ levels above the victim. Raid bosses are
    // standardized to +3 levels, so they cannot crush max-level players.
    //
    // Canonical Blizzard formula:
    //   chance% = max(skill_diff, 20) * 2% - 15%
    //   where skill_diff = attackerLevel*5 - defenderLevel*5
    //
    // Verified against warcraft.wiki.gg/wiki/Crushing_blow (2025-11-27)
    // and the Cataclysm-Preservation TrinityCore 4.3.4 reference impl.
    if ((getLevel() - 4) >= pVictim->getLevel() && !IsNonMeleeSpellCasted(false))
    {
        // skill_diff = attacker_skill - victim_skill, both = level*5.
        // 3.0.2 floor: minimum 20 skill points (= 4-level diff).
        int32 crush_chance = attackerMaxSkillValueForLevel - victimMaxSkillValueForLevel;
        if (crush_chance < 20)
            crush_chance = 20;
        crush_chance = crush_chance * 200 - 1500;  // basis points; 10000 = 100%

        if (crush_chance > 0 && roll < (sum += crush_chance))
        {
            if (MayCrush())
            {
                DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "RollMeleeOutcomeAgainst: CRUSHING <%d, %d)", sum - crush_chance, sum);
                return MELEE_HIT_CRUSHING;
            }
        }
    }

    DEBUG_FILTER_LOG(LOG_FILTER_COMBAT, "RollMeleeOutcomeAgainst: NORMAL");
    return MELEE_HIT_NORMAL;
}

/**
 * @brief Whether a creature charms the unit, so that its melee hits may crush.
 */
bool Unit::MayCrush() const
{
    Unit* charmer = GetCharmer();
    return GetCharmerGuid() && charmer && charmer->GetTypeId() == TYPEID_UNIT;
}

/**
 * @brief Rolls a weapon damage amount for an attack type.
 *
 * @param attType The attack type to use.
 * @param normalized True to use normalized player weapon damage.
 * @return The randomized damage amount.
 */
uint32 Unit::CalculateDamage(WeaponAttackType attType, bool normalized)
{
    // CalculateMinMaxDamage runs only for a normalized player attack; the six
    // UNIT_FIELD reads are plain array indices, so they are gathered unconditionally.
    bool const isNormalizedPlayer = (normalized && GetTypeId() == TYPEID_PLAYER);
    float playerMinDamage = 0.0f;
    float playerMaxDamage = 0.0f;
    if (isNormalizedPlayer)
    {
        CalculateMinMaxDamage(attType, normalized, playerMinDamage, playerMaxDamage);
    }

    Combat::WeaponDamageRange const range = Combat::SelectWeaponDamageRange(attType, isNormalizedPlayer,
            playerMinDamage, playerMaxDamage,
            GetFloatValue(UNIT_FIELD_MINRANGEDDAMAGE), GetFloatValue(UNIT_FIELD_MAXRANGEDDAMAGE),
            GetFloatValue(UNIT_FIELD_MINDAMAGE), GetFloatValue(UNIT_FIELD_MAXDAMAGE),
            GetFloatValue(UNIT_FIELD_MINOFFHANDDAMAGE), GetFloatValue(UNIT_FIELD_MAXOFFHANDDAMAGE));
    float min_damage = range.min_damage;
    float max_damage = range.max_damage;

    return urand((uint32)min_damage, (uint32)max_damage);
}

/**
 * @brief Sends an attack-start packet for melee combat.
 *
 * @param pVictim The victim being attacked.
 */
void Unit::SendMeleeAttackStart(Unit* pVictim)
{
    sCombatNotices.MeleeAttackStart(*this, *pVictim);
}

/**
 * @brief Sends an attack-stop packet for melee combat.
 *
 * @param victim The victim no longer being attacked.
 */
void Unit::SendMeleeAttackStop(Unit* victim)
{
    if (!victim)
    {
        return;
    }

    sCombatNotices.MeleeAttackStop(*this, *victim);
    DETAIL_FILTER_LOG(LOG_FILTER_COMBAT, "%s %u stopped attacking %s %u", (GetTypeId() == TYPEID_PLAYER ? "player" : "creature"), GetGUIDLow(), (victim->GetTypeId() == TYPEID_PLAYER ? "player" : "creature"), victim->GetGUIDLow());

    /*if (victim->GetTypeId() == TYPEID_UNIT)
    ((Creature*)victim)->AI().EnterEvadeMode(this);*/
}

/**
 * @brief Tells a player's own client that its melee and ranged attack is cancelled.
 */
void Unit::SendAttackSwingCancelAttack()
{
    if (ClientCallbacks const* client = m_clientCallbacks)
    {
        ReportClientFact(client->combatCancelled, CombatCancelledFact());
    }
}

/**
 * @brief Tells a player's own client that its auto-repeat spell on `target` is cancelled.
 *
 * @param target The unit whose guid the client is told.
 */
void Unit::SendAutoRepeatCancel(Unit* target)
{
    if (ClientCallbacks const* client = m_clientCallbacks)
    {
        AutoRepeatCancelledFact fact;
        fact.target = target->GetObjectGuid();
        ReportClientFact(client->autoRepeatCancelled, fact);
    }
}

/**
 * @brief Tells a player's own client a melee swing error that differs from the last one it was
 * told, and remembers it.
 *
 * @param swingError 0 for none, 1 out of reach, 2 facing the wrong way.
 */
void Unit::ReportSwingError(uint8 swingError)
{
    ClientCallbacks const* client = m_clientCallbacks;
    if (!client || swingError == m_lastSwingError)
    {
        return;
    }

    if (swingError == 1)
    {
        ReportClientFact(client->swingOutOfReach, SwingOutOfReachFact());
    }
    else if (swingError == 2)
    {
        ReportClientFact(client->swingBadFacing, SwingBadFacingFact());
    }
    m_lastSwingError = swingError;
}

/**
 * @brief Checks whether an incoming melee or ranged spell can be blocked.
 *
 * @param pCaster The attacking caster.
 * @param spellEntry The spell entry being resolved.
 * @param attackType The related attack type.
 * @return True if the spell is blocked; otherwise, false.
 */
bool Unit::IsSpellBlocked(Unit* pCaster, SpellEntry const* spellEntry, WeaponAttackType /*attackType*/)
{
    if (!Where().HasInArc(pCaster->Where(), M_PI_F))
    {
        return false;
    }

    if (spellEntry)
    {
        // Some spells can not be blocked
        if (spellEntry->HasAttribute(SPELL_ATTR_IMPOSSIBLE_DODGE_PARRY_BLOCK))
        {
            return false;
        }
    }

    /*
    // Ignore combat result aura (parry/dodge check on prepare)
    AuraList const& ignore = GetAurasByType(SPELL_AURA_IGNORE_COMBAT_RESULT);
    for(AuraList::const_iterator i = ignore.begin(); i != ignore.end(); ++i)
    {
        if (!(*i)->isAffectedOnSpell(spellProto))
        {
            continue;
        }
        if ((*i)->GetModifier()->m_miscvalue == ???)
        {
            return false;
        }
    }
    */

    if (!MayBlock())
    {
        return false;
    }

    float blockChance = GetUnitBlockChance();
    // For each point of difference between the attacker's level and the defender's level,
    // the block chance is modified by 0.5% if the target is a mob and 0.2% if the target is a player.
    blockChance += (getLevel() - pCaster->GetLevelForTarget(this)) * (pCaster->GetTypeId() == TYPEID_PLAYER ? 0.2f : 0.5f);
    if (blockChance < 0.0f)
    {
        blockChance = 0.0f;
    }

    // a fixture's forced block (null outside a harness run); this unit is the one that blocks. The ask tells the chance
    // the roll draws against, in hundredths of a percent.
    Combat::ForcedOutcome forced = Combat::ForcedOutcome::Hit;
    if (Combat::TakeForcedOutcome(pCaster->GetObjectGuid(), GetObjectGuid(), Combat::ForcedRoll::SpecialBlock, forced,
                                  int32(blockChance * 100.0f)))
    {
        return forced == Combat::ForcedOutcome::Block;
    }

    return roll_chance_f(blockChance);
}

/**
 * @brief The dodge and parry chance this unit's expertise takes off in a melee roll.
 *
 * @param attType The attack type being rolled.
 * @return The expertise aura total times 25, plus the expertise an owned creature takes from its owner's hit.
 */
int32 Unit::GetMeleeRollExpertiseReduction(WeaponAttackType /*attType*/) const
{
    return Auras().GetTotalAuraModifier(SPELL_AURA_MOD_EXPERTISE) * 25 + Combat::OwnerShareOf(*this).expertise;
}

/**
 * @brief The dodge and parry chance this unit's expertise takes off in a melee spell roll.
 *
 * @param attType The attack type being rolled.
 * @return The expertise aura total times 25, plus the expertise an owned creature takes from its owner's hit.
 */
int32 Unit::GetMeleeSpellExpertiseReduction(WeaponAttackType /*attType*/) const
{
    return Auras().GetTotalAuraModifier(SPELL_AURA_MOD_EXPERTISE) * 25 + Combat::OwnerShareOf(*this).expertise;
}

// Melee based spells can be miss, parry or dodge on this step
// Crit or block - determined on damage calculation phase! (and can be both in some time)
float Unit::MeleeSpellMissChance(Unit* pVictim, WeaponAttackType attType, int32 skillDiff, SpellEntry const* spell)
{
    // Calculate hit chance (more correct for chance mod)
    float hitChance = 0.0f;

    // PvP - PvE melee chances
    // TODO: implement diminishing returns for defense from player's defense rating
    // pure skill diff is not sufficient since 3.x anymore, but exact formulas hard to research
    if (pVictim->GetTypeId() == TYPEID_PLAYER)
    {
        hitChance = 95.0f + skillDiff * 0.04f;
    }
    else if (skillDiff < -10)
    {
        hitChance = 94.0f + (skillDiff + 10) * 0.4f;
    }
    else
    {
        hitChance = 95.0f + skillDiff * 0.1f;
    }

    // Hit chance depends from victim auras
    if (attType == RANGED_ATTACK)
    {
        hitChance += pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_RANGED_HIT_CHANCE);
    }
    else
    {
        hitChance += pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_MELEE_HIT_CHANCE);
    }

    // Spellmod from SPELLMOD_RESIST_MISS_CHANCE
    if (SpellModMgr* modOwner = GetSpellMods())
    {
        modOwner->ApplySpellMod(spell->ID, SPELLMOD_RESIST_MISS_CHANCE, hitChance);
    }

    // Miss = 100 - hit
    float missChance = 100.0f - hitChance;

    // Bonuses from attacker aura and ratings, and from the owner's hit for an owned creature
    Combat::OwnerHitShare const ownerShare = Combat::OwnerShareOf(*this);
    if (attType == RANGED_ATTACK)
    {
        missChance -= m_modRangedHitChance + ownerShare.ranged;
    }
    else
    {
        missChance -= m_modMeleeHitChance + ownerShare.melee;
    }

    // Limit miss chance from 0 to 60%
    if (missChance < 0.0f)
    {
        return 0.0f;
    }
    if (missChance > 60.0f)
    {
        return 60.0f;
    }
    return missChance;
}

// Melee based spells hit result calculations
SpellMissInfo Unit::MeleeSpellHitResult(Unit* pVictim, SpellEntry const* spell)
{
    // a hit whose blow rolled miss, dodge and parry once for all its hits (Raging Blow's two) rolls none of them and
    // takes no armed outcome; its block and crit roll as any hit's do
    if (Spells::RollsNoAvoidance(spell->ID))
    {
        return SPELL_MISS_NONE;
    }

    WeaponAttackType attType = BASE_ATTACK;

    if (spell->GetDmgClass() == SPELL_DAMAGE_CLASS_RANGED)
    {
        attType = RANGED_ATTACK;
    }

    // bonus from skills is 0.04% per skill Diff
    int32 attackerWeaponSkill = GetMaxSkillValueForLevel();
    int32 skillDiff = attackerWeaponSkill - int32(pVictim->GetMaxSkillValueForLevel(this));

    // a player against a creature: the dodge and parry terms come from the creature's level above his, not from skill
    int32 dodgeSkillBonus = skillDiff * 4;
    int32 parrySkillBonus = skillDiff * 4;
    AvoidanceAgainstPlayer(this, pVictim, dodgeSkillBonus, parrySkillBonus);

    // a fixture's forced miss, dodge, parry or hit (null outside a harness run): the one ask is made here, and a forced
    // outcome replaces a chance, never a spell's rule: no miss for a spell that cannot miss, no dodge or parry for a spell
    // that cannot be dodged or parried or for a ranged one (it can only be deflected); the roll tells no chance (-1)
    Combat::ForcedOutcome forced = Combat::ForcedOutcome::Hit;
    if (Combat::TakeForcedOutcome(GetObjectGuid(), pVictim->GetObjectGuid(), Combat::ForcedRoll::SpecialHit, forced,
                                  -1))
    {
        bool const noDodgeParry = spell->HasAttribute(SPELL_ATTR_IMPOSSIBLE_DODGE_PARRY_BLOCK) || attType == RANGED_ATTACK;
        switch (forced)
        {
            case Combat::ForcedOutcome::Miss:
                return spell->HasAttribute(SPELL_ATTR_EX3_CANT_MISS) ? SPELL_MISS_NONE : SPELL_MISS_MISS;
            case Combat::ForcedOutcome::Dodge:
                return noDodgeParry ? SPELL_MISS_NONE : SPELL_MISS_DODGE;
            case Combat::ForcedOutcome::Parry:
                return noDodgeParry ? SPELL_MISS_NONE : SPELL_MISS_PARRY;
            default:
                return SPELL_MISS_NONE;
        }
    }

    //is this to get a better spread and not have to resort to floats?
    uint32 roll = urand(0, 10000);

    uint32 missChance = uint32(MeleeSpellMissChance(pVictim, attType, skillDiff, spell) * 100.0f);
    // Roll miss
    uint32 tmp = spell->HasAttribute(SPELL_ATTR_EX3_CANT_MISS) ? 0 : missChance;
    if (roll < tmp)
    {
        return SPELL_MISS_MISS;
    }

    // Chance resist mechanic (select max value from every mechanic spell effect)
    int32 resist_mech = 0;
    // Get effects mechanic and chance
    for (int eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
    {
        int32 effect_mech = GetEffectMechanic(spell, SpellEffectIndex(eff));
        if (effect_mech)
        {
            int32 temp = pVictim->Auras().GetTotalAuraModifierByMiscValue(SPELL_AURA_MOD_MECHANIC_RESISTANCE, effect_mech);
            if (resist_mech < temp * 100)
            {
                resist_mech = temp * 100;
            }
        }
    }
    // Roll chance
    tmp += resist_mech;
    if (roll < tmp)
    {
        return SPELL_MISS_RESIST;
    }

    bool canDodge = true;
    bool canParry = true;

    // Same spells can not be parry/dodge
    if (spell->HasAttribute(SPELL_ATTR_IMPOSSIBLE_DODGE_PARRY_BLOCK))
    {
        return SPELL_MISS_NONE;
    }

    bool from_behind = !pVictim->Where().HasInArc(this->Where(), M_PI_F);

    // Ranged attack cannot be parry/dodge only deflect
    if (attType == RANGED_ATTACK)
    {
        // only if in front or special ability
        if (!from_behind || pVictim->Auras().HasAuraType(SPELL_AURA_MOD_PARRY_FROM_BEHIND_PERCENT))
        {
            int32 deflect_chance = pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_DEFLECT_SPELLS) * 100;

            // if (from_behind) -- only 100% currently and not 100% sure way value apply
            //    deflect_chance = int32(deflect_chance * (pVictim->GetTotalAuraMultiplier(SPELL_AURA_MOD_PARRY_FROM_BEHIND_PERCENT) - 1);

            tmp += deflect_chance;
            if (roll < tmp)
            {
                return SPELL_MISS_DEFLECT;
            }
        }
        return SPELL_MISS_NONE;
    }

    // Check for attack from behind
    if (from_behind)
    {
        // Can`t dodge from behind in PvP (but its possible in PvE)
        if (GetTypeId() == TYPEID_PLAYER && pVictim->GetTypeId() == TYPEID_PLAYER)
        {
            canDodge = false;
        }
        // Can`t parry without special ability
        if (!pVictim->Auras().HasAuraType(SPELL_AURA_MOD_PARRY_FROM_BEHIND_PERCENT))
        {
            canParry = false;
        }
    }
    if (!pVictim->MayParry())
    {
        canParry = false;
    }
    // Ignore combat result aura
    UnitAuras::AuraList const& ignore = Auras().GetAurasByType(SPELL_AURA_IGNORE_COMBAT_RESULT);
    for (UnitAuras::AuraList::const_iterator i = ignore.begin(); i != ignore.end(); ++i)
    {
        if (!(*i)->isAffectedOnSpell(spell))
        {
            continue;
        }
        switch ((*i)->GetModifier()->m_miscvalue)
        {
            case MELEE_HIT_DODGE: canDodge = false; break;
            case MELEE_HIT_BLOCK: break; // Block check in hit step
            case MELEE_HIT_PARRY: canParry = false; break;
            default:
                DEBUG_LOG("Spell %u SPELL_AURA_IGNORE_COMBAT_RESULT have unhandled state %d", (*i)->GetId(), (*i)->GetModifier()->m_miscvalue);
                break;
        }
    }

    if (canDodge)
    {
        // Roll dodge
        int32 dodgeChance = Combat::AvoidanceRollChance(int32(pVictim->GetUnitDodgeChance() * 100.0f), dodgeSkillBonus,
                                                        GetMeleeSpellExpertiseReduction(attType));
        // Reduce enemy dodge chance by SPELL_AURA_MOD_COMBAT_RESULT_CHANCE
        dodgeChance += Auras().GetTotalAuraModifierByMiscValue(SPELL_AURA_MOD_COMBAT_RESULT_CHANCE, VICTIMSTATE_DODGE) * 100;
        if (dodgeChance < 0)
        {
            dodgeChance = 0;
        }

        tmp += dodgeChance;
        if (roll < tmp)
        {
            return SPELL_MISS_DODGE;
        }
    }

    if (canParry)
    {
        // Roll parry
        int32 parryChance = Combat::AvoidanceRollChance(int32(pVictim->GetUnitParryChance() * 100.0f), parrySkillBonus,
                                                        GetMeleeSpellExpertiseReduction(attType));
        if (parryChance < 0)
        {
            parryChance = 0;
        }

        // if (from_behind) -- only 100% currently and not 100% sure way value apply
        //    parryChance = int32(parryChance * (pVictim->GetTotalAuraMultiplier(SPELL_AURA_MOD_PARRY_FROM_BEHIND_PERCENT) - 1));

        tmp += parryChance;
        if (roll < tmp)
        {
            return SPELL_MISS_PARRY;
        }
    }

    return SPELL_MISS_NONE;
}

namespace
{
    /// True when some effect of the spell is not plain damage (a slow, a root, a fear, a dummy, a script effect, a
    /// trigger): such a spell can be wholly resisted by the target's resistance in its school.
    bool IsBinarySpell(SpellEntry const* spell)
    {
        for (int eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
        {
            SpellEffectEntry const* effectEntry = spell->GetSpellEffect(SpellEffectIndex(eff));
            if (effectEntry && !Combat::IsDamageOnlyEffect(effectEntry->Effect, effectEntry->EffectAura))
            {
                return true;
            }
        }
        return false;
    }
}

/**
 * A harmful magic spell rolls twice: first to hit (a failure is a Miss, or a Deflect from the same draw), then, for a
 * spell that hit, to resist (a failure is a Resist). The resist roll's chance is the victim's mechanic resistance, its
 * dispel resistance for a dispel spell, and, for a magic school and a spell with a non-damage effect, the binary
 * resist chance of the victim's resistance in the school (Combat::BinaryResistChance). Plain damage spells are
 * never wholly resisted by resistance: their partial resist is Unit::CalculateDamageAbsorbAndResist's.
 */
SpellMissInfo Unit::MagicSpellHitResult(Unit* pVictim, SpellEntry const* spell)
{
    // Can`t miss on dead target (on skinning for example)
    if (!pVictim->IsAlive())
    {
        return SPELL_MISS_NONE;
    }

    SpellSchoolMask schoolMask = GetSpellSchoolMask(spell);
    // both levels are read through the virtual GetLevelForTarget, the victim's first
    bool const victimIsPlayer = (pVictim->GetTypeId() == TYPEID_PLAYER);
    uint32 const victimLevel = pVictim->GetLevelForTarget(this);
    uint32 const attackerLevel = GetLevelForTarget(pVictim);

    int32 modHitChance = Combat::MagicSpellBaseHitChance(victimIsPlayer, victimLevel, attackerLevel);

    // Spellmod from SPELLMOD_RESIST_MISS_CHANCE
    if (SpellModMgr* modOwner = GetSpellMods())
    {
        modOwner->ApplySpellMod(spell->ID, SPELLMOD_RESIST_MISS_CHANCE, modHitChance);
    }
    // Chance hit from victim SPELL_AURA_MOD_ATTACKER_SPELL_HIT_CHANCE auras
    modHitChance += pVictim->Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_ATTACKER_SPELL_HIT_CHANCE, schoolMask);

    // The resist roll's chance (hundredths of a percent): the victim's mechanic resistance (the largest of the
    // spell's effect mechanics) and, for a dispel spell, its dispel resistance
    int32 resistChance = 0;
    for (int eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
    {
        int32 effect_mech = GetEffectMechanic(spell, SpellEffectIndex(eff));
        if (effect_mech)
        {
            int32 temp = pVictim->Auras().GetTotalAuraModifierByMiscValue(SPELL_AURA_MOD_MECHANIC_RESISTANCE, effect_mech);
            if (resistChance < temp * 100)
            {
                resistChance = temp * 100;
            }
        }
    }
    if (IsDispelSpell(spell))
    {
        resistChance += pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_DISPEL_RESIST) * 100;
    }

    int32 HitChance = modHitChance * 100;
    // Increase hit chance from attacker SPELL_AURA_MOD_SPELL_HIT_CHANCE and attacker ratings
    HitChance += int32((m_modSpellHitChance + Combat::OwnerShareOf(*this).spell) * 100.0f);


    if (HitChance <  100)
    {
        HitChance =  100;
    }
    if (HitChance > 10000)
    {
        HitChance = 10000;
    }

    bool const cantMiss = spell->HasAttribute(SPELL_ATTR_EX3_CANT_MISS);
    int32 tmp = cantMiss ? 0 : (10000 - HitChance);

    // a fixture's forced hit roll (null outside a harness run): a forced Miss is a Miss unless the spell cannot miss,
    // any other answer is a hit that is not deflected
    bool forcedHit = false;
    int32 rand = 0;
    Combat::ForcedOutcome forced = Combat::ForcedOutcome::Hit;
    if (Combat::TakeForcedOutcome(GetObjectGuid(), pVictim->GetObjectGuid(), Combat::ForcedRoll::MagicHit, forced, tmp))
    {
        if (forced == Combat::ForcedOutcome::Miss && !cantMiss)
        {
            return SPELL_MISS_MISS;
        }
        forcedHit = true;
    }
    else
    {
        // Why isn't this urand aswell just as in MeleeSpellHitResult?
        rand = irand(0, 10000);
        if (rand < tmp)
        {
            return SPELL_MISS_MISS;
        }
    }

    bool from_behind = !pVictim->Where().HasInArc(this->Where(), M_PI_F);

    // cast by caster in front of victim or behind with special ability
    if (!forcedHit && (!from_behind || pVictim->Auras().HasAuraType(SPELL_AURA_MOD_PARRY_FROM_BEHIND_PERCENT)))
    {
        int32 deflect_chance = pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_DEFLECT_SPELLS) * 100;

        // if (from_behind) -- only 100% currently and not 100% sure way value apply
        //    deflect_chance = int32(deflect_chance * (pVictim->GetTotalAuraMultiplier(SPELL_AURA_MOD_PARRY_FROM_BEHIND_PERCENT)) - 1);

        tmp += deflect_chance;
        if (rand < tmp)
        {
            return SPELL_MISS_DEFLECT;
        }
    }

    // The resist roll of a spell that hit. In 4.3.4 the victim's resistance wholly resists a spell only when it has an
    // effect that is not plain damage (the retail 4.3.4 sniff, build 15595: 18 resistance-gated resists, none of a
    // pure damage spell), and only in a magic school (a spell with no school bit never reads armor as resistance).
    if (cantMiss)
    {
        return SPELL_MISS_NONE;
    }
    if (resistChance < 0)
    {
        resistChance = 0;
    }
    if ((schoolMask & SPELL_SCHOOL_MASK_MAGIC) != 0 && (schoolMask & SPELL_SCHOOL_MASK_NORMAL) == 0 &&
        pVictim->GetResistance(GetFirstSchoolInMask(schoolMask)) > 0 && IsBinarySpell(spell))
    {
        int32 const resistance = Combat::ResistanceAgainst(*pVictim, *this, schoolMask);
        resistChance += Combat::BinaryResistChance(resistance, getLevel());
    }
    if (resistChance > 10000)
    {
        resistChance = 10000;
    }
    if (resistChance > 0)
    {
        if (Combat::TakeForcedOutcome(GetObjectGuid(), pVictim->GetObjectGuid(), Combat::ForcedRoll::MagicResist, forced,
                                      resistChance))
        {
            if (forced == Combat::ForcedOutcome::Resist)
            {
                return SPELL_MISS_RESIST;
            }
        }
        else if (irand(0, 9999) < resistChance)
        {
            return SPELL_MISS_RESIST;
        }
    }

    return SPELL_MISS_NONE;
}

// Calculate spell hit result can be:
// Every spell can: Evade/Immune/Reflect/Sucesful hit
// For melee based spells:
//   Miss
//   Dodge
//   Parry
// For spells
//   Resist
SpellMissInfo Unit::SpellHitResult(Unit* pVictim, SpellEntry const* spell, bool CanReflect, SpellHitFor hitFor)
{
    // Return evade for units in evade mode
    if (pVictim->IsInEvadeMode())
    {
        return SPELL_MISS_EVADE;
    }

    // Check for immune
    if (pVictim->IsImmuneToSpell(spell, this == pVictim) && !spell->HasAttribute(SPELL_ATTR_UNAFFECTED_BY_INVULNERABILITY))
    {
        return SPELL_MISS_IMMUNE;
    }

    // All positive spells can`t miss
    // TODO: client not show miss log for this spells - so need find info for this in dbc and use it!
    if (IsPositiveSpell(spell->ID))
    {
        return SPELL_MISS_NONE;
    }

    // Check for immune (use charges)
    if (pVictim->Auras().IsImmunedToDamage(GetSpellSchoolMask(spell)) && !spell->HasAttribute(SPELL_ATTR_UNAFFECTED_BY_INVULNERABILITY))
    {
        return SPELL_MISS_IMMUNE;
    }

    // Try victim reflect spell
    if (CanReflect)
    {
        int32 reflectchance = pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_REFLECT_SPELLS);
        UnitAuras::AuraList const& mReflectSpellsSchool = pVictim->Auras().GetAurasByType(SPELL_AURA_REFLECT_SPELLS_SCHOOL);
        for (UnitAuras::AuraList::const_iterator i = mReflectSpellsSchool.begin(); i != mReflectSpellsSchool.end(); ++i)
            if ((*i)->GetModifier()->m_miscvalue & GetSpellSchoolMask(spell))
            {
                reflectchance += (*i)->GetModifier()->m_amount;
            }
        if (reflectchance > 0 && roll_chance_i(reflectchance))
        {
            // Start triggers for remove charges if need (trigger only for victim, and mark as active spell)
            Auras().ProcDamageAndSpell(pVictim, PROC_FLAG_NONE, PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT, PROC_EX_REFLECT, 1, BASE_ATTACK, spell);
            return SPELL_MISS_REFLECT;
        }
    }

    // A cast's own spell on its caster is not rolled against him; a reflected one still is
    if (pVictim == this && hitFor == SpellHitFor::Cast)
    {
        return SPELL_MISS_NONE;
    }

    switch (spell->GetDmgClass())
    {
        case SPELL_DAMAGE_CLASS_NONE:
            return SPELL_MISS_NONE;
        case SPELL_DAMAGE_CLASS_MAGIC:
            return MagicSpellHitResult(pVictim, spell);
        case SPELL_DAMAGE_CLASS_MELEE:
        case SPELL_DAMAGE_CLASS_RANGED:
            return MeleeSpellHitResult(pVictim, spell);
    }
    return SPELL_MISS_NONE;
}

/**
 * @brief Calculates the melee miss chance against a victim.
 *
 * @param pVictim The victim being attacked.
 * @param attType The attack type to evaluate.
 * @return The miss chance percentage.
 */
float Unit::MeleeMissChanceCalc(const Unit* pVictim, WeaponAttackType attType) const
{
    bool const hasVictim = pVictim != NULL;

    bool hasOffhandWeapon = false;
    bool isNormalSpellActive = false;
    bool hasMeleeSpell = false;
    uint16 attackerSkill = 0;
    uint16 victimDefenseSkill = 0;
    bool victimIsPlayer = false;
    int32 victimRangedHitChanceMod = 0;
    int32 victimMeleeHitChanceMod = 0;
    if (hasVictim)
    {
        hasOffhandWeapon = haveOffhandWeapon();
        if (hasOffhandWeapon && attType != RANGED_ATTACK)
        {
            for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_MAX_SPELL; ++i)
            {
                if (m_currentSpells[i] && (GetSpellSchoolMask(m_currentSpells[i]->m_spellInfo) & SPELL_SCHOOL_MASK_NORMAL))
                {
                    isNormalSpellActive = true;
                    break;
                }
            }
            hasMeleeSpell = m_currentSpells[CURRENT_MELEE_SPELL] != NULL;
        }

        attackerSkill = GetMaxSkillValueForLevel(pVictim);
        victimDefenseSkill = pVictim->GetMaxSkillValueForLevel(this);
        victimIsPlayer = pVictim->GetTypeId() == TYPEID_PLAYER;

        // Each arm below walks one aura list, as the original does: gathering both
        // would double the work on every swing.
        if (attType == RANGED_ATTACK)
        {
            victimRangedHitChanceMod = pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_RANGED_HIT_CHANCE);
        }
        else
        {
            victimMeleeHitChanceMod = pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_MELEE_HIT_CHANCE);
        }
    }

    Combat::OwnerHitShare const ownerShare = Combat::OwnerShareOf(*this);
    return Combat::MeleeMissChance(hasVictim, attType, hasOffhandWeapon, isNormalSpellActive,
                                   hasMeleeSpell, attackerSkill, victimDefenseSkill,
                                   victimIsPlayer, m_modRangedHitChance + ownerShare.ranged,
                                   m_modMeleeHitChance + ownerShare.melee,
                                   victimRangedHitChanceMod, victimMeleeHitChanceMod);
}

/**
 * @brief Gets the unit's current dodge chance.
 *
 * @return The dodge chance percentage.
 */
float Unit::GetUnitDodgeChance() const
{
    bool const isStunned = Blocked(Motion::ReasonStunned);
    bool const isPlayer = GetTypeId() == TYPEID_PLAYER;

    float playerDodgePercentage = 0.0f;
    bool isTotem = false;
    int32 dodgeAuraMod = 0;
    if (!isStunned)                                                                     // the early return's guard
    {
        if (isPlayer)
        {
            playerDodgePercentage = GetFloatValue(PLAYER_DODGE_PERCENTAGE);
        }
        else
        {
            isTotem = IsTotem();
            if (!isTotem)
            {
                dodgeAuraMod = Auras().GetTotalAuraModifier(SPELL_AURA_MOD_DODGE_PERCENT);
            }
        }
    }

    return Combat::UnitDodgeChance(isStunned, isPlayer, playerDodgePercentage, isTotem,
                                   dodgeAuraMod);
}

/**
 * @brief Gets the unit's current parry chance.
 *
 * @return The parry chance percentage.
 */
float Unit::GetUnitParryChance() const
{
    bool const isCastingNonMeleeSpell = IsNonMeleeSpellCasted(false);
    bool const isStunned = Blocked(Motion::ReasonStunned);
    bool const isPlayer = GetTypeId() == TYPEID_PLAYER;
    bool const isCreature = GetTypeId() == TYPEID_UNIT;

    bool canParry = false;
    bool hasParryWeapon = false;
    float playerParryPercentage = 0.0f;
    uint32 creatureType = 0;
    int32 parryAuraMod = 0;
    if (!isCastingNonMeleeSpell && !isStunned)                                          // the early return's guard
    {
        if (Player const* player = ToPlayer())
        {
            canParry = player->CanParry();
            if (canParry)
            {
                Item* tmpitem = player->GetWeaponForAttack(BASE_ATTACK, true, true);
                if (!tmpitem)
                {
                    tmpitem = player->GetWeaponForAttack(OFF_ATTACK, true, true);
                }

                if (tmpitem)
                {
                    hasParryWeapon = true;
                    playerParryPercentage = GetFloatValue(PLAYER_PARRY_PERCENTAGE);
                }
            }
        }
        else if (isCreature)
        {
            creatureType = GetCreatureType();
            if (creatureType == CREATURE_TYPE_HUMANOID)
            {
                parryAuraMod = Auras().GetTotalAuraModifier(SPELL_AURA_MOD_PARRY_PERCENT);
            }
        }
    }

    return Combat::UnitParryChance(isCastingNonMeleeSpell, isStunned, isPlayer, isCreature,
                                   canParry, hasParryWeapon, playerParryPercentage,
                                   creatureType, parryAuraMod);
}

/**
 * @brief Gets the unit's current block chance.
 *
 * @return The block chance percentage.
 */
float Unit::GetUnitBlockChance() const
{
    bool const isCastingNonMeleeSpell = IsNonMeleeSpellCasted(false);
    bool const isStunned = Blocked(Motion::ReasonStunned);
    bool const isPlayer = GetTypeId() == TYPEID_PLAYER;

    bool canBlock = false;
    bool canUseOffhandWeapon = false;
    bool hasUnbrokenOffhandItem = false;
    float playerBlockPercentage = 0.0f;
    bool isTotem = false;
    int32 blockAuraMod = 0;
    if (!isCastingNonMeleeSpell && !isStunned)                                              // the early return's guard
    {
        if (Player const* player = ToPlayer())
        {
            canBlock = player->CanBlock();
            if (canBlock)                                                                   // the body's && short-circuits here
            {
                canUseOffhandWeapon = player->CanUseEquippedWeapon(OFF_ATTACK);
            }
            if (canBlock && canUseOffhandWeapon)
            {
                Item* tmpitem = player->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
                if (tmpitem && !tmpitem->IsBroken())
                {
                    hasUnbrokenOffhandItem = true;
                    playerBlockPercentage = GetFloatValue(PLAYER_BLOCK_PERCENTAGE);
                }
            }
        }
        else
        {
            isTotem = IsTotem();
            if (!isTotem)
            {
                blockAuraMod = Auras().GetTotalAuraModifier(SPELL_AURA_MOD_BLOCK_CHANCE_PERCENT);
            }
        }
    }

    return Combat::UnitBlockChance(isCastingNonMeleeSpell, isStunned, isPlayer, canBlock,
                                   canUseOffhandWeapon, hasUnbrokenOffhandItem,
                                   playerBlockPercentage, isTotem, blockAuraMod);
}

/**
 * @brief Gets the unit's critical hit chance against a victim.
 *
 * @param attackType The attack type being evaluated.
 * @param pVictim The victim used for defensive adjustments.
 * @return The critical hit chance percentage.
 */
float Unit::GetUnitCriticalChance(WeaponAttackType attackType, const Unit* pVictim) const
{
    bool const isPlayer = GetTypeId() == TYPEID_PLAYER;

    float playerOffhandCrit = 0.0f;
    float playerMainhandCrit = 0.0f;
    float playerRangedCrit = 0.0f;
    int32 critAuraMod = 0;
    if (isPlayer)
    {
        playerOffhandCrit = GetFloatValue(PLAYER_OFFHAND_CRIT_PERCENTAGE);
        playerMainhandCrit = GetFloatValue(PLAYER_CRIT_PERCENTAGE);
        playerRangedCrit = GetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE);
    }
    else
    {
        // a player's all-crit aura is in the crit fields above; a creature's sits in its auras
        critAuraMod = Auras().GetTotalAuraModifier(SPELL_AURA_MOD_CRIT_PERCENT) + Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ALL_CRIT_CHANCE);
    }

    // Each arm below walks one aura list, as the original does.
    int32 victimRangedCritMod = 0;
    int32 victimMeleeCritMod = 0;
    if (attackType == RANGED_ATTACK)
    {
        victimRangedCritMod = pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_RANGED_CRIT_CHANCE);
    }
    else
    {
        victimMeleeCritMod = pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_MELEE_CRIT_CHANCE);
    }

    int32 const victimSpellAndWeaponCritMod =
        pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE);

    return Combat::UnitCriticalChance(attackType, isPlayer, playerOffhandCrit, playerMainhandCrit,
                                      playerRangedCrit, critAuraMod, victimRangedCritMod,
                                      victimMeleeCritMod, victimSpellAndWeaponCritMod);
}

/**
 * @brief Processes pending melee swings against the current victim.
 *
 * @return True if melee attacks were valid and in range; otherwise, false.
 */
bool Unit::UpdateMeleeAttackingState()
{
    Unit* victim = getVictim();
    if (!victim || IsNonMeleeSpellCasted(false))
    {
        return false;
    }

    if (!isAttackReady(BASE_ATTACK) && !(isAttackReady(OFF_ATTACK) && haveOffhandWeapon()))
    {
        return false;
    }

    uint8 swingError = 0;
    if (!InMeleeReach(*this, *victim))
    {
        setAttackTimer(BASE_ATTACK, 100);
        setAttackTimer(OFF_ATTACK, 100);
        swingError = 1;
    }
    // 120 degrees of radiant range
    else if (!Where().HasInArc(victim->Where(), 2 * M_PI_F / 3))
    {
        setAttackTimer(BASE_ATTACK, 100);
        setAttackTimer(OFF_ATTACK, 100);
        swingError = 2;
    }
    else
    {
        if (isAttackReady(BASE_ATTACK))
        {
            // prevent base and off attack in same time, delay attack at 0.2 sec
            if (haveOffhandWeapon())
            {
                if (getAttackTimer(OFF_ATTACK) < ATTACK_DISPLAY_DELAY)
                {
                    setAttackTimer(OFF_ATTACK, ATTACK_DISPLAY_DELAY);
                }
            }
            AttackerStateUpdate(victim, BASE_ATTACK);
            resetAttackTimer(BASE_ATTACK);
        }
        if (haveOffhandWeapon() && isAttackReady(OFF_ATTACK))
        {
            // prevent base and off attack in same time, delay attack at 0.2 sec
            uint32 base_att = getAttackTimer(BASE_ATTACK);
            if (base_att < ATTACK_DISPLAY_DELAY)
            {
                setAttackTimer(BASE_ATTACK, ATTACK_DISPLAY_DELAY);
            }
            // do attack
            AttackerStateUpdate(victim, OFF_ATTACK);
            resetAttackTimer(OFF_ATTACK);
        }
    }

    ReportSwingError(swingError);

    return swingError == 0;
}

/**
 * @brief Checks whether the unit currently has a usable offhand weapon.
 *
 * @return True if an offhand weapon can be used; otherwise, false.
 */
bool Unit::haveOffhandWeapon() const
{
    if (!CanUseEquippedWeapon(OFF_ATTACK))
    {
        return false;
    }

    return GetWeaponForAttack(OFF_ATTACK, true, true);
}

/**
 * @brief Resets an attack timer based on attack speed modifiers.
 *
 * @param type The attack type whose timer should be reset.
 */
void Unit::resetAttackTimer(WeaponAttackType type)
{
    m_attackTimer[type] = uint32(GetAttackTime(type) * m_modAttackSpeedPct[type]);
}

/**
 * @brief Calculates the combat reach between this unit and a victim.
 *
 * @param pVictim The victim being checked.
 * @param forMeleeRange True to enforce the minimum melee distance.
 * @param flat_mod Additional flat reach modifier.
 * @return The resulting combat reach.
 */
float CombatReachBetween(Unit const& attacker, Unit const& victim, bool forMeleeRange,
                         float flat_mod)
{
    // The measured values show BASE_MELEE_OFFSET in (1.3224, 1.342)
    float reach = attacker.GetFloatValue(UNIT_FIELD_COMBATREACH) +
                  victim.GetFloatValue(UNIT_FIELD_COMBATREACH) +
                  BASE_MELEERANGE_OFFSET + flat_mod;

    if (forMeleeRange && reach < ATTACK_DISTANCE)
    {
        reach = ATTACK_DISTANCE;
    }

    return reach;
}

float CombatDistanceBetween(Unit const& attacker, Unit const& target, bool forMeleeRange)
{
    if (!attacker.Where().ShareFrame(target.Where()))
    {
        return Geometry::Placement::Unreachable();
    }

    // Combat reach, not the bounding extents: the component measures centre to centre and
    // the game rule supplies the gap that counts as touching.
    const float reach = CombatReachBetween(attacker, target, forMeleeRange, 0.0f);
    const float centres = (attacker.Where().Pos() - target.Where().Pos()).magnitude();
    return Geometry::Placement::Gap(centres, reach);
}

bool InMeleeReach(Unit const& attacker, Unit const& victim, float flat_mod)
{
    const float reach = CombatReachBetween(attacker, victim, true, flat_mod);

    // Combat reach replaces the extents entirely here, so the component is asked about
    // bare points rather than about two sized objects.
    return attacker.Where().WithinDist(victim.Where().Pos(), reach) &&
           attacker.Where().ShareFrame(victim.Where());
}

/**
 * @brief Sends a prepared non-melee spell damage log packet.
 *
 * @param log The prepared spell damage log data.
 */
void Unit::SendSpellNonMeleeDamageLog(SpellNonMeleeDamage* log)
{
    sCombatNotices.SpellNonMeleeDamageLog(*this, *log);
}

/**
 * @brief Builds and sends a non-melee spell damage log packet.
 *
 * @param target The damage target.
 * @param SpellID The spell identifier.
 * @param Damage The original damage amount.
 * @param damageSchoolMask The damage school mask.
 * @param AbsorbedDamage The absorbed amount.
 * @param Resist The resisted amount.
 * @param PhysicalDamage True when the log should be treated as physical.
 * @param Blocked The blocked amount.
 * @param CriticalHit True when the hit was critical.
 */
void Unit::SendSpellNonMeleeDamageLog(Unit* target, uint32 SpellID, uint32 Damage, SpellSchoolMask damageSchoolMask, uint32 AbsorbedDamage, uint32 Resist, bool PhysicalDamage, uint32 Blocked, bool CriticalHit)
{
    SpellNonMeleeDamage log(this, target, SpellID, damageSchoolMask);
    log.damage = Damage - AbsorbedDamage - Resist - Blocked;
    log.absorb = AbsorbedDamage;
    log.resist = Resist;
    log.physicalLog = PhysicalDamage;
    log.blocked = Blocked;
    log.HitInfo = SPELL_HIT_TYPE_UNK1 | SPELL_HIT_TYPE_UNK3 | SPELL_HIT_TYPE_UNK6;
    if (CriticalHit)
    {
        log.HitInfo |= SPELL_HIT_TYPE_CRIT;
    }
    SendSpellNonMeleeDamageLog(&log);
}

/**
 * @brief Sends a periodic aura tick log packet to nearby clients.
 *
 * @param pInfo The periodic aura log information.
 */
void Unit::SendPeriodicAuraLog(SpellPeriodicAuraLogInfo* pInfo)
{
    sCombatNotices.PeriodicAuraLog(*pInfo);
}

/**
 * @brief Sends a spell miss packet for a target.
 *
 * @param target The spell target.
 * @param spellID The spell identifier.
 * @param missInfo The miss reason.
 */
void Unit::SendSpellMiss(Unit* target, uint32 spellID, SpellMissInfo missInfo)
{
    sCombatNotices.SpellMiss(*this, *target, spellID, missInfo);
}

/**
 * @brief Reports a spell whose damage resistance stopped in full.
 *
 * Distinct from \ref Unit::SendSpellMiss, which reports that a spell never
 * landed. This one lands and is then resisted down to nothing, which the client
 * shows as its own combat text type: its reader for opcode 0x0426 builds a
 * combat text entry and, when the local player is the target, raises
 * COMBAT_TEXT_UPDATE with the message type "SPELL_RESIST".
 *
 * @param target The unit the spell was resisted by.
 * @param spellID The spell that was resisted.
 */
void Unit::SendSpellDamageResist(Unit* target, uint32 spellID)
{
    sCombatNotices.SpellDamageResist(*this, *target, spellID);
}

/**
 * @brief Sends an attacker state update using prepared melee damage data.
 *
 * @param damageInfo The prepared melee damage information.
 */
void Unit::SendAttackStateUpdate(CalcDamageInfo* damageInfo)
{
    sCombatNotices.AttackStateUpdate(*this, *damageInfo);
}

void Unit::SendAttackStateUpdate(uint32 HitInfo, Unit* target, uint8 /*SwingType*/, SpellSchoolMask damageSchoolMask, uint32 Damage, uint32 AbsorbDamage, uint32 Resist, VictimState TargetState, uint32 BlockedAmount)
{
    CalcDamageInfo dmgInfo;
    dmgInfo.HitInfo = HitInfo;
    dmgInfo.attacker = this;
    dmgInfo.target = target;
    dmgInfo.damage = Damage - AbsorbDamage - Resist - BlockedAmount;
    dmgInfo.damageSchoolMask = damageSchoolMask;
    dmgInfo.absorb = AbsorbDamage;
    dmgInfo.resist = Resist;
    dmgInfo.TargetState = TargetState;
    dmgInfo.blocked_amount = BlockedAmount;
    SendAttackStateUpdate(&dmgInfo);
}

/**
 * @brief Builds and sends an attacker state update from raw damage values.
 *
 * @param HitInfo The hit information flags.
 * @param target The attack target.
 * @param damageSchoolMask The damage school mask.
 * @param Damage The original damage amount.
 * @param AbsorbDamage The absorbed amount.
 * @param Resist The resisted amount.
 * @param TargetState The victim state.
 * @param BlockedAmount The blocked amount.
 */
void Unit::SendAttackStateUpdate(uint32 HitInfo, Unit* target, SpellSchoolMask damageSchoolMask, uint32 Damage, uint32 AbsorbDamage, uint32 Resist, VictimState TargetState, uint32 BlockedAmount)
{
    CalcDamageInfo dmgInfo;
    dmgInfo.HitInfo = HitInfo;
    dmgInfo.attacker = this;
    dmgInfo.target = target;
    dmgInfo.damage = Damage - AbsorbDamage - Resist - BlockedAmount;
    dmgInfo.damageSchoolMask = damageSchoolMask;
    dmgInfo.absorb = AbsorbDamage;
    dmgInfo.resist = Resist;
    dmgInfo.TargetState = TargetState;
    dmgInfo.blocked_amount = BlockedAmount;
    SendAttackStateUpdate(&dmgInfo);
}

/**
 * @brief Starts attacking a victim.
 *
 * @param victim The victim to attack.
 * @param meleeAttack True to begin melee attacking immediately.
 * @return True if the attack started; otherwise, false.
 */
bool Unit::Attack(Unit* victim, bool meleeAttack)
{
    if (!victim || victim == this)
    {
        return false;
    }

    // dead units can neither attack nor be attacked
    if (!IsAlive() || !victim->IsInWorld() || !victim->IsAlive())
    {
        return false;
    }

    // player can not attack in mount state or on a taxi (no UNIT_FLAG_MOUNT on a passenger since P5-B family 5)
    if (GetTypeId() == TYPEID_PLAYER && (IsMounted() || IsTaxiFlying()))
    {
        return false;
    }

    // nobody can attack a game master in GM mode or an evading creature
    if (victim->isGameMaster() || victim->IsInEvadeMode())
    {
        return false;
    }

    // remove SPELL_AURA_MOD_UNATTACKABLE at attack (in case non-interruptible spells stun aura applied also that not let attack)
    if (Auras().HasAuraType(SPELL_AURA_MOD_UNATTACKABLE))
    {
        Auras().RemoveSpellsCausingAura(SPELL_AURA_MOD_UNATTACKABLE);
    }

    // in fighting already
    if (m_attacking)
    {
        if (m_attacking == victim)
        {
            // switch to melee attack from ranged/magic
            if (meleeAttack)
            {
                if (!hasUnitState(UNIT_STAT_MELEE_ATTACKING))
                {
                    addUnitState(UNIT_STAT_MELEE_ATTACKING);
                    SendMeleeAttackStart(victim);
                }
                return true;
            }
            return false;
        }

        // remove old target data
        AttackStop(true);
    }
    // new battle
    else
    {
        // set position before any AI calls/assistance
        AnchorCombat();
    }

    // The event row: a new combat drops a running distract (a no-op otherwise). Before the
    // victim is assigned, so a cancelled assistance distract's finalizer sees no victim and
    // does not stop and restart this very attack from inside it.
    GetMotionMaster()->CombatStarted();

    // Set our target — but NOT for PACIFIED creatures (training dummies, etc.).
    // The Cata 4.3.4 client auto-rotates a unit's model toward its UNIT_FIELD_TARGET
    // (a client-rendering behavior dating back to Vanilla), so even though the
    // server never sends an orientation packet for the dummy, the client locally
    // tracks whatever GUID lives in that field. Setting the target here is what
    // makes a hit-then-walked-around dummy spin to face the attacker: combat entry
    // → AttackStart → Attack → SetTargetGuid → client sees the field update →
    // client rotates the model. PACIFIED is supposed to mean "this unit doesn't
    // fight back" — that includes not visually fixating on its attacker.
    //
    // The TYPEID_UNIT guard is required: a player with a PACIFY-bearing debuff
    // (Sap, Polymorph, Repentance) must still get their UNIT_FIELD_TARGET set,
    // because in retail Cata the player's selected target persists across the CC
    // and queued attacks resume on break. Restricting the skip to creatures
    // avoids any PvP regression.
    if (!(GetTypeId() == TYPEID_UNIT && HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED)))
    {
        SetTargetGuid(victim->GetObjectGuid());
    }

    if (meleeAttack)
    {
        addUnitState(UNIT_STAT_MELEE_ATTACKING);
    }

    m_attacking = victim;
    m_attacking->_addAttacker(this);

    AttackStarted();

    // delay offhand weapon attack to next attack time
    if (haveOffhandWeapon())
    {
        resetAttackTimer(OFF_ATTACK);
    }

    if (meleeAttack)
    {
        SendMeleeAttackStart(victim);
    }

    return true;
}

/**
 * @brief Stops the current attack target and clears attack state.
 *
 * @param targetSwitch True when stopping due to switching targets.
 * @return True if an attack was stopped; otherwise, false.
 */
bool Unit::AttackStop(bool targetSwitch /*=false*/)
{
    if (!m_attacking)
    {
        return false;
    }

    Unit* victim = m_attacking;

    m_attacking->_removeAttacker(this);
    m_attacking = NULL;

    // Clear our target
    SetTargetGuid(ObjectGuid());

    clearUnitState(UNIT_STAT_MELEE_ATTACKING);

    InterruptSpell(CURRENT_MELEE_SPELL);

    // reset only at real combat stop
    if (!targetSwitch)
    {
        AttackStopped();
    }

    SendMeleeAttackStop(victim);

    return true;
}

/**
 * @brief Stops combat, attackers, and optionally active casts.
 *
 * @param includingCast True to interrupt non-melee spells too.
 */
void Unit::CombatStop(bool includingCast)
{
    if (includingCast && IsNonMeleeSpellCasted(false))
    {
        InterruptNonMeleeSpells(false);
    }

    AttackStop();
    RemoveAllAttackers();

    SendAttackSwingCancelAttack();      // melee and ranged forced attack cancel
    CombatStopped();

    ClearInCombat();
}

/**
 * @brief Forces all attackers to stop attacking this unit.
 */
void Unit::RemoveAllAttackers()
{
    while (!m_attackers.empty())
    {
        AttackerSet::iterator iter = m_attackers.begin();
        if (!(*iter)->AttackStop())
        {
            sLog.outError("WORLD: Unit has an attacker that isn't attacking it!");
            m_attackers.erase(iter);
        }
    }
}

/**
 * @brief Sends a heal log packet to nearby clients.
 *
 * @param pVictim The healed unit.
 * @param SpellID The spell identifier.
 * @param Damage The healing amount.
 * @param critical True if the heal crit.
 */
void Unit::SendHealSpellLog(Unit* pVictim, uint32 SpellID, uint32 Damage, uint32 OverHeal, bool critical, uint32 absorb)
{
    sCombatNotices.HealSpellLog(*this, *pVictim, SpellID, Damage, OverHeal, critical, absorb);
}

/**
 * @brief Puts the unit into combat with an enemy using PvP-aware rules.
 *
 * @param enemy The enemy unit.
 */
void Unit::SetInCombatWith(Unit* enemy)
{
    Unit* eOwner = enemy->GetCharmerOrOwnerOrSelf();
    if (eOwner->IsPvP())
    {
        SetInCombatState(true, enemy);
        return;
    }

    // check for duel
    Player const* enemyPlayer = eOwner->ToPlayer();
    if (enemyPlayer && enemyPlayer->duel)
    {
        if (Player const* myOwner = GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            if (myOwner->IsInDuelWith(enemyPlayer))
            {
                SetInCombatState(true, enemy);
                return;
            }
        }
    }

    SetInCombatState(false, enemy);
}

/**
 * @brief Sets the unit into combat and triggers combat-entry side effects.
 *
 * @param PvP True for PvP combat rules.
 * @param enemy The enemy that caused combat.
 */
void Unit::SetInCombatState(bool PvP, Unit* enemy)
{
    // only alive units can be in combat
    if (!IsAlive())
    {
        return;
    }

    if (PvP)
    {
        m_CombatTimer = 5000;
    }

    bool wasOutOfCombat = !HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IN_COMBAT);

    SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IN_COMBAT);

    if (IsCharmed() || IsPet())
    {
        SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PET_IN_COMBAT);
    }

    // interrupt all delayed non-combat casts
    for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_MAX_SPELL; ++i)
    {
        if (Spell* spell = GetCurrentSpell(CurrentSpellTypes(i)))
        {
            if (Spells::CombatEntryInterrupts(IsNonCombatSpell(spell->m_spellInfo), spell->IsExecutedCurrently()))
            {
                InterruptSpell(CurrentSpellTypes(i), false);
            }
        }
    }

    if (getRace() == RACE_WORGEN && !IsInWorgenForm(true) && HasWorgenForm())
    {
        CastSpell(this, 97709, true);   // cast Altered Form
    }

    if (wasOutOfCombat)
    {
        EnteredCombat(enemy);
    }
}

/**
 * @brief Clears combat flags and combat-related state on the unit.
 */
void Unit::ClearInCombat()
{
    m_CombatTimer = 0;
    RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IN_COMBAT);

    if (IsCharmed() || IsPet())
    {
        RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PET_IN_COMBAT);
    }

    LeftCombat();
    UpdatePotionCooldown();
}

/**
 * @brief Clears combo point ownership references targeting this unit.
 */
void Unit::ClearComboPointHolders()
{
    while (!m_ComboPointHolders.empty())
    {
        uint32 lowguid = *m_ComboPointHolders.begin();

        Player* plr = sPlayerRegistry.Find(ObjectGuid(HIGHGUID_PLAYER, lowguid));
        if (plr && plr->GetComboTargetGuid() == GetObjectGuid())// recheck for safe
        {
            plr->ClearComboPoints();                         // remove also guid from m_ComboPointHolders;
        }
        else
        {
            m_ComboPointHolders.erase(lowguid);              // or remove manually
        }
    }
}

/**
 * @brief Clears all reactive timers and related aura states.
 */
void Unit::ClearAllReactives()
{
    for (int i = 0; i < MAX_REACTIVE; ++i)
    {
        m_reactiveTimer[i] = 0;
    }

    if (Auras().HasAuraState(AURA_STATE_DEFENSE))
    {
        Auras().ModifyAuraState(AURA_STATE_DEFENSE, false);
    }
    if (getClass() == CLASS_HUNTER && Auras().HasAuraState(AURA_STATE_HUNTER_PARRY))
    {
        Auras().ModifyAuraState(AURA_STATE_HUNTER_PARRY, false);
    }

    if (getClass() == CLASS_WARRIOR && GetTypeId() == TYPEID_PLAYER)
    {
        ClearComboPoints();
    }
}

/**
 * @brief Updates reactive ability timers and expires associated states.
 *
 * @param p_time The elapsed update time in milliseconds.
 */
void Unit::UpdateReactives(uint32 p_time)
{
    for (int i = 0; i < MAX_REACTIVE; ++i)
    {
        ReactiveType reactive = ReactiveType(i);

        if (!m_reactiveTimer[reactive])
        {
            continue;
        }

        if (m_reactiveTimer[reactive] <= p_time)
        {
            m_reactiveTimer[reactive] = 0;

            switch (reactive)
            {
                case REACTIVE_DEFENSE:
                    if (Auras().HasAuraState(AURA_STATE_DEFENSE))
                    {
                        Auras().ModifyAuraState(AURA_STATE_DEFENSE, false);
                    }
                    break;
                case REACTIVE_HUNTER_PARRY:
                    if (getClass() == CLASS_HUNTER && Auras().HasAuraState(AURA_STATE_HUNTER_PARRY))
                    {
                        Auras().ModifyAuraState(AURA_STATE_HUNTER_PARRY, false);
                    }
                    break;
                case REACTIVE_OVERPOWER:
                    if (getClass() == CLASS_WARRIOR && GetTypeId() == TYPEID_PLAYER)
                    {
                        ClearComboPoints();
                    }
                    break;
                default:
                    break;
            }
        }
        else
        {
            m_reactiveTimer[reactive] -= p_time;
        }
    }
}

/**
 * @brief Gets the attack power damage multiplier for an attack type.
 *
 * @param attType The attack type.
 * @param normalized True to use normalized weapon speed rules.
 * @return The attack power multiplier.
 */
float Unit::GetAPMultiplier(WeaponAttackType attType, bool normalized)
{
    uint32 const attackTime = GetAttackTime(attType);
    bool const isPlayer = GetTypeId() == TYPEID_PLAYER;

    bool hasWeapon = false;
    uint32 weaponInventoryType = 0;
    uint32 weaponSubClass = 0;
    if (normalized && isPlayer)
    {
        if (Item* Weapon = GetWeaponForAttack(attType, true, false))
        {
            hasWeapon = true;
            weaponInventoryType = Weapon->GetProto()->InventoryType;
            weaponSubClass = Weapon->GetProto()->SubClass;
        }
    }

    return Combat::APMultiplier(attackTime, isPlayer, normalized, hasWeapon,
                                weaponInventoryType, weaponSubClass);
}

/**
 * @brief Notifies AI and pets that the unit was attacked.
 *
 * @param attacker The attacking unit.
 */
void Unit::AttackedBy(Unit* attacker)
{
    // trigger AI reaction
    if (GetTypeId() == TYPEID_UNIT && AI())
    {
        AI()->AttackedBy(attacker);
    }

    // do not pet reaction for self inflicted damage (like environmental)
    if (attacker == this)
    {
        return;
    }

    // trigger pet AI reaction
    if (Unit* pet = _GetPet())
    {
        pet->AttackedBy(attacker);
    }
}

struct CombatStopWithPetsHelper
{
    explicit CombatStopWithPetsHelper(bool _includingCast) : includingCast(_includingCast) {}
    void operator()(Unit* unit) const { unit->CombatStop(includingCast); }
    bool includingCast;
};

/**
 * @brief Stops combat for the unit and all controlled pets or guardians.
 *
 * @param includingCast True to interrupt non-melee spells too.
 */
void Unit::CombatStopWithPets(bool includingCast)
{
    CombatStop(includingCast);
    CallForAllControlledUnits(CombatStopWithPetsHelper(includingCast), CONTROLLED_PET | CONTROLLED_GUARDIANS | CONTROLLED_CHARM);
}

struct IsAttackingPlayerHelper
{
    explicit IsAttackingPlayerHelper() {}
    bool operator()(Unit const* unit) const { return unit->isAttackingPlayer(); }
};

/**
 * @brief Checks whether the unit or any controlled unit is attacking a player.
 *
 * @return True if a player is being attacked; otherwise, false.
 */
bool Unit::isAttackingPlayer() const
{
    if (hasUnitState(UNIT_STAT_ATTACK_PLAYER))
    {
        return true;
    }

    return CheckAllControlledUnits(IsAttackingPlayerHelper(), CONTROLLED_PET | CONTROLLED_TOTEMS | CONTROLLED_GUARDIANS | CONTROLLED_CHARM);
}

struct StopAttackFactionHelper
{
    explicit StopAttackFactionHelper(uint32 _faction_id) : faction_id(_faction_id) {}
    void operator()(Unit* unit) const { unit->StopAttackFaction(faction_id); }
    uint32 faction_id;
};

/**
 * @brief Stops attacking units from a specific faction.
 *
 * @param faction_id The faction identifier to stop attacking.
 */
void Unit::StopAttackFaction(uint32 faction_id)
{
    if (Unit* victim = getVictim())
    {
        if (victim->getFactionTemplateEntry()->Faction == faction_id)
        {
            AttackStop();
            if (IsNonMeleeSpellCasted(false))
            {
                InterruptNonMeleeSpells(false);
            }

            // melee and ranged forced attack cancel
            if (GetTypeId() == TYPEID_PLAYER)
            {
                SendAttackSwingCancelAttack();
            }
        }
    }

    AttackerSet const& attackers = getAttackers();
    for (AttackerSet::const_iterator itr = attackers.begin(); itr != attackers.end();)
    {
        if ((*itr)->getFactionTemplateEntry()->Faction == faction_id)
        {
            (*itr)->AttackStop();
            itr = attackers.begin();
        }
        else
        {
            ++itr;
        }
    }

    GetHostileRefManager().deleteReferencesForFaction(faction_id);

    CallForAllControlledUnits(StopAttackFactionHelper(faction_id), CONTROLLED_PET | CONTROLLED_GUARDIANS | CONTROLLED_CHARM);
}
