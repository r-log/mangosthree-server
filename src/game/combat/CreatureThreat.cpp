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
 * @file CreatureThreat.cpp
 * @brief The threat methods only a creature runs: hostile-target selection, taunt
 *        application and fade-out, and the second-choice test of victim selection.
 */

#include "Utilities/Errors.h"
#include "entities/creature/Creature.h"
#include "entities/unit/Unit.h"
#include "entities/player/Player.h"
#include "ai/CreatureAI.h"
#include "spells/auras/SpellAuras.h"
#include "spells/SpellScriptQueries.h"
#include "maps/InstanceData.h"
#include "data/world/CreatureLinkingMgr.h"
#include "entities/motion/MotionMaster.h"
#include "maps/Map.h"
#include "maps/CreatureLinkingHolder.h"
#include "HostileRefManager.h"
#include "ThreatManager.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

//======================================================================

void Creature::TauntApply(Unit* taunter)
{
    MANGOS_ASSERT(GetTypeId() == TYPEID_UNIT);

    if (!taunter || taunter->isGameMaster())
    {
        return;
    }

    if (!Combat().CanHaveThreatList())
    {
        return;
    }

    Unit* target = getVictim();

    if (target && target == taunter)
    {
        return;
    }

    // Only attack taunter if this is a valid target
    if (!(Blocked(Motion::ReasonStunned) || IsFeigningDeath()) && !IsSecondChoiceTarget(taunter, true))
    {
        if (GetTargetGuid() || !target)
        {
            SetInFront(taunter);
        }

        if (AI())
        {
            AI()->AttackStart(taunter);
        }
    }

    Combat().GetThreatManager().tauntApply(taunter);
}

//======================================================================

void Creature::TauntFadeOut(Unit* taunter)
{
    MANGOS_ASSERT(GetTypeId() == TYPEID_UNIT);

    if (!taunter || taunter->isGameMaster())
    {
        return;
    }

    if (!Combat().CanHaveThreatList())
    {
        return;
    }

    Unit* target = getVictim();

    if (!target || target != taunter)
    {
        return;
    }

    if (Combat().GetThreatManager().isThreatListEmpty())
    {
        m_fixateTargetGuid.Clear();

        if (AI())
        {
            AI()->EnterEvadeMode();
        }

        if (InstanceData* mapInstance = GetInstanceData())
        {
            mapInstance->OnCreatureEvade(this);
        }

        if (m_isCreatureLinkingTrigger)
        {
            GetMap()->GetCreatureLinkingHolder()->DoCreatureLinkingEvent(LINKING_EVENT_EVADE, this);
        }

        return;
    }

    Combat().GetThreatManager().tauntFadeOut(taunter);
    target = Combat().GetThreatManager().getHostileTarget();

    if (target && target != taunter)
    {
        if (GetTargetGuid())
        {
            SetInFront(target);
        }

        if (AI())
        {
            AI()->AttackStart(target);
        }
    }
}

//======================================================================

