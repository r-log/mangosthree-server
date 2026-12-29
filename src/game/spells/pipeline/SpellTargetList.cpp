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

#include <cmath>
#include "spells/pipeline/Spell.h"
#include "spells/SpellScriptQueries.h"
#include "spells/pipeline/TargetingRules.h"
#include "combat/Rage.h"
#include "Database/DatabaseEnv.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/data/tables/ProcTables.h"
#include "spells/data/tables/TargetingTables.h"
#include "entities/player/Player.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/object/ObjectLookup.h"
#include "Utilities/Singleton.h"
#include "data/dbc/SharedDefines.h"
#include "Utilities/Util.h"
#include "data/dbc/DB2Stores.h"
#include "data/world/DisableMgr.h"
#include "maps/Map.h"
#include "entities/unit/UnitCombat.h"
#include "maps/grid/GridDefines.h"
#include "movement/MoveSpline.h"

namespace
{
    /// A moving creature's placement trails its spline: an area spell centres on where the spline has it now.
    void CatchUpWithSpline(WorldObject* caster)
    {
        if (caster->GetTypeId() != TYPEID_UNIT || !caster->IsInWorld())
        {
            return;
        }
        Unit* unit = static_cast<Unit*>(caster);
        if (unit->movespline->Finalized() || unit->IsBoarded())
        {
            return;
        }
        Movement::Location const live = unit->movespline->ComputePosition();
        // A cast can come from inside a grid visit, where a change of cell would break the list being walked.
        if (MaNGOS::ComputeCellPair(live.x, live.y) == MaNGOS::ComputeCellPair(unit->Where().X(), unit->Where().Y()))
        {
            unit->SetPosition(live.x, live.y, live.z, live.orientation);
        }
    }
}

/**
 * @brief Builds the spell target lists for each active effect.
 */
