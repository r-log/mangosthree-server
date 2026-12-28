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
#include "Database/DatabaseEnv.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "spells/data/SpellMgr.h"
#include "entities/player/Player.h"
#include "entities/unit/Unit.h"
#include "Utilities/Singleton.h"
#include "data/dbc/SharedDefines.h"
#include "Utilities/Util.h"
#include "data/dbc/DB2Stores.h"
#include "entities/creature/Vehicle.h"
#include "data/world/DisableMgr.h"
#include "spells/handlers/SpellCheckTargetHandlers.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/pipeline/TargetingRules.h"
#include "maps/Map.h"

/**
 * @brief Checks whether a target matches the spell's creature type restrictions.
 *
 * @param target The target being validated.
 * @return True if the target type is allowed; otherwise, false.
 */
bool Spell::CheckTargetCreatureType(Unit* target) const
{
    uint32 spellCreatureTargetMask = m_spellInfo->GetTargetCreatureType();

    // Dismiss Pet, Taming Lesson and Control Robot skipped
    if (m_spellInfo->ID == 2641 || m_spellInfo->ID == 23356 || m_spellInfo->ID == 30009)
    {
        spellCreatureTargetMask =  0;
    }

    if (spellCreatureTargetMask)
    {
        uint32 TargetCreatureType = target->GetCreatureTypeMask();

        return !TargetCreatureType || (spellCreatureTargetMask & TargetCreatureType);
    }
    return true;
}

/**
 * @brief Gets the current spell container slot used by this spell.
 *
 * @return The current spell container type.
 */
CurrentSpellTypes Spell::GetCurrentContainer()
{
    if (IsNextMeleeSwingSpell())
    {
        return (CURRENT_MELEE_SPELL);
    }
    else if (IsAutoRepeat())
    {
        return (CURRENT_AUTOREPEAT_SPELL);
    }
    else if (IsChanneledSpell(m_spellInfo))
    {
        return (CURRENT_CHANNELED_SPELL);
    }
    else
    {
        return (CURRENT_GENERIC_SPELL);
    }
}

/**
 * @brief Validates whether a candidate target is acceptable for a specific effect.
 *
 * @param target The target being checked.
 * @param eff The effect index being validated.
 * @return True if the target is valid for the effect; otherwise, false.
 */