bool Creature::SelectHostileTarget()
{
    // function provides main threat functionality
    // next-victim-selection algorithm and evade mode are called
    // threat list sorting etc.

    MANGOS_ASSERT(GetTypeId() == TYPEID_UNIT);

    if (!this->IsAlive())
    {
        return false;
    }

    // This function only useful once AI has been initialized
    if (!AI())
    {
        return false;
    }

    Unit* target = NULL;
    Unit* oldTarget = getVictim();

    // first check if we should fixate a target
    if (m_fixateTargetGuid)
    {
        if (oldTarget && oldTarget->GetObjectGuid() == m_fixateTargetGuid)
        {
            target = oldTarget;
        }
        else
        {
            Unit* pFixateTarget = GetMap()->GetUnit(m_fixateTargetGuid);
            if (pFixateTarget && pFixateTarget->IsAlive() && !IsSecondChoiceTarget(pFixateTarget, true))
            {
                target = pFixateTarget;
            }
        }
    }
    // then checking if we have some taunt on us
    if (!target)
    {
        const UnitAuras::AuraList& tauntAuras = Auras().GetAurasByType(SPELL_AURA_MOD_TAUNT);
        Unit* caster;

        // Find first available taunter target
        // Auras are pushed_back, last caster will be on the end
        for (UnitAuras::AuraList::const_reverse_iterator aura = tauntAuras.rbegin(); aura != tauntAuras.rend(); ++aura)
        {
            if ((caster = (*aura)->GetCaster()) && caster->Where().ShareFrame(this->Where()) &&
                caster->IsTargetableForAttack() && caster->isInAccessablePlaceFor(this) &&
                !IsSecondChoiceTarget(caster, true))
            {
                target = caster;
                break;
            }
        }
    }

    // No valid fixate target, taunt aura or taunt aura caster is dead, standard target selection
    if (!target && !Combat().GetThreatManager().isThreatListEmpty())
    {
        target = Combat().GetThreatManager().getHostileTarget();
    }

    if (target)
    {
        if (!(Blocked(Motion::ReasonStunned) || IsFeigningDeath()))
        {
            // PACIFIED creatures (training dummies, etc.) keep their spawn
            // orientation. PACIFIED already gates attack initiation, so visual
            // auto-facing here is purely cosmetic AND it falsifies the angle-of-
            // attack rules in RollMeleeOutcomeAgainst (the from-behind gate for
            // parry/block) for any player testing combat against the creature.
            if (!HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED))
            {
                SetInFront(target);
            }
            if (oldTarget != target)
            {
                AI()->AttackStart(target);
            }

            // check if currently selected target is reachable
            // NOTE: path alrteady generated from AttackStart()
            if (!GetMotionMaster()->IsReachable())
            {
                // remove all taunts
                Auras().RemoveSpellsCausingAura(SPELL_AURA_MOD_TAUNT);

                if (Combat().GetThreatManager().getThreatList().size() < 2)
                {
                    // only one target in list: keep trying and evade once the
                    // no-path grace timer expires (see Creature::Update)
                    SetCannotReachTarget(true);
                }
                else
                {
                    // remove unreachable target from our threat list
                    // next iteration we will select next possible target
                    Combat().GetHostileRefManager().deleteReference(target);
                    Combat().GetThreatManager().modifyThreatPercent(target, -101);

                    // remove target from current attacker, do not exit combat settings
                    Combat().AttackStop(true);

                    return false;
                }
            }
            else
            {
                SetCannotReachTarget(false);
            }
        }
        return true;
    }

    // no target but something prevent go to evade mode
    if (!IsInCombat() || Auras().HasAuraType(SPELL_AURA_MOD_TAUNT))
    {
        return false;
    }

    // last case when creature don't must go to evade mode:
    // it in combat but attacker not make any damage and not enter to aggro radius to have record in threat list
    // for example at owner command to pet attack some far away creature
    // Note: creature not have targeted movement generator but have attacker in this case
    // (what runs now: a chase masked by a fear or an effect still scans its attackers, as the
    // stack's top-based check did, instead of evading out from under the mask)
    if (GetMotionMaster()->ActiveKind() != Motion::Kind::Chase)
    {
        for (AttackerSet::const_iterator itr = m_attackers.begin(); itr != m_attackers.end(); ++itr)
        {
            if ((*itr)->Where().ShareFrame(this->Where()) && (*itr)->IsTargetableForAttack() && (*itr)->isInAccessablePlaceFor(this))
            {
                return false;
            }
        }
    }

    // enter in evade mode in other case
    m_fixateTargetGuid.Clear();
    AI()->EnterEvadeMode();

    if (InstanceData* mapInstance = GetInstanceData())
    {
        mapInstance->OnCreatureEvade(this);
    }

    if (m_isCreatureLinkingTrigger)
    {
        GetMap()->GetCreatureLinkingHolder()->DoCreatureLinkingEvent(LINKING_EVENT_EVADE, this);
    }

    return false;
}

//======================================================================

bool Creature::IsSecondChoiceTarget(Unit* pTarget, bool checkThreatArea) const
{
    MANGOS_ASSERT(pTarget);

    // a target held by a control that any damage breaks (a stun with one proc charge such as Repentance's and Gouge's,
    // a polymorph, a confuse) is a second choice, as one whose aura carries the damage interrupt flag already is
    return
        pTarget->Auras().IsImmunedToDamage(GetMeleeDamageSchoolMask()) ||
        pTarget->Auras().hasNegativeAuraWithInterruptFlag(AURA_INTERRUPT_FLAG_DAMAGE) ||
        Spells::HeldByControlDamageBreaks(*pTarget) ||
        (checkThreatArea && IsOutOfThreatArea(pTarget));
}