void Spell::FillTargetMap()
{
    // TODO: ADD the correct target FILLS!!!!!!

    if (IsAreaOfEffectSpell(m_spellInfo))
    {
        CatchUpWithSpline(m_caster);
    }

    UnitList tmpUnitLists[MAX_EFFECT_INDEX];                // Stores the temporary Target Lists for each effect
    uint8 effToIndex[MAX_EFFECT_INDEX] = {0, 1, 2};         // Helper array, to link to another tmpUnitList, if the targets for both effects match
    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* spellEffect = m_spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (!spellEffect)
        {
            continue;
        }

        // not call for empty effect.
        // Also some spells use not used effect targets for store targets for dummy effect in triggered spells
        if (spellEffect->Effect == SPELL_EFFECT_NONE)
        {
            continue;
        }

        // targets for TARGET_SCRIPT_COORDINATES (A) and TARGET_SCRIPT
        // for TARGET_FOCUS_OR_SCRIPTED_GAMEOBJECT (A) all is checked in Spell::CheckCast and in Spell::CheckItem
        // filled in Spell::CheckCast call
        if (spellEffect->ImplicitTarget_0 == TARGET_SCRIPT_COORDINATES ||
            spellEffect->ImplicitTarget_0 == TARGET_FOCUS_OR_SCRIPTED_GAMEOBJECT ||
            (spellEffect->ImplicitTarget_0 == TARGET_SCRIPT && spellEffect->ImplicitTarget_1 != TARGET_SELF) ||
            (spellEffect->ImplicitTarget_1 == TARGET_SCRIPT && spellEffect->ImplicitTarget_0 != TARGET_SELF))
            continue;

        // TODO: find a way so this is not needed?
        // for area auras always add caster as target (needed for totems for example)
        if (IsAreaAuraEffect(spellEffect->Effect))
        {
            AddUnitTarget(m_caster, SpellEffectIndex(i));
        }

        // no double fill for same targets
        for (int j = 0; j < i; ++j)
        {
            SpellEffectEntry const* spellEffect1 = m_spellInfo->GetSpellEffect(SpellEffectIndex(j));
            if (!spellEffect1)
            {
                continue;
            }

            // Check if same target, but handle i.e. AreaAuras different
            if (spellEffect->ImplicitTarget_0 == spellEffect1->ImplicitTarget_0 && spellEffect->ImplicitTarget_1 == spellEffect1->ImplicitTarget_1
                && spellEffect1->Effect != SPELL_EFFECT_NONE
                && !IsAreaAuraEffect(spellEffect->Effect) && !IsAreaAuraEffect(spellEffect1->Effect))
                // Add further conditions here if required
            {
                effToIndex[i] = j;                          // effect i has same targeting list as effect j
                break;
            }
        }

        if (effToIndex[i] == i)                             // New target combination
        {
            // TargetA/TargetB dependent from each other, we not switch to full support this dependences
            // but need it support in some know cases
            switch(spellEffect->ImplicitTarget_0)
            {
                case TARGET_NONE:
                    switch(spellEffect->ImplicitTarget_1)
                    {
                        case TARGET_NONE:
                            if (m_caster->GetObjectGuid().IsPet())
                            {
                                SetTargetMap(SpellEffectIndex(i), TARGET_SELF, tmpUnitLists[i /*==effToIndex[i]*/]);
                            }
                            else
                            {
                                SetTargetMap(SpellEffectIndex(i), TARGET_EFFECT_SELECT, tmpUnitLists[i /*==effToIndex[i]*/]);
                            }
                            break;
                        default:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                    }
                    break;
                case TARGET_SELF:
                    switch(spellEffect->ImplicitTarget_1)
                    {
                        case TARGET_NONE:                   // Fill Target based on A only
                        case TARGET_EFFECT_SELECT:
                        case TARGET_SCRIPT:                 // B-target only used with CheckCast here
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                        case TARGET_AREAEFFECT_INSTANT:         // use B case that not dependent from from A in fact
                            if ((m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION) == 0)
                            {
                                m_targets.setDestination(m_caster->Where().X(), m_caster->Where().Y(), m_caster->Where().Z());
                            }
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                        case TARGET_BEHIND_VICTIM:              // use B case that not dependent from from A in fact
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                        default:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                    }
                    break;
                case TARGET_EFFECT_SELECT:
                    switch(spellEffect->ImplicitTarget_1)
                    {
                        case TARGET_NONE:
                        case TARGET_EFFECT_SELECT:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                        // dest point setup required
                        case TARGET_AREAEFFECT_INSTANT:
                        case TARGET_AREAEFFECT_CUSTOM:
                        case TARGET_ALL_ENEMY_IN_AREA:
                        case TARGET_ALL_ENEMY_IN_AREA_INSTANT:
                        case TARGET_ALL_ENEMY_IN_AREA_CHANNELED:
                        case TARGET_ALL_FRIENDLY_UNITS_IN_AREA:
                        case TARGET_AREAEFFECT_GO_AROUND_DEST:
                        case TARGET_RANDOM_NEARBY_DEST:
                            // triggered spells get dest point from default target set, ignore it
                            if (!(m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION) || m_IsTriggeredSpell)
                                if (WorldObject* castObject = GetCastingObject())
                                {
                                    m_targets.setDestination(castObject->Where().X(), castObject->Where().Y(), castObject->Where().Z());
                                }
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                        // target pre-selection required
                        case TARGET_INNKEEPER_COORDINATES:
                        case TARGET_TABLE_X_Y_Z_COORDINATES:
                        case TARGET_CASTER_COORDINATES:
                        case TARGET_SCRIPT_COORDINATES:
                        case TARGET_CURRENT_ENEMY_COORDINATES:
                        case TARGET_DUELVSPLAYER_COORDINATES:
                        case TARGET_DYNAMIC_OBJECT_COORDINATES:
                        case TARGET_POINT_AT_NORTH:
                        case TARGET_POINT_AT_SOUTH:
                        case TARGET_POINT_AT_EAST:
                        case TARGET_POINT_AT_WEST:
                        case TARGET_POINT_AT_NE:
                        case TARGET_POINT_AT_NW:
                        case TARGET_POINT_AT_SE:
                        case TARGET_POINT_AT_SW:
                            // need some target for processing
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                        default:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                    }
                    break;
                case TARGET_CASTER_COORDINATES:
                    switch(spellEffect->ImplicitTarget_1)
                    {
                        case TARGET_ALL_ENEMY_IN_AREA:
                            // Note: this hack with search required until GO casting not implemented
                            // environment damage spells already have around enemies targeting but this not help in case nonexistent GO casting support
                            // currently each enemy selected explicitly and self cast damage
                            if (spellEffect->Effect == SPELL_EFFECT_ENVIRONMENTAL_DAMAGE)
                            {
                                if (m_targets.getUnitTarget())
                                {
                                    tmpUnitLists[i /*==effToIndex[i]*/].push_back(m_targets.getUnitTarget());
                                }
                            }
                            else
                            {
                                SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                                SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            }
                            break;
                        case 0:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                            tmpUnitLists[i /*==effToIndex[i]*/].push_back(m_caster);
                            break;
                        default:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                    }
                    break;
                case TARGET_TABLE_X_Y_Z_COORDINATES:
                    switch(spellEffect->ImplicitTarget_1)
                    {
                        case 0:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);


                        // need some target for processing
                            SetTargetMap(SpellEffectIndex(i), TARGET_EFFECT_SELECT, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                        case TARGET_AREAEFFECT_INSTANT:         // All 17/7 pairs used for dest teleportation, A processed in effect code
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                        default:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                    }
                    break;
                    case TARGET_SELF2:
                    switch(spellEffect->ImplicitTarget_1)
                    {
                        case TARGET_NONE:
                        case TARGET_EFFECT_SELECT:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                        case TARGET_AREAEFFECT_CUSTOM:
                            // a triggered cast aimed at a unit has that unit's place for its point, ignore it unless kept
                            if (Spells::AreaFallsOnCaster((m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION) != 0,
                                                          m_IsTriggeredSpell, m_targets.getUnitTarget() != NULL,
                                                          m_spellInfo->ID))
                                if (WorldObject* castObject = GetCastingObject())
                                {
                                    m_targets.setDestination(castObject->Where().X(), castObject->Where().Y(), castObject->Where().Z());
                                }
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                        // most A/B target pairs is self->negative and not expect adding caster to target list
                        default:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                    }
                    break;
                case TARGET_DUELVSPLAYER_COORDINATES:
                    switch(spellEffect->ImplicitTarget_1)
                    {
                        case TARGET_NONE:
                        case TARGET_EFFECT_SELECT:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                            if (Unit* currentTarget = m_targets.getUnitTarget())
                            {
                                tmpUnitLists[i /*==effToIndex[i]*/].push_back(currentTarget);
                            }
                            break;
                        default:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                    }
                    break;
                case TARGET_SCRIPT:
                    switch (spellEffect->ImplicitTarget_1)
                    {
                        case TARGET_SELF:
                            // Fill target based on B only, A is only used with CheckCast here.
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                        default:
                            break;
                    }
                    break;
                default:
                    switch(spellEffect->ImplicitTarget_1)
                    {
                        case 0:
                        case TARGET_EFFECT_SELECT:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                        case TARGET_SCRIPT_COORDINATES:         // B case filled in CheckCast but we need fill unit list base at A case
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                           break;
                        default:
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_0, tmpUnitLists[i /*==effToIndex[i]*/]);
                            SetTargetMap(SpellEffectIndex(i), spellEffect->ImplicitTarget_1, tmpUnitLists[i /*==effToIndex[i]*/]);
                            break;
                    }
                    break;
            }
        }

        if (Player* me = m_caster->ToPlayer())
        {
            for (UnitList::const_iterator itr = tmpUnitLists[effToIndex[i]].begin(); itr != tmpUnitLists[effToIndex[i]].end(); ++itr)
            {
                Player* targetOwner = (*itr)->GetCharmerOrOwnerPlayerOrPlayerItself();
                if (targetOwner && targetOwner != me && targetOwner->IsPvP() && !me->IsInDuelWith(targetOwner))
                {
                    me->UpdatePvP(true);
                    me->Auras().RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_ENTER_PVP_COMBAT);
                    break;
                }
            }
        }

        for (UnitList::iterator itr = tmpUnitLists[effToIndex[i]].begin(); itr != tmpUnitLists[effToIndex[i]].end();)
        {
            if (!CheckTarget(*itr, SpellEffectIndex(i)))
            {
                itr = tmpUnitLists[effToIndex[i]].erase(itr);
                continue;
            }
            else
            {
                ++itr;
            }
        }

        for (UnitList::const_iterator iunit = tmpUnitLists[effToIndex[i]].begin(); iunit != tmpUnitLists[effToIndex[i]].end(); ++iunit)
        {
            AddUnitTarget((*iunit), SpellEffectIndex(i));
        }
    }
}