bool Spell::CheckTarget(Unit* target, SpellEffectIndex eff)
{
    SpellEffectEntry const* spellEffect = m_spellInfo->GetSpellEffect(eff);
    if (!spellEffect)
    {
        return false;
    }

    // Check targets for creature type mask and remove not appropriate (skip explicit self target case, maybe need other explicit targets)
    if (spellEffect->ImplicitTarget_0 != TARGET_SELF )
    {
        if (!CheckTargetCreatureType(target))
        {
            return false;
        }
    }

    // Check Aura spell req (need for AoE spells)
    SpellAuraRestrictionsEntry const* auraRestrictions = m_spellInfo->GetSpellAuraRestrictions();
    if (auraRestrictions)
    {
        if (auraRestrictions->TargetAuraSpell && !target->Auras().HasAura(auraRestrictions->TargetAuraSpell))
        {
            return false;
        }
        if (auraRestrictions->ExcludeTargetAuraSpell && target->Auras().HasAura(auraRestrictions->ExcludeTargetAuraSpell))
        {
            return false;
        }
    }

    // Check targets for not_selectable unit flag and remove
    // A player can cast spells on his pet (or other controlled unit) though in any state
    if (target != m_caster && target->GetCharmerOrOwnerGuid() != m_caster->GetObjectGuid())
    {
        // any unattackable target skipped
        if (target->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE))
        {
            return false;
        }

        // unselectable targets skipped in all cases except TARGET_SCRIPT targeting or vehicle passengers
        // in case TARGET_SCRIPT target selected by server always and can't be cheated
        if ((!m_IsTriggeredSpell || target != m_targets.getUnitTarget()) &&
            target->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE) &&
            (!target->GetTransportInfo() || (target->GetTransportInfo() &&
            !((Unit*)target->GetTransportInfo()->GetTransport())->IsVehicle())) &&
            spellEffect->ImplicitTarget_0 != TARGET_SCRIPT &&
            spellEffect->ImplicitTarget_1 != TARGET_SCRIPT &&
            spellEffect->ImplicitTarget_0 != TARGET_AREAEFFECT_INSTANT &&
            spellEffect->ImplicitTarget_1 != TARGET_AREAEFFECT_INSTANT &&
            spellEffect->ImplicitTarget_0 != TARGET_AREAEFFECT_CUSTOM &&
            spellEffect->ImplicitTarget_1 != TARGET_AREAEFFECT_CUSTOM &&
            spellEffect->ImplicitTarget_0 != TARGET_NARROW_FRONTAL_CONE &&
            spellEffect->ImplicitTarget_1 != TARGET_NARROW_FRONTAL_CONE &&
            spellEffect->ImplicitTarget_0 != TARGET_NARROW_FRONTAL_CONE_2 &&
            spellEffect->ImplicitTarget_1 != TARGET_NARROW_FRONTAL_CONE_2)
            {
                return false;
            }
    }

    // Check player targets and remove if in GM mode or GM invisibility (for not self casting case)
    if (target != m_caster && target->GetTypeId() == TYPEID_PLAYER)
    {
        if (target->GetVisibility() == VISIBILITY_OFF)
        {
            return false;
        }

        if (target->isGameMaster() && !IsPositiveSpell(m_spellInfo->ID))
        {
            return false;
        }
    }

    // Check targets for LOS visibility (except spells without range limitations )
    if (!DisableMgr::IsLineOfSightIgnoredFor(m_spellInfo->ID))
    {
        switch(spellEffect->Effect)
        {
        case SPELL_EFFECT_SUMMON_PLAYER:                    // from anywhere
            break;
        case SPELL_EFFECT_DUMMY:
            if (m_spellInfo->ID != 20577)                   // Cannibalize
            {
                break;
            }
            // fall through
        case SPELL_EFFECT_RESURRECT_NEW:
            // player far away, maybe his corpse near?
            if (target != m_caster && !m_spellInfo->HasAttribute(SPELL_ATTR_EX2_IGNORE_LOS) && !HasLineOfSight(*target, *m_caster))
            {
                if (!m_targets.getCorpseTargetGuid())
                {
                    return false;
                }

                Corpse* corpse = m_caster->GetMap()->GetCorpse(m_targets.getCorpseTargetGuid());
                if (!corpse)
                {
                    return false;
                }

                if (target->GetObjectGuid() != corpse->GetOwnerGuid())
                {
                    return false;
                }

                if (!m_spellInfo->HasAttribute(SPELL_ATTR_EX2_IGNORE_LOS) && !HasLineOfSight(*corpse, *m_caster))
                {
                    return false;
                }
            }

            // all ok by some way or another, skip normal check
            break;
        default:                                            // normal case
            // Get GO cast coordinates if original caster -> GO
            if (target != m_caster)
            {
                // a pulse that stays where it was aimed sees from that point, not from whoever put it there
                Unit const* aimed = m_targets.getUnitTarget();
                if ((Spells::KeepsGivenPoint(m_spellInfo->ID) ||
                     Spells::SeesFromPlacedPoint(m_IsTriggeredSpell, aimed && aimed != m_caster, *spellEffect)) &&
                    (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION))
                {
                    Geometry::Vector3 const point(m_targets.m_destX, m_targets.m_destY, m_targets.m_destZ);
                    if (!m_spellInfo->HasAttribute(SPELL_ATTR_EX2_IGNORE_LOS) && !HasLineOfSight(*target, point))
                    {
                        return false;
                    }
                }
                else if (Spells::SeesFromAimedUnit(m_spellInfo->ID) && m_targets.getUnitTarget() &&
                         target != m_targets.getUnitTarget())
                {
                    if (!HasLineOfSight(*target, *m_targets.getUnitTarget()))
                    {
                        return false;
                    }
                }
                else if (WorldObject* caster = GetCastingObject())
                {
                    if (!m_spellInfo->HasAttribute(SPELL_ATTR_EX2_IGNORE_LOS) && !HasLineOfSight(*target, *caster))
                    {
                        return false;
                    }
                }
            }
            break;
        }
    }

    if (target->GetTypeId() != TYPEID_PLAYER && m_spellInfo->HasAttribute(SPELL_ATTR_EX3_TARGET_ONLY_PLAYER)
        && spellEffect->ImplicitTarget_0 != TARGET_SCRIPT && spellEffect->ImplicitTarget_0 != TARGET_SELF)
    {
        return false;
    }

    SpellCheckTargetContext ctx(m_caster, target);
    SpellHandlerOutcome<bool> outcome = SpellHandlerRegistry::Game().Dispatch<SpellCheckTargetSite>(m_spellInfo->ID, ctx);
    if (outcome.IsReturn())
    {
        return outcome.GetValue();
    }

    return true;
}

