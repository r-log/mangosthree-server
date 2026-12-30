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

#include <vector>
#include "Utilities/MathDefines.h"
#include "PetAI.h"
#include "Utilities/Errors.h"
#include "social/groups/Group.h"
#include "Log/Log.h"
#include "entities/creature/Pet.h"
#include "entities/player/Player.h"
#include "data/dbc/DBCStores.h"
#include "spells/pipeline/Spell.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "data/hooks/GameConfig.h"
#include "Utilities/Util.h"
#include "entities/motion/MotionMaster.h"
#include "PetAssist.h"
#include "spells/data/tables/SummonPetTables.h"
#include "data/records/CreatureRecords.h"
#include "entities/unit/CharmInfo.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitAuras.h"

/**
 * @brief Determines whether PetAI can control the given creature.
 *
 * @param creature The creature being evaluated.
 * @return The AI selection priority for pets.
 */
int PetAI::Permissible(const Creature* creature)
{
    if (creature->IsPet())
    {
        return PERMIT_BASE_SPECIAL;
    }

    return PERMIT_BASE_NO;
}

/**
 * @brief Initializes a pet AI instance.
 *
 * @param c The creature controlled by this AI.
 */
PetAI::PetAI(Creature* c) : CreatureAI(c), m_pet(ToPet(c)), i_tracker(TIME_INTERVAL_LOOK), inCombat(false),
    m_assistHeldMs(0)
{
    MANGOS_ASSERT(m_pet);
    m_AllySet.clear();
    UpdateAllies();
}

/**
 * @brief Handles units entering the pet's line of sight.
 *
 * Aggressive pets can automatically start attacking valid hostile targets.
 *
 * @param u The unit entering line of sight.
 */
void PetAI::MoveInLineOfSight(Unit* pWho)
{
    if (Unit* victim = m_creature->getVictim())
    {
        if (victim->IsAlive())
        {
            return;
        }
    }

    if (CharmInfo* charmInfo = m_creature->GetCharmInfo())
    {
        if (charmInfo->HasReactState(REACT_AGGRESSIVE)
            && !(m_pet->GetModeFlags() & PET_MODE_DISABLE_ACTIONS)
            && pWho && pWho->IsTargetableForAttack() && pWho->isInAccessablePlaceFor(m_creature)
            && (m_creature->IsHostileTo(pWho) || pWho->IsHostileTo(m_creature->GetCharmerOrOwner()))
            && InReach(*m_creature, *pWho, m_creature->GetAttackDistance(pWho))
            && m_creature->Where().HeightGapTo(pWho->Where()) <= CREATURE_Z_ATTACK_RANGE
            && HasLineOfSight(*m_creature, *pWho))
        {
            AttackStart(pWho);

            if (Unit* owner = m_creature->GetOwner())
            {
                owner->Combat().SetInCombatState(true, pWho);
            }
        }
    }
}

/**
 * @brief Starts pet combat against a target.
 *
 * @param u The unit to attack.
 */
void PetAI::AttackStart(Unit* u)
{
    if (!u || (m_pet->getPetType() == MINI_PET))
    {
        return;
    }

    // a new victim, by the owner's command or the pet's own choice, ends a pending Assist switch
    if (u != m_creature->getVictim())
    {
        ClearAssistCandidate();
    }

    if (m_creature->Combat().Attack(u, true))
    {
        // TMGs call CreatureRelocation which via MoveInLineOfSight can call this function
        // thus with the following clear the original TMG gets invalidated and crash, doh
        // hope it doesn't start to leak memory without this :-/
        // i_pet->Clear();
        if (!m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE))
        {
            HandleMovementOnAttackStart(u);
        }

        inCombat = true;
    }
}

/**
 * @brief Handles pet evade mode.
 */
void PetAI::EnterEvadeMode()
{
}

/**
 * @brief Checks whether a unit is visible to the pet.
 *
 * @param pl The unit to test for visibility.
 * @return true if the unit is visible; otherwise, false.
 */
bool PetAI::IsVisible(Unit* pl) const
{
    return _isVisible(pl);
}