/**
 * @brief Prepares proc-trigger metadata for the current spell cast.
 */
void Spell::prepareDataForTriggerSystem()
{
    //==========================================================================================
    // Now fill data for trigger system, need know:
    // an spell trigger another or not ( m_canTrigger )
    // Create base triggers flags for Attacker and Victim ( m_procAttacker and  m_procVictim)
    //==========================================================================================
    // Fill flag can spell trigger or not
    // TODO: possible exist spell attribute for this
    m_canTrigger = false;

    if (m_CastItem)
    {
        m_canTrigger = false;                               // Do not trigger from item cast spell
    }
    else if (!m_IsTriggeredSpell)
    {
        m_canTrigger = true;                                // Normal cast - can trigger
    }
    else if (!m_triggeredByAuraSpell && !Spells::CastStartsNoProcs(m_spellInfo->ID))
    {
        m_canTrigger = true;                                // Triggered from SPELL_EFFECT_TRIGGER_SPELL - can trigger
    }

    // A cast an aura triggered that the table names starts the procs of the unit it is cast for and of the units it
    // hits, as that unit's own cast does
    if (!m_canTrigger && !m_CastItem && TriggeredCastStartsProcs(m_spellInfo->ID))
    {
        m_canTrigger = true;
    }

    // Arcane Missiles, Blizzard, Clearcasting's triggers and Replenish Mana (cast from a mana gem), the priest's Mind
    // Flay, Pain and Suffering, Penance bolts and Holy Word: Serenity (and the creatures' Mind Flays, Mind Sears and
    // beams), the paladin's judgements, Holy Shock's triggers and Consecration's tick, and the rogue's poisons start
    // procs when an aura, a spell or an item cast them; the table names them by spell id
    if (!m_canTrigger && Spells::TriggeredOrItemCastStartsProcs(m_spellInfo->ID))
    {
        m_canTrigger = true;
    }

    // Get data for type of attack and fill base info for trigger
    switch (m_spellInfo->GetDmgClass())
    {
        case SPELL_DAMAGE_CLASS_MELEE:
            m_procAttacker = PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT;
            if (m_attackType == OFF_ATTACK)
            {
                m_procAttacker |= PROC_FLAG_SUCCESSFUL_OFFHAND_HIT;
            }
            m_procVictim   = PROC_FLAG_TAKEN_MELEE_SPELL_HIT;
            break;
        case SPELL_DAMAGE_CLASS_RANGED:
            // Auto attack
            if (m_spellInfo->HasAttribute(SPELL_ATTR_EX2_AUTOREPEAT_FLAG))
            {
                m_procAttacker = PROC_FLAG_SUCCESSFUL_RANGED_HIT;
                m_procVictim   = PROC_FLAG_TAKEN_RANGED_HIT;
            }
            else // Ranged spell attack
            {
                m_procAttacker = PROC_FLAG_SUCCESSFUL_RANGED_SPELL_HIT;
                m_procVictim   = PROC_FLAG_TAKEN_RANGED_SPELL_HIT;
            }
            break;
        default:
            if (IsPositiveSpell(m_spellInfo->ID))           // Check for positive spell
            {
                m_procAttacker = PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL;
                m_procVictim   = PROC_FLAG_TAKEN_POSITIVE_SPELL;
            }
            else if (m_spellInfo->HasAttribute(SPELL_ATTR_EX2_AUTOREPEAT_FLAG))   // Wands auto attack
            {
                m_procAttacker = PROC_FLAG_SUCCESSFUL_RANGED_HIT;
                m_procVictim   = PROC_FLAG_TAKEN_RANGED_HIT;
            }
            else                                           // Negative spell
            {
                m_procAttacker = PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT;
                m_procVictim   = PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT;
            }
            break;
    }

    // some negative spells have positive effects to another or same targets
    // avoid triggering negative hit for only positive targets
    m_negativeEffectMask = 0x0;
    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
        if (!IsPositiveEffect(m_spellInfo, SpellEffectIndex(i)))
        {
            m_negativeEffectMask |= (1 << i);
        }

    // Hunter traps as they go off (for Entrapment and Lock and Load)
    if (Spells::IsTrapActivation(m_spellInfo->ID))
    {
        m_procAttacker |= PROC_FLAG_ON_TRAP_ACTIVATION;
    }
}