/**
 * @brief Validates spell range requirements for the current targets.
 *
 * @param strict True to use strict range validation.
 * @return The resulting cast status.
 */
SpellCastResult Spell::CheckRange(bool strict)
{
    Unit* target = m_targets.getUnitTarget();

    // special range cases
    switch (m_spellInfo->RangeIndex)
    {
        // self cast doesn't need range checking -- also for Starshards fix
        // spells that can be cast anywhere also need no check
        case SPELL_RANGE_IDX_SELF_ONLY:
        case SPELL_RANGE_IDX_ANYWHERE:
            return SPELL_CAST_OK;
        // combat range spells are treated differently
        case SPELL_RANGE_IDX_COMBAT:
        {
            if (target)
            {
                if (target == m_caster)
                {
                    return SPELL_CAST_OK;
                }

                float range_mod = strict ? 0.0f : 5.0f;
                if (SpellModMgr* modOwner = m_caster->GetSpellMods())
                {
                    float base = ATTACK_DISTANCE;
                    range_mod += modOwner->ApplySpellMod(m_spellInfo->ID, SPELLMOD_RANGE, base);
                }

                // with additional 5 dist for non stricted case (some melee spells have delay in apply
                return InMeleeReach(*m_caster, *target, range_mod) ? SPELL_CAST_OK : SPELL_FAILED_OUT_OF_RANGE;
            }
            break;                                          // let continue in generic way for no target
        }
    }

    // add radius of caster and ~5 yds "give" for non stricred (landing) check
    float range_mod = strict ? 1.25f : 6.25;

    SpellRangeEntry const* srange = sSpellRangeStore.LookupEntry(m_spellInfo->RangeIndex);
    bool friendly = target ? target->IsFriendlyTo(m_caster) : false;
    float max_range = GetSpellMaxRange(srange, friendly) + range_mod;
    float min_range = GetSpellMinRange(srange, friendly);

    if (SpellModMgr* modOwner = m_caster->GetSpellMods())
    {
        modOwner->ApplySpellMod(m_spellInfo->ID, SPELLMOD_RANGE, max_range);
    }

    if (target && target != m_caster)
    {
        // distance from target in checks
        float dist = CombatDistanceBetween(*m_caster, *target, m_spellInfo->RangeIndex == SPELL_RANGE_IDX_COMBAT);

        if (dist > max_range)
        {
            return SPELL_FAILED_OUT_OF_RANGE;
        }
        if (min_range && dist < min_range)
        {
            return SPELL_FAILED_TOO_CLOSE;
        }
        if (srange && Spells::ShotTooClose(srange->Flags, m_caster->GetTypeId() == TYPEID_PLAYER, strict,
                                           InMeleeReach(*m_caster, *target)))
        {
            return SPELL_FAILED_TOO_CLOSE;
        }
        if ( m_caster->GetTypeId() == TYPEID_PLAYER &&
            (m_spellInfo->GetFacingCasterFlags() & SPELL_FACING_FLAG_INFRONT) && !m_caster->Where().HasInArc(target->Where(), M_PI_F) )
            return SPELL_FAILED_UNIT_NOT_INFRONT;
    }

    // TODO verify that such spells really use bounding radius
    if (m_targets.m_targetMask == TARGET_FLAG_DEST_LOCATION && m_targets.m_destX != 0 && m_targets.m_destY != 0 && m_targets.m_destZ != 0)
    {
        if (!m_caster->Where().WithinDist(Geometry::Vector3(m_targets.m_destX, m_targets.m_destY, m_targets.m_destZ), max_range))
        {
            return SPELL_FAILED_OUT_OF_RANGE;
        }
        if (min_range && m_caster->Where().WithinDist(Geometry::Vector3(m_targets.m_destX, m_targets.m_destY, m_targets.m_destZ), min_range))
        {
            return SPELL_FAILED_TOO_CLOSE;
        }
    }

    return SPELL_CAST_OK;
}