/**
 * @brief Checks whether the current attack should stop.
 *
 * @return true if the pet should stop attacking; otherwise, false.
 */
bool PetAI::_needToStop() const
{
    // This is needed for charmed creatures, as once their target was reset other effects can trigger threat
    if (m_creature->IsCharmed() && m_creature->getVictim() == m_creature->GetCharmer())
    {
        return true;
    }

    Unit* victim = m_creature->getVictim();
    if (!victim)
    {
        return true;
    }

    return !victim->IsTargetableForAttack();
}

/**
 * @brief Stops the current pet attack and enters a short loiter period.
 */
void PetAI::_stopAttack()
{
    inCombat = false;

    Unit* owner = m_creature->GetCharmerOrOwner();

    if (owner && m_creature->GetCharmInfo() && m_creature->GetCharmInfo()->HasCommandState(COMMAND_FOLLOW))
    {
        m_creature->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, PET_FOLLOW_ANGLE);
    }
    else
    {
        m_creature->GetMotionMaster()->Clear(false);
        m_creature->GetMotionMaster()->MoveIdle();
    }
    m_creature->Combat().AttackStop();
}

/**
 * @brief Updates pet combat, movement, and autocast behavior.
 *
 * @param diff The elapsed time since the last update in milliseconds.
 */