/**
 * @brief Clears all accumulated target lists and delay tracking.
 */
void Spell::CleanupTargetList()
{
    m_UniqueTargetInfo.clear();
    m_UniqueGOTargetInfo.clear();
    m_UniqueItemInfo.clear();
    m_delayMoment = 0;
}

/// Whether the enemy the cast names (its unit target, when that is not the caster) avoided it: its entry in the target
/// list holds any result but a plain hit. False when the cast names no other unit or the unit has no entry.
bool Spell::NamedTargetAvoided() const
{
    ObjectGuid const targetGuid = m_targets.getUnitTargetGuid();
    if (targetGuid.IsEmpty() || targetGuid == m_caster->GetObjectGuid())
    {
        return false;
    }
    for (TargetInfo const& target : m_UniqueTargetInfo)
    {
        if (target.targetGUID == targetGuid)
        {
            return target.missCondition != SPELL_MISS_NONE;
        }
    }
    return false;
}

bool Spell::AvoidedByAll() const
{
    if (!m_spellInfo->HasAttribute(SPELL_ATTR_EX_DISCOUNT_POWER_ON_MISS))
    {
        return false;
    }
    bool avoided = false;
    for (TargetInfo const& target : m_UniqueTargetInfo)
    {
        if (target.targetGUID == m_caster->GetObjectGuid())
        {
            continue;
        }
        if (!Combat::IsAvoidance(SpellMissInfo(target.missCondition)))
        {
            return false;
        }
        avoided = true;
    }
    return avoided;
}