void PetAI::UpdateAI(const uint32 diff)
{
    if (!m_creature->IsAlive())
    {
        return;
    }

    Unit* owner = m_creature->GetCharmerOrOwner();
    Unit* victim = NULL;

    if (!m_assistCandidate.IsEmpty())
    {
        UpdateAssist(diff);
    }

    if (!m_pet->isControlled())
    {
        UpdateTaunt();
    }

    // Creature pets and guardians will always look in threat list for victim
    if (!(m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE)
        || (m_pet->GetModeFlags() & PET_MODE_DISABLE_ACTIONS)))
        victim = m_creature->getVictim();

    if (m_updateAlliesTimer <= diff)
        // UpdateAllies self set update timer
    {
        UpdateAllies();
    }
    else
    {
        m_updateAlliesTimer -= diff;
    }

    if (inCombat && !victim)
    {
        m_creature->Combat().AttackStop(true);
        inCombat = false;
    }

    if (m_pet->GetIsRetreating())
    {
        if (!owner)
        {
            return;
        }

        if (!InReach(*owner, *m_creature, (PET_FOLLOW_DIST * 2)))
        {
            if (!m_creature->FollowLatched())
            {
                m_creature->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, PET_FOLLOW_ANGLE);
            }

            return;
        }
        else
        {
            m_pet->SetIsRetreating();
        }
    }
    else if (m_pet->GetSpellOpener() != 0) // have opener stored
    {
        uint32 minRange = m_pet->GetSpellOpenerMinRange();

        if (!(victim = m_creature->getVictim())
            || (minRange != 0 && InReach(*m_creature, *victim, minRange)))
            m_pet->SetSpellOpener();
        else if (InReach(*m_creature, *victim, m_pet->GetSpellOpenerMaxRange())
                && HasLineOfSight(*m_creature, *victim))
        {
            // stop moving
            m_creature->GetMotionMaster()->ClearMovingLatches();

            // auto turn to target
            m_creature->SetInFront(victim);

            if (Player* victimPlayer = victim->ToPlayer())
            {
                m_creature->SendCreateUpdateToPlayer(victimPlayer);
            }

            if (Player* ownerPlayer = owner ? owner->ToPlayer() : NULL)
            {
                m_creature->SendCreateUpdateToPlayer(ownerPlayer);
            }

            uint32 spell_id = m_pet->GetSpellOpener();
            SpellEntry const* spellInfo = sSpellStore.LookupEntry(spell_id);

            Spell* spell = new Spell(m_creature, spellInfo, false);

            SpellCastResult result = spell->CheckPetCast(victim);

            if (result == SPELL_CAST_OK)
            {
                m_creature->AddCreatureSpellCooldown(spell_id);
                spell->SpellStart(&(spell->m_targets));
            }
            else
            {
                delete spell;
            }

            m_pet->SetSpellOpener();
        }
        else
        {
            return;
        }
    }
    // Autocast (casted only in combat or persistent spells in any state)
    else if (!m_creature->Casting().IsNonMeleeSpellCasted(false))
    {
        typedef std::vector<std::pair<Unit*, Spell*> > TargetSpellList;
        TargetSpellList targetSpellStore;

        for (uint8 i = 0; i < m_creature->GetPetAutoSpellSize(); ++i)
        {
            uint32 spellID = m_creature->GetPetAutoSpellOnPos(i);
            if (!spellID)
            {
                continue;
            }

            SpellEntry const* spellInfo = sSpellStore.LookupEntry(spellID);
            if (!spellInfo)
            {
                continue;
            }

            if (m_creature->GetCharmInfo() && m_creature->GetCharmInfo()->GetGlobalCooldownMgr().HasGlobalCooldown(spellInfo))
            {
                continue;
            }

            // ignore some combinations of combat state and combat/noncombat spells
            if (!inCombat)
            {
                // ignore attacking spells, and allow only self/around spells
                if (!IsPositiveSpell(spellInfo->ID))
                {
                    continue;
                }

                // non combat spells allowed
                // only pet spells have IsNonCombatSpell and not fit this reqs:
                // Consume Shadows, Lesser Invisibility, so ignore checks for its
                if (!IsNonCombatSpell(spellInfo))
                {
                    int32 duration = GetSpellDuration(spellInfo);
                    SpellPowerEntry const* spellPower = spellInfo->GetSpellPower();
                    if (spellPower && (spellPower->ManaCost || spellPower->PowerCost || spellPower->ManaPerSecond) && duration > 0)
                    {
                        continue;
                    }

                    // allow only spell without cooldown > duration
                    int32 cooldown = GetSpellRecoveryTime(spellInfo);

                    // allow only spell not on cooldown
                    if (cooldown != 0 && duration < cooldown)
                    {
                        continue;
                    }
                }
            }
            // just ignore non-combat spells
            else if (IsNonCombatSpell(spellInfo))
            {
                continue;
            }

            Spell* spell = new Spell(m_creature, spellInfo, false);

            if (inCombat && !m_creature->FollowLatched() && spell->CanAutoCast(victim))
            {
                targetSpellStore.push_back(TargetSpellList::value_type(victim, spell));
                continue;
            }
            else
            {
                bool spellUsed = false;
                for (GuidSet::const_iterator tar = m_AllySet.begin(); tar != m_AllySet.end(); ++tar)
                {
                    Unit* Target = m_creature->GetMap()->GetUnit(*tar);

                    // only buff targets that are in combat, unless the spell can only be cast while out of combat
                    if (!Target)
                    {
                        continue;
                    }

                    if (spell->CanAutoCast(Target))
                    {
                        targetSpellStore.push_back(TargetSpellList::value_type(Target, spell));
                        spellUsed = true;
                        break;
                    }
                }
                if (!spellUsed)
                {
                    delete spell;
                }
            }
        }

        // found units to cast on to
        if (!targetSpellStore.empty())
        {
            uint32 index = urand(0, targetSpellStore.size() - 1);

            Spell* spell  = targetSpellStore[index].second;
            Unit*  target = targetSpellStore[index].first;

            targetSpellStore.erase(targetSpellStore.begin() + index);

            SpellCastTargets targets;
            targets.setUnitTarget(target);

            if (!m_creature->Where().HasInArc(target->Where(), M_PI_F))
            {
                m_creature->SetInFront(target);
                if (Player* targetPlayer = target->ToPlayer())
                {
                    m_creature->SendCreateUpdateToPlayer(targetPlayer);
                }

                if (Player* ownerPlayer = owner ? owner->ToPlayer() : NULL)
                {
                    m_creature->SendCreateUpdateToPlayer(ownerPlayer);
                }
            }

            m_creature->AddCreatureSpellCooldown(spell->m_spellInfo->ID);

            spell->SpellStart(&targets);
        }

        // deleted cached Spell objects
        for (TargetSpellList::const_iterator itr = targetSpellStore.begin(); itr != targetSpellStore.end(); ++itr)
        {
            delete itr->second;
        }
    }

    // Guardians will always look in threat list for victim
    if (!m_pet->isControlled())
    {
        m_creature->SelectHostileTarget();
    }

    if (!(m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE)
        || (m_pet->GetModeFlags() & PET_MODE_DISABLE_ACTIONS)))
        victim = m_creature->getVictim();

    // Stop here if casting spell (No melee and no movement)
    if (m_creature->Casting().IsNonMeleeSpellCasted(false))
    {
        return;
    }

    if (victim)
    {
        // i_pet.getVictim() can't be used for check in case stop fighting, i_pet.getVictim() clear at Unit death etc.
        // This is needed for charmed creatures, as once their target was reset other effects can trigger threat
        if ((m_creature->IsCharmed() && victim == m_creature->GetCharmer()) || !victim->IsTargetableForAttack())
        {
            DEBUG_FILTER_LOG(LOG_FILTER_AI_AND_MOVEGENSS, "PetAI (guid = %u) is stopping attack.", m_creature->GetGUIDLow());
            m_creature->Combat().CombatStop();
            inCombat = false;

            return;
        }

        // if pet misses its target, it will also be the first in threat list
        if (!(m_creature->GetCreatureInfo()->ExtraFlags & CREATURE_FLAG_EXTRA_NO_MELEE)
            && InMeleeReach(*m_creature, *victim))
        {
            if (!m_creature->Where().HasInArc(victim->Where(), 2 * M_PI_F / 3))
            {
                m_creature->SetInFront(victim);
                if (Player* victimPlayer = victim->ToPlayer())
                {
                    m_creature->SendCreateUpdateToPlayer(victimPlayer);
                }

                if (Player* ownerPlayer = owner ? owner->ToPlayer() : NULL)
                {
                    m_creature->SendCreateUpdateToPlayer(ownerPlayer);
                }
            }

            if (DoMeleeAttackIfReady())
            {
                victim->Combat().AddThreat(m_creature);
            }
        }
        else if (!(m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE)
            || !m_creature->IsStopped()
            || m_creature->GetMotionMaster()->ActiveKind() == Motion::Kind::Effect))    // a chase would end its jump
            AttackStart(victim);
    }
    else if (owner)
    {
        CharmInfo* charmInfo = m_creature->GetCharmInfo();

        // an Aggressive pet takes the owner's victim first; a Defensive or Assist one only what attacks him
        // a pet on its way to the point it was sent to goes there first
        bool const sentOn = charmInfo && charmInfo->HasCommandState(COMMAND_STAY) &&
                            m_creature->GetMotionMaster()->ActiveKind() == Motion::Kind::Point && !m_creature->IsStopped();
        if (owner->IsInCombat() && !sentOn && !(m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE)
            || (charmInfo && charmInfo->HasReactState(REACT_PASSIVE))))
            AttackStart(charmInfo && !charmInfo->HasReactState(REACT_AGGRESSIVE) ? Pets::OwnerAttacker(*owner)
                                                                                  : owner->getAttackerForHelper());
        else if (!m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE))
        {
            if (charmInfo && charmInfo->HasCommandState(COMMAND_STAY))
            {
                //if stay command is set but we dont have stay pos set then we need to establish current pos as stay position
                if (!m_pet->IsStayPosSet())
                {
                    m_pet->SetStayPosition(true);
                }

                float stayPosX = m_pet->GetStayPosX();
                float stayPosY = m_pet->GetStayPosY();
                float stayPosZ = m_pet->GetStayPosZ();

                if (m_creature->Where().X() == stayPosX
                    && m_creature->Where().Y() == stayPosY
                    && m_creature->Where().Z() == stayPosZ)
                {
                    float StayPosO = m_pet->GetStayPosO();

                    if (!m_creature->IsStopped())
                    {
                        m_creature->GetMotionMaster()->Clear(false);
                        m_creature->GetMotionMaster()->MoveIdle();
                    }
                    else if (m_creature->Where().Facing() != StayPosO)
                    {
                        m_creature->Place().Face(StayPosO);
                    }
                }
                else if (m_creature->IsStopped() || m_creature->GetMotionMaster()->ActiveKind() != Motion::Kind::Point)
                {
                    m_pet->GetMotionMaster()->MovePoint(0, stayPosX, stayPosY, stayPosZ, true);
                }
            }
            else if (m_creature->FollowLatched())
            {
                if (InReach(*owner, *m_creature, PET_FOLLOW_DIST))
                {
                    m_creature->GetMotionMaster()->Clear(false);
                    m_creature->GetMotionMaster()->MoveIdle();
                }
            }
            else if (charmInfo && charmInfo->HasCommandState(COMMAND_FOLLOW)
                && !InReach(*owner, *m_creature, (PET_FOLLOW_DIST * 2)))
                m_creature->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, PET_FOLLOW_ANGLE);
        }
    }
}