namespace
{
    /// Whether `effect` is a jump the caster starts at the cast: the spell's speed is the jump's own, not a missile's to
    /// wait for (retail 4.3.4 sends the jump with the cast: 19 of 19 Heroic Leaps, 5 of 5 Leaps of Faith and a ghoul's
    /// Leap). Not for a jump whose target another effect shares: that effect still waits for the spell's travel.
    bool JumpsAtTheCast(SpellEntry const& spell, SpellEffectEntry const& effect)
    {
        if (effect.Effect != SPELL_EFFECT_JUMP && effect.Effect != SPELL_EFFECT_JUMP2)
        {
            return false;
        }
        for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            SpellEffectEntry const* other = spell.GetSpellEffect(SpellEffectIndex(i));
            if (other && other->Effect && other->EffectIndex != effect.EffectIndex &&
                other->ImplicitTarget_0 == effect.ImplicitTarget_0)
            {
                return false;
            }
        }
        return true;
    }
}

/**
 * @brief Adds a unit target entry for a spell effect.
 *
 * @param pVictim The unit target.
 * @param effIndex The effect index being applied.
 */
void Spell::AddUnitTarget(Unit* pVictim, SpellEffectIndex effIndex)
{
    SpellEffectEntry const *spellEffect = m_spellInfo->GetSpellEffect(effIndex);
    if (!spellEffect || spellEffect->Effect == 0)
    {
        return;
    }

    // Check for effect immune skip if immuned
    // A unit casting at itself for another caster (another's aura or script, or a game object) keeps its immunities:
    // only its own spell is a self-cast.
    bool const onSelf = pVictim == m_caster && m_originalCasterGUID == pVictim->GetObjectGuid();
    bool immuned = pVictim->IsImmuneToSpellEffect(m_spellInfo, effIndex, onSelf);

    if (pVictim->IsTotem() && (m_spellFlags & SPELL_FLAG_REDIRECTED))
    {
        immuned = false;
    }

    ObjectGuid targetGUID = pVictim->GetObjectGuid();

    // Lookup target in already in list
    for (TargetList::iterator ihit = m_UniqueTargetInfo.begin(); ihit != m_UniqueTargetInfo.end(); ++ihit)
    {
        if (targetGUID == ihit->targetGUID)                 // Found in list
        {
            ihit->selectedMask |= 1 << effIndex;
            if (!immuned)
            {
                ihit->effectMask |= 1 << effIndex;          // Add only effect mask if not immuned
            }
            return;
        }
    }

    // This is new target calculate data for him

    // Get spell hit result on target
    TargetInfo target;
    target.targetGUID = targetGUID;                         // Store target GUID
    target.effectMask = immuned ? 0 : (1 << effIndex);      // Store index of effect if not immuned
    target.selectedMask = 1 << effIndex;
    target.processed  = false;                              // Effects not applied on target

    // Calculate hit result
    target.missCondition = m_triggeredBySpellInfo && Spells::FollowsItsTrigger(m_spellInfo->ID)
                           ? SPELL_MISS_NONE
                           : m_caster->Combat().SpellHitResult(pVictim, m_spellInfo, m_canReflect, SpellHitFor::Cast);

    // The hit roll counts the unit's own cast of it as a self-cast.
    if (pVictim == m_caster && !onSelf && target.missCondition == SPELL_MISS_NONE &&
        !m_spellInfo->HasAttribute(SPELL_ATTR_UNAFFECTED_BY_INVULNERABILITY) && pVictim->IsImmuneToSpell(m_spellInfo, false))
    {
        target.missCondition = SPELL_MISS_IMMUNE;
    }

    // spell fly from visual cast object
    WorldObject* affectiveObject = GetAffectiveCasterObject();

    // Spell have speed (possible inherited from triggering spell) - need calculate incoming time
    float speed = m_spellInfo->Speed == 0.0f && m_triggeredBySpellInfo ? m_triggeredBySpellInfo->Speed : m_spellInfo->Speed;
    if (speed > 0.0f && affectiveObject && (pVictim != affectiveObject || (m_targets.m_targetMask & (TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION))))
    {
        // calculate spell incoming interval
        float dist = 0.0f;                                  // distance to impact
        if (pVictim == affectiveObject)                     // Calculate dist to destination target also for self-cast spells
        {
            if (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION)
            {
                dist = affectiveObject->Where().DistanceTo(Geometry::Vector3(m_targets.m_destX, m_targets.m_destY, m_targets.m_destZ));
            }
            else                                            // Must have Source Target
            {
                dist = affectiveObject->Where().DistanceTo(Geometry::Vector3(m_targets.m_srcX, m_targets.m_srcY, m_targets.m_srcZ));
            }
        }
        else                                                // normal unit target, take distance
        {
            dist = affectiveObject->Where().DistanceTo(Geometry::Vector3(pVictim->Where().X(), pVictim->Where().Y(), pVictim->Where().Z()));
        }

        if (dist < 5.0f)
        {
            dist = 5.0f;
        }
        target.timeDelay = (uint64) floor(dist / speed * 1000.0f);

        // Calculate minimum incoming time
        if (m_delayMoment == 0 || m_delayMoment > target.timeDelay)
        {
            m_delayMoment = target.timeDelay;
        }
    }
    // Spell casted on self - mostly TRIGGER_MISSILE code
    else if (m_spellInfo->Speed > 0.0f && affectiveObject && pVictim == affectiveObject)
    {
        float dist = 0.0f;
        if (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION)
        {
            dist = affectiveObject->Where().DistanceTo(Geometry::Vector3(m_targets.m_destX, m_targets.m_destY, m_targets.m_destZ));
        }

        target.timeDelay = (uint64) floor(dist / m_spellInfo->Speed * 1000.0f);
    }
    else
    {
        target.timeDelay = UI64LIT(0);
    }

    if (pVictim == m_caster && target.timeDelay && JumpsAtTheCast(*m_spellInfo, *spellEffect))
    {
        target.timeDelay = UI64LIT(1);                      // the next update: 0 is no delay to m_delayMoment
        m_delayMoment = target.timeDelay;
    }

    // If target reflect spell back to caster
    if (target.missCondition == SPELL_MISS_REFLECT)
    {
        // Calculate reflected spell result on caster
        target.reflectResult =  m_caster->Combat().SpellHitResult(m_caster, m_spellInfo, m_canReflect, SpellHitFor::Reflection);

        if (target.reflectResult == SPELL_MISS_REFLECT)     // Impossible reflect again, so simply deflect spell
        {
            target.reflectResult = SPELL_MISS_PARRY;
        }

        // Increase time interval for reflected spells by 1.5
        target.timeDelay += target.timeDelay >> 1;

        m_spellFlags |= SPELL_FLAG_REFLECTED;
    }
    else
    {
        target.reflectResult = SPELL_MISS_NONE;
    }

    // Add target to list
    m_UniqueTargetInfo.push_back(target);
}