void PetAI::MovementInform(Motion::Kind kind, uint32 id)
{
    CharmInfo* charmInfo = m_creature->GetCharmInfo();
    if (kind == Motion::Kind::Point && id == 0 && charmInfo && charmInfo->HasCommandState(COMMAND_STAY) &&
        m_pet->IsStayPosSet())
    {
        m_pet->SetStayPosition(m_creature->Where().X(), m_creature->Where().Y(), m_creature->Where().Z(),
                               m_pet->GetStayPosO());
    }
}

/**
 * @brief Checks whether a unit is visible to the pet for guard-range logic.
 *
 * @param u The unit to evaluate.
 * @return true if the unit is visible to the pet; otherwise false.
 */
bool PetAI::_isVisible(Unit* u) const
{
    return m_creature->Where().WithinDist(u->Where(), sGameConfig.getConfig(CONFIG_FLOAT_SIGHT_GUARDER))
           && u->IsVisibleForOrDetect(m_creature, m_creature, true);
}

/**
 * @brief Refreshes the cached ally set used for group-aware pet support logic.
 */
void PetAI::UpdateAllies()
{
    Unit* owner = m_creature->GetCharmerOrOwner();
    Group* pGroup = NULL;

    m_updateAlliesTimer = 10 * IN_MILLISECONDS;             // update friendly targets every 10 seconds, lesser checks increase performance

    if (!owner)
    {
        return;
    }

    Player* ownerPlayer = owner->ToPlayer();
    if (ownerPlayer)
    {
        pGroup = ownerPlayer->GetGroup();
    }

    // only pet and owner/not in group->ok
    if (m_AllySet.size() == 2 && !pGroup)
    {
        return;
    }
    // owner is in group; group members filled in already (no raid -> subgroupcount = whole count)
    if (pGroup && !pGroup->isRaidGroup() && m_AllySet.size() == (pGroup->GetMembersCount() + 2))
    {
        return;
    }

    m_AllySet.clear();
    m_AllySet.insert(m_creature->GetObjectGuid());
    if (pGroup)                                             // add group
    {
        for (GroupReference* itr = pGroup->GetFirstMember(); itr != NULL; itr = itr->next())
        {
            Player* target = itr->getSource();
            if (!target || !pGroup->SameSubGroup(ownerPlayer, target))
            {
                continue;
            }

            if (target->GetObjectGuid() == owner->GetObjectGuid())
            {
                continue;
            }

            m_AllySet.insert(target->GetObjectGuid());
        }
    }
    else                                                    // remove group
    {
        m_AllySet.insert(owner->GetObjectGuid());
    }
}