/**
 * @brief Resolves and adds a unit target by guid for a spell effect.
 *
 * @param unitGuid The unit guid to resolve.
 * @param effIndex The effect index being applied.
 */
void Spell::AddUnitTarget(ObjectGuid unitGuid, SpellEffectIndex effIndex)
{
    if (Unit* unit = m_caster->GetObjectGuid() == unitGuid ? m_caster : ObjectLookup::GetUnit(*m_caster, unitGuid))
    {
        AddUnitTarget(unit, effIndex);
    }
}

/**
 * @brief Adds a game object target entry for a spell effect.
 *
 * @param pVictim The game object target.
 * @param effIndex The effect index being applied.
 */
void Spell::AddGOTarget(GameObject* pVictim, SpellEffectIndex effIndex)
{
    SpellEffectEntry const* spellEffect = m_spellInfo->GetSpellEffect(effIndex);
    if (!spellEffect || spellEffect->Effect == 0)
    {
        return;
    }

    ObjectGuid targetGUID = pVictim->GetObjectGuid();

    // Lookup target in already in list
    for (GOTargetList::iterator ihit = m_UniqueGOTargetInfo.begin(); ihit != m_UniqueGOTargetInfo.end(); ++ihit)
    {
        if (targetGUID == ihit->targetGUID)                 // Found in list
        {
            ihit->effectMask |= (1 << effIndex);            // Add only effect mask
            return;
        }
    }

    // This is new target calculate data for him

    GOTargetInfo target;
    target.targetGUID = targetGUID;
    target.effectMask = (1 << effIndex);
    target.processed  = false;                              // Effects not apply on target

    // spell fly from visual cast object
    WorldObject* affectiveObject = GetAffectiveCasterObject();

    // Spell can have speed - need calculate incoming time
    float speed = m_spellInfo->Speed == 0.0f && m_triggeredBySpellInfo ? m_triggeredBySpellInfo->Speed : m_spellInfo->Speed;
    if (speed > 0.0f && affectiveObject && pVictim != affectiveObject)
    {
        // calculate spell incoming interval
        float dist = affectiveObject->Where().DistanceTo(Geometry::Vector3(pVictim->Where().X(), pVictim->Where().Y(), pVictim->Where().Z()));
        if (dist < 5.0f)
        {
            dist = 5.0f;
        }
        target.timeDelay = (uint64) floor(dist / speed * 1000.0f);
        if (m_delayMoment == 0 || m_delayMoment > target.timeDelay)
        {
            m_delayMoment = target.timeDelay;
        }
    }
    else
    {
        target.timeDelay = UI64LIT(0);
    }

    // Add target to list
    m_UniqueGOTargetInfo.push_back(target);
}