void PetAI::UpdateTaunt()
{
    bool const taunted = m_creature->Auras().HasAuraType(SPELL_AURA_MOD_TAUNT);
    if (taunted && !m_taunted)
    {
        Unit* current = m_creature->getVictim();
        m_beforeTaunt = current ? current->GetObjectGuid() : ObjectGuid();
    }

    m_creature->SelectHostileTarget();

    if (!taunted && m_taunted)
    {
        Unit* target = m_creature->GetMap()->GetUnit(m_beforeTaunt);
        if (!target || !target->IsAlive() || !target->IsTargetableForAttack())
        {
            Unit* owner = m_creature->GetCharmerOrOwner();
            target = owner ? owner->getAttackerForHelper() : NULL;
        }
        if (target && target != m_creature->getVictim())
        {
            AttackStart(target);
        }
    }
    m_taunted = taunted;
}

/**
 * @brief Follows the owner's attack in the Assist stance.
 *
 * A pet with no victim attacks the unit at once. A pet whose victim it is drops the pending switch. Any other unit
 * becomes the candidate the pet switches to once the owner has attacked it for PET_ASSIST_SWITCH_MS (UpdateAssist),
 * its time counted from now; the same candidate again keeps its time. A pet in another stance, retreating, with its
 * actions disabled or passive by its flags, does nothing.
 *
 * @param victim The unit the owner attacked.
 */