/**
 * @brief Resolves and adds a game object target by guid for a spell effect.
 *
 * @param goGuid The game object guid to resolve.
 * @param effIndex The effect index being applied.
 */
void Spell::AddGOTarget(ObjectGuid goGuid, SpellEffectIndex effIndex)
{
    if (GameObject* go = m_caster->GetMap()->GetGameObject(goGuid))
    {
        AddGOTarget(go, effIndex);
    }
}

/**
 * @brief Adds an item target entry for a spell effect.
 *
 * @param pitem The item target.
 * @param effIndex The effect index being applied.
 */
void Spell::AddItemTarget(Item* pitem, SpellEffectIndex effIndex)
{
    SpellEffectEntry const* spellEffect = m_spellInfo->GetSpellEffect(effIndex);
    if (!spellEffect || spellEffect->Effect == 0)
    {
        return;
    }

    // Lookup target in already in list
    for (ItemTargetList::iterator ihit = m_UniqueItemInfo.begin(); ihit != m_UniqueItemInfo.end(); ++ihit)
    {
        if (pitem == ihit->item)                            // Found in list
        {
            ihit->effectMask |= (1 << effIndex);            // Add only effect mask
            return;
        }
    }

    // This is new target add data

    ItemTargetInfo target;
    target.item       = pitem;
    target.effectMask = (1 << effIndex);
    m_UniqueItemInfo.push_back(target);
}

void Spells::FlagForPvPAttack(Unit const& attacker, Unit const& victim)
{
    Player* owner = const_cast<Unit&>(attacker).GetCharmerOrOwnerPlayerOrPlayerItself();
    Player const* target = victim.GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!owner || !target || owner == target || !target->IsPvP() || owner->IsInDuelWith(target))
    {
        return;
    }
    owner->UpdatePvP(true);
    owner->Auras().RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_ENTER_PVP_COMBAT);
}

bool Spells::Duelling(Unit const& one, Unit const& other)
{
    Player const* const first = one.GetCharmerOrOwnerPlayerOrPlayerItself();
    Player const* const second = other.GetCharmerOrOwnerPlayerOrPlayerItself();
    return first && second && first->IsInDuelWith(second);
}