void PetAI::OwnerAttacked(Unit* victim)
{
    CharmInfo* charmInfo = m_creature->GetCharmInfo();
    if (!victim || !charmInfo || !charmInfo->HasReactState(REACT_ASSIST) || m_pet->GetIsRetreating()
        || (m_pet->GetModeFlags() & PET_MODE_DISABLE_ACTIONS)
        || m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE))
    {
        return;
    }

    Unit* current = m_creature->getVictim();
    if (current && current->IsAlive() && Spells::StaysOnItsTarget(m_creature->GetUInt32Value(UNIT_CREATED_BY_SPELL)))
    {
        return;
    }

    if (!current)
    {
        AttackStart(victim);
    }
    else if (current == victim)
    {
        ClearAssistCandidate();
    }
    else if (m_assistCandidate != victim->GetObjectGuid())
    {
        m_assistCandidate = victim->GetObjectGuid();
        m_assistFormer = current->GetObjectGuid();
        m_assistHeldMs = 0;
    }
}

/**
 * @brief Counts the time the owner has attacked the Assist candidate and switches to it when that time is due, or at
 * once when the pet's own target has died.
 *
 * The candidate is dropped when it is gone, dead or no longer attackable, when the pet has left the Assist stance or
 * comes back on Follow, or when it was told to leave a target that still lives.
 *
 * @param diff The elapsed time since the last update in milliseconds.
 */
void PetAI::UpdateAssist(uint32 diff)
{
    CharmInfo* charmInfo = m_creature->GetCharmInfo();
    Unit* candidate = m_creature->GetMap()->GetUnit(m_assistCandidate);
    if (!candidate || !candidate->IsAlive() || !candidate->IsTargetableForAttack() || !charmInfo
        || !charmInfo->HasReactState(REACT_ASSIST) || m_pet->GetIsRetreating()
        || (!m_creature->getVictim() && !Pets::AssistTargetFell(*m_creature, m_assistFormer)))
    {
        ClearAssistCandidate();
        return;
    }

    if (!m_creature->getVictim())
    {
        AttackStart(candidate);
        return;
    }

    m_assistHeldMs += diff;
    if (Pets::AssistSwitchDue(m_assistHeldMs, Pets::PET_ASSIST_SWITCH_MS))
    {
        AttackStart(candidate);
    }
}

/**
 * @brief Drops the pending Assist switch.
 */
void PetAI::ClearAssistCandidate()
{
    m_assistCandidate.Clear();
    m_assistFormer.Clear();
    m_assistHeldMs = 0;
}

/**
 * @brief Reacts to an incoming attacker according to the pet's command and react states.
 *
 * @param attacker The unit that attacked the pet.
 */
void PetAI::AttackedBy(Unit* attacker)
{
    // when attacked, fight back if no victim unless we have a charm state set to passive
    if (!(m_creature->getVictim() || m_pet->GetIsRetreating() == true)
        && !(m_creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE)
        || (m_creature->GetCharmInfo() && m_creature->GetCharmInfo()->HasReactState(REACT_PASSIVE))))
    {
        AttackStart(attacker);
    }
}
