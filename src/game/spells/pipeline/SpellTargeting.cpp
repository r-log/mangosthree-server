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
#include <algorithm>
#include <iterator>
#include <list>
#include "Utilities/MathDefines.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SummonRules.h"
#include "spells/auras/SpellAuras.h"
#include "Database/DatabaseEnv.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "spells/data/SpellMgr.h"
#include "entities/player/Player.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "entities/unit/DynamicObject.h"
#include "social/groups/Group.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/data/tables/SummonPetTables.h"
#include "spells/data/tables/TargetingTables.h"
#include "maps/MapManager.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/object/ObjectLookup.h"
#include "maps/grid/CellImpl.h"
#include "Utilities/Singleton.h"
#include "data/dbc/SharedDefines.h"
#include "Utilities/Util.h"
#include "data/dbc/DB2Stores.h"
#include "entities/creature/Vehicle.h"
#include "entities/creature/TemporarySummon.h"
#include "data/world/DisableMgr.h"
#include "spells/pipeline/SpellTargetDistanceOrder.h"
#include "spells/handlers/SpellTargetingHandlers.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "entities/unit/UnitCasting.h"

template<typename T>
/**
 * @brief Finds a nearby corpse-like world object matching the search predicate.
 *
 * @tparam T The corpse search predicate type.
 * @return The first matching world object, or null if none are found.
 */
WorldObject* Spell::FindCorpseUsing()
{
    // non-standard target selection
    SpellRangeEntry const* srange = sSpellRangeStore.LookupEntry(m_spellInfo->RangeIndex);
    float max_range = GetSpellMaxRange(srange);

    WorldObject* result = NULL;

    T u_check(m_caster, max_range);
    MaNGOS::WorldObjectSearcher<T> searcher(result, u_check);

    Cell::VisitGridObjects(m_caster, searcher, max_range);

    if (!result)
    {
        Cell::VisitWorldObjects(m_caster, searcher, max_range);
    }

    return result;
}

template WorldObject* Spell::FindCorpseUsing<MaNGOS::CannibalizeObjectCheck>();

// Helper for Chain Healing
// Spell target first
// Raidmates then descending by injury suffered (MaxHealth - Health)
// Other players/mobs then descending by injury suffered (MaxHealth - Health)
struct ChainHealingOrder
{
    const Unit* MainTarget;
    ChainHealingOrder(Unit const* Target) : MainTarget(Target) {};
    // functor for operator ">"
    bool operator()(Unit const* _Left, Unit const* _Right) const
    {
        return (ChainHealingHash(_Left) < ChainHealingHash(_Right));
    }
    int32 ChainHealingHash(Unit const* Target) const
    {
        Player const* targetPlayer = Target->ToPlayer();
        Player const* mainPlayer = MainTarget ? MainTarget->ToPlayer() : NULL;
        if (Target == MainTarget)
        {
            return 0;
        }
        else if (targetPlayer && mainPlayer && targetPlayer->IsInSameRaidWith(mainPlayer))
        {
            if (Target->GetHealth() == Target->GetMaxHealth())
            {
                return 40000;
            }
            else
            {
                return 20000 - Target->GetMaxHealth() + Target->GetHealth();
            }
        }
        else
        {
            return 40000 - Target->GetMaxHealth() + Target->GetHealth();
        }
    }
};

class ChainHealingFullHealth
{
    public:
        const Unit* MainTarget;
        ChainHealingFullHealth(const Unit* Target) : MainTarget(Target) {};

        bool operator()(const Unit* Target)
        {
            return (Target != MainTarget && Target->GetHealth() == Target->GetMaxHealth());
        }
};

namespace
{
    /// Whether the effect is a summon that Spell::EffectSummonType hands to Spell::DoSummonTotem.
    bool SummonEffectMakesTotem(SpellEffectEntry const& effect, uint32 spellIconId)
    {
        if (effect.Effect != SPELL_EFFECT_SUMMON)
        {
            return false;
        }
        SummonPropertiesEntry const* prop = sSummonPropertiesStore.LookupEntry(effect.EffectMiscValue_1);
        if (!prop)
        {
            return false;
        }
        CreatureInfo const* info = ObjectMgr::GetCreatureTemplate(effect.EffectMiscValue_0);
        return Spells::SummonMakesTotem(prop->Control, prop->Title, prop->ID, spellIconId, info ? info->CreatureType : 0);
    }

    /// The width in degrees of the cone a spell's front-cone target modes (104 and 59) fill: the spell's
    /// SpellTargetRestrictions field 1 (the struct names it MaxTargetRadius, which it is not); 0 for a spell with no
    /// angle there, which keeps the 30 degree fill. All 13 spells of the client data with target 59 hold an angle:
    /// Light of Dawn 85222 and the three Cleansing Flames 107835, 109847, 109849 (180), Breath: Haste and Revitalize
    /// 45856, 45860, 49725 (90), Cone of Cold 34325 and Liquid Blast Visual 37993 (53), Corruption: Sickness 81831,
    /// 93200, 93201, 93202 (20). A negative angle (-82 on five creature spells: Tail Lash 77827, 94128, 94129,
    /// 94130 and Lightning Discharge 77838) reads as a cone behind the caster; it gets the front fill too, as before:
    /// left for #941.
    float ConeDegreesOf(SpellEntry const& info)
    {
        SpellTargetRestrictionsEntry const* restrictions = info.GetSpellTargetRestrictions();
        return restrictions ? restrictions->MaxTargetRadius : 0.0f;
    }

    /// Appends to `out` the units of `inRadius` that stand within a cone of `coneDegrees` in front of `center`
    /// (a full circle is no cone: an arc of 360 degrees normalizes to none, so every unit in the radius).
    void KeepInCone(WorldObject* center, float coneDegrees, float radius, std::list<Unit*> const& inRadius,
                    std::list<Unit*>& out)
    {
        float const arc = coneDegrees * M_PI_F / 180.0f;
        for (std::list<Unit*>::const_iterator itr = inRadius.begin(); itr != inRadius.end(); ++itr)
        {
            if (center && (coneDegrees >= 360.0f || InFrontPhased(*center, **itr, radius, arc)))
            {
                out.push_back(*itr);
            }
        }
    }
}

// Helper for targets nearest to the spell target
// The spell target is always first unless there is a target at _completely_ the same position (unbelievable case)
struct TargetDistanceOrderNear
{
    const Unit* MainTarget;
    TargetDistanceOrderNear(const Unit* Target) : MainTarget(Target) {};
    // functor for operator ">"
    bool operator()(const Unit* _Left, const Unit* _Right) const
    {
        return MainTarget->Where().IsNearer(_Left->Where(), _Right->Where());
    }
};

/**
 * @brief Populates a unit target list for a specific implicit target mode.
 *
 * @param effIndex The effect index being processed.
 * @param targetMode The implicit target mode.
 * @param targetUnitMap The unit list being populated.
 */
void Spell::SetTargetMap(SpellEffectIndex effIndex, uint32 targetMode, UnitList& targetUnitMap)
{
    SpellEffectEntry const* spellEffect = m_spellInfo->GetSpellEffect(effIndex);
    if (!spellEffect)
    {
        return;
    }

    uint32 EffectChainTarget = spellEffect ? spellEffect->EffectChainTargets : 0;
    uint32 unMaxTargets = m_spellInfo->GetMaxAffectedTargets();

    float radius;
    GetSpellRangeAndRadius(spellEffect, radius, EffectChainTarget, unMaxTargets);

    std::list<GameObject*> tempTargetGOList;

    switch (targetMode)
    {
        case TARGET_RANDOM_NEARBY_LOC:
            // special case for Fatal Attraction (BT, Mother Shahraz)
            if (m_spellInfo->ID == 40869)
            {
                radius = 30.0f;
            }

            // Get a random point in circle. Use sqrt(rand) to correct distribution when converting polar to Cartesian coordinates.
            radius *= sqrtf(rand_norm_f());
            [[fallthrough]];
        case TARGET_RANDOM_CIRCUMFERENCE_POINT:
        {
            // Get a random point AT the circumference
            float angle = 2.0f * M_PI_F * rand_norm_f();
            float dest_x, dest_y, dest_z;
            ClosePointNear(*m_caster, dest_x, dest_y, dest_z, 0.0f, radius, angle);
            m_targets.setDestination(dest_x, dest_y, dest_z);

            // This targetMode is often used as 'last' implicitTarget for positive spells, that just require coordinates
            // and no unitTarget (e.g. summon effects). As MaNGOS always needs a unitTarget we add just the caster here.
            // Logic: This is first target, and no second target => use m_caster -- This is second target: use m_caster if the spell is positive or a summon spell
            if ((spellEffect->ImplicitTarget_0 == targetMode && spellEffect->ImplicitTarget_1 == TARGET_NONE) ||
                    (spellEffect->ImplicitTarget_1 == targetMode && (IsPositiveSpell(m_spellInfo) || spellEffect->Effect == SPELL_EFFECT_SUMMON)))
                targetUnitMap.push_back(m_caster);
            break;
        }
        case TARGET_91:
        case TARGET_RANDOM_NEARBY_DEST:
        {
            // Get a random point IN the CIRCEL around current M_TARGETS COORDINATES(!).
            if (radius > 0.0f)
            {
                // Use sqrt(rand) to correct distribution when converting polar to Cartesian coordinates.
                radius *= sqrtf(rand_norm_f());
                float angle = 2.0f * M_PI_F * rand_norm_f();
                float dest_x = m_targets.m_destX + cos(angle) * radius;
                float dest_y = m_targets.m_destY + sin(angle) * radius;
                float dest_z = m_caster->Where().Z();
                if (!MapManager::IsValidMapCoord(m_caster->GetMapId(), dest_x, dest_y, dest_z))
                {
                    sLog.outError("Spell::SetTargetMap: invalid map coordinates for spell %u eff_idx %u target mode %u: mapid %u x %f y %f z %f\n"
                        "spell radius: %f caster position: x %f y %f z %f\n"
                        "base dest position: x %f y %f z %f",
                        m_spellInfo->ID, effIndex, targetMode, m_caster->GetMapId(), dest_x, dest_y, dest_z,
                        radius, m_caster->Where().X(), m_caster->Where().Y(), m_caster->Where().Z(),
                        m_targets.m_destX, m_targets.m_destY, m_caster->Where().Z());
                    m_targets.setDestination(m_caster->Where().X(), m_caster->Where().Y(), m_caster->Where().Z());
                }
                else
                {
                    DropToGround(*m_caster, dest_x, dest_y, dest_z);
                    m_targets.setDestination(dest_x, dest_y, dest_z);
                }
            }

            // This targetMode is often used as 'last' implicitTarget for positive spells, that just require coordinates
            // and no unitTarget (e.g. summon effects). As MaNGOS always needs a unitTarget we add just the caster here.
            // Logic: This is first target, and no second target => use m_caster -- This is second target: use m_caster if the spell is positive or a summon spell
            if ((spellEffect->ImplicitTarget_0 == targetMode && spellEffect->ImplicitTarget_1 == TARGET_NONE) ||
                    (spellEffect->ImplicitTarget_1 == targetMode && (IsPositiveSpell(m_spellInfo) || spellEffect->Effect == SPELL_EFFECT_SUMMON)))
                targetUnitMap.push_back(m_caster);

            break;
        }
        case TARGET_TOTEM_EARTH:
        case TARGET_TOTEM_WATER:
        case TARGET_TOTEM_AIR:
        case TARGET_TOTEM_FIRE:
        {
            float angle = m_caster->Where().Facing();
            switch (targetMode)
            {
                case TARGET_TOTEM_FIRE:  angle += M_PI_F * 0.25f; break;            // front - left
                case TARGET_TOTEM_AIR:   angle += M_PI_F * 0.75f; break;            // back  - left
                case TARGET_TOTEM_WATER: angle += M_PI_F * 1.25f; break;            // back  - right
                case TARGET_TOTEM_EARTH: angle += M_PI_F * 1.75f; break;            // front - right
            }

            float x, y;
            float z = m_caster->Where().Z();
            // a totem spell's "Self Only" range gives a radius of 0: the sniffed distance stands in for it, for an
            // effect that summons a totem only (the client data gives targets 41-44 to other summons, which keep
            // their radius, and the elemental totems' own 5 yards stand)
            float placement = radius;
            if (placement <= 0.0f && SummonEffectMakesTotem(*spellEffect, m_spellInfo->SpellIconID))
            {
                placement = Spells::kTotemPlacementDistance;
            }
            const Geometry::Vector3 near_ = PointNear(*m_caster, placement, angle);
            x = near_.x;
            y = near_.y;
            ClampToAllowedZ(*m_caster, x, y, z);
            // a point out of his sight or off a ledge: the totem stands on his own spot (the retail 4.3.4 sniff, build
            // 15595: 2 of 12 fire totems did after a landing)
            bool const inSight = HasLineOfSight(*m_caster, Geometry::Vector3(x, y, z));
            if (!Spells::TotemPointUsable(inSight, z, m_caster->Where().Z()))
            {
                x = m_caster->Where().X();
                y = m_caster->Where().Y();
                z = m_caster->Where().Z();
            }
            m_targets.setDestination(x, y, z);

            // Add Summoner
            targetUnitMap.push_back(m_caster);
            break;
        }
        case TARGET_SELF:
        case TARGET_SELF2:
            targetUnitMap.push_back(m_caster);
            break;
        case TARGET_RANDOM_ENEMY_CHAIN_IN_AREA:
        case TARGET_RANDOM_FRIEND_CHAIN_IN_AREA:
        case TARGET_RANDOM_UNIT_CHAIN_IN_AREA:
        {
            m_targets.m_targetMask = 0;
            unMaxTargets = EffectChainTarget;
            float max_range = radius + unMaxTargets * CHAIN_SPELL_JUMP_RADIUS;

            UnitList tempTargetUnitMap;

            switch (targetMode)
            {
                case TARGET_RANDOM_ENEMY_CHAIN_IN_AREA:
                {
                    MaNGOS::AnyAoETargetUnitInObjectRangeCheck u_check(m_caster, max_range);
                    MaNGOS::UnitListSearcher<MaNGOS::AnyAoETargetUnitInObjectRangeCheck> searcher(tempTargetUnitMap, u_check);
                    Cell::VisitAllObjects(m_caster, searcher, max_range);
                    break;
                }
                case TARGET_RANDOM_FRIEND_CHAIN_IN_AREA:
                {
                    MaNGOS::AnyFriendlyUnitInObjectRangeCheck u_check(m_caster, max_range);
                    MaNGOS::UnitListSearcher<MaNGOS::AnyFriendlyUnitInObjectRangeCheck> searcher(tempTargetUnitMap, u_check);
                    Cell::VisitAllObjects(m_caster, searcher, max_range);
                    break;
                }
                case TARGET_RANDOM_UNIT_CHAIN_IN_AREA:
                {
                    MaNGOS::AnyUnitInObjectRangeCheck u_check(m_caster, max_range);
                    MaNGOS::UnitListSearcher<MaNGOS::AnyUnitInObjectRangeCheck> searcher(tempTargetUnitMap, u_check);
                    Cell::VisitAllObjects(m_caster, searcher, max_range);
                    break;
                }
            }

            if (tempTargetUnitMap.empty())
            {
                break;
            }

            tempTargetUnitMap.sort(TargetDistanceOrderNear(m_caster));

            // Now to get us a random target that's in the initial range of the spell
            uint32 t = 0;
            UnitList::iterator itr = tempTargetUnitMap.begin();
            while (itr != tempTargetUnitMap.end() && (*itr)->Where().WithinDist(m_caster->Where(), radius))
            {
                ++t, ++itr;
            }

            if (!t)
            {
                break;
            }

            itr = tempTargetUnitMap.begin();
            std::advance(itr, urand(0, t - 1));
            Unit* pUnitTarget = *itr;
            targetUnitMap.push_back(pUnitTarget);

            tempTargetUnitMap.erase(itr);

            tempTargetUnitMap.sort(TargetDistanceOrderNear(pUnitTarget));

            t = unMaxTargets - 1;
            Unit* prev = pUnitTarget;
            UnitList::iterator next = tempTargetUnitMap.begin();

            while (t && next != tempTargetUnitMap.end())
            {
                if (!prev->Where().WithinDist((*next)->Where(), CHAIN_SPELL_JUMP_RADIUS))
                {
                    break;
                }

                if (!DisableMgr::IsLineOfSightIgnoredFor(m_spellInfo->ID) && !HasLineOfSight(*prev, **next))
                {
                    ++next;
                    continue;
                }

                if (!HasLineOfSight(*prev, **next)
                    || (m_spellInfo->HasAttribute(SPELL_ATTR_EX6_IGNORE_CC_TARGETS) && !(*next)->CanFreeMove()))
                {
                    ++next;
                    continue;
                }
                prev = *next;
                targetUnitMap.push_back(prev);
                tempTargetUnitMap.erase(next);
                tempTargetUnitMap.sort(TargetDistanceOrderNear(prev));
                next = tempTargetUnitMap.begin();
                --t;
            }
            break;
        }
        case TARGET_PET:
        {
            Pet* tmpUnit = m_caster->GetPet();
            if (!tmpUnit)
            {
                break;
            }
            targetUnitMap.push_back(tmpUnit);
            break;
        }
        case TARGET_CHAIN_DAMAGE:
        {
            if (EffectChainTarget <= 1)
            {
                if (Unit* pUnitTarget = m_caster->Casting().SelectMagnetTarget(m_targets.getUnitTarget(), this, effIndex))
                {
                    if (m_targets.getUnitTarget() && m_targets.getUnitTarget() != pUnitTarget)
                    {
                        m_spellFlags |= SPELL_FLAG_REDIRECTED;
                    }

                    m_targets.setUnitTarget(pUnitTarget);
                    targetUnitMap.push_back(pUnitTarget);
                }
            }
            else
            {
                Unit* pUnitTarget = m_targets.getUnitTarget();
                WorldObject* originalCaster = GetAffectiveCasterObject();
                if (!pUnitTarget || !originalCaster)
                {
                    break;
                }

                unMaxTargets = EffectChainTarget;

                float max_range;
                if (m_spellInfo->GetDmgClass() == SPELL_DAMAGE_CLASS_MELEE)
                {
                    max_range = radius;
                }
                else
                    // FIXME: This very like horrible hack and wrong for most spells
                {
                    max_range = radius + unMaxTargets * CHAIN_SPELL_JUMP_RADIUS;
                }

                UnitList tempTargetUnitMap;
                {
                    MaNGOS::AnyAoEVisibleTargetUnitInObjectRangeCheck u_check(pUnitTarget, originalCaster, max_range);
                    MaNGOS::UnitListSearcher<MaNGOS::AnyAoEVisibleTargetUnitInObjectRangeCheck> searcher(tempTargetUnitMap, u_check);
                    Cell::VisitAllObjects(m_caster, searcher, max_range);
                }

                if (tempTargetUnitMap.empty())
                {
                    break;
                }

                tempTargetUnitMap.sort(TargetDistanceOrderNear(pUnitTarget));

                if (*tempTargetUnitMap.begin() == pUnitTarget)
                {
                    tempTargetUnitMap.erase(tempTargetUnitMap.begin());
                }

                targetUnitMap.push_back(pUnitTarget);
                uint32 t = unMaxTargets - 1;
                Unit* prev = pUnitTarget;
                UnitList::iterator next = tempTargetUnitMap.begin();

                while (t && next != tempTargetUnitMap.end())
                {
                    if (!prev->Where().WithinDist((*next)->Where(), CHAIN_SPELL_JUMP_RADIUS))
                    {
                        break;
                    }

                    if (!DisableMgr::IsLineOfSightIgnoredFor(m_spellInfo->ID) && !HasLineOfSight(*prev, **next))
                    {
                        ++next;
                        continue;
                    }

                    prev = *next;
                    targetUnitMap.push_back(prev);
                    tempTargetUnitMap.erase(next);
                    tempTargetUnitMap.sort(TargetDistanceOrderNear(prev));
                    next = tempTargetUnitMap.begin();

                    --t;
                }
            }
            break;
        }
        case TARGET_ALL_ENEMY_IN_AREA:
            FillAreaTargets(targetUnitMap, radius, PUSH_DEST_CENTER, SPELL_TARGETS_AOE_DAMAGE);

            {
                SpellTargetAllEnemyInAreaContext ctx(m_caster, targetUnitMap, unMaxTargets);
                if (SpellHandlerRegistry::Game().Dispatch<SpellTargetAllEnemyInAreaSite>(m_spellInfo->ID, ctx).IsReturn())
                {
                    return;
                }
            }
            break;
        case TARGET_AREAEFFECT_INSTANT:
        {
            SpellTargets targetB = SPELL_TARGETS_AOE_DAMAGE;
            switch (spellEffect->Effect)
            {
                case SPELL_EFFECT_QUEST_COMPLETE:
                case SPELL_EFFECT_KILL_CREDIT_PERSONAL:
                case SPELL_EFFECT_KILL_CREDIT_GROUP:
                    targetB = SPELL_TARGETS_ALL;
                    break;
                default:
                    // Select friendly targets for positive effect
                    if (IsPositiveEffect(m_spellInfo, effIndex))
                    {
                        targetB = SPELL_TARGETS_FRIENDLY;
                    }
                    break;
            }

            UnitList tempTargetUnitMap;
            SpellScriptTargetStore::Bounds bounds = sSpellMgr.GetSpellScriptTargets(m_spellInfo->ID);

            // fill real target list if no spell script target defined
            FillAreaTargets(bounds.first != bounds.second ? tempTargetUnitMap : targetUnitMap,
                            radius, PUSH_DEST_CENTER, bounds.first != bounds.second ? SPELL_TARGETS_ALL : targetB);

            if (!tempTargetUnitMap.empty())
            {
                for (UnitList::const_iterator iter = tempTargetUnitMap.begin(); iter != tempTargetUnitMap.end(); ++iter)
                {
                    Creature* candidate = (*iter)->ToCreature();
                    if (!candidate)
                    {
                        continue;
                    }

                    for (SpellScriptTargetStore::const_iterator i_spellST = bounds.first; i_spellST != bounds.second; ++i_spellST)
                    {
                        if (i_spellST->CanNotHitWithSpellEffect(effIndex))
                        {
                            continue;
                        }

                        // only creature entries supported for this target type
                        if (i_spellST->type == SPELL_TARGET_TYPE_GAMEOBJECT)
                        {
                            continue;
                        }

                        if ((*iter)->GetEntry() == i_spellST->targetEntry)
                        {
                            if (i_spellST->type == SPELL_TARGET_TYPE_DEAD && candidate->IsCorpse())
                            {
                                targetUnitMap.push_back((*iter));
                            }
                            else if (i_spellST->type == SPELL_TARGET_TYPE_CREATURE && (*iter)->IsAlive())
                            {
                                targetUnitMap.push_back((*iter));
                            }

                            break;
                        }
                    }
                }
            }
            break;
        }
        case TARGET_AREAEFFECT_CUSTOM:
        {
            if (spellEffect && spellEffect->Effect == SPELL_EFFECT_PERSISTENT_AREA_AURA)
            {
                break;
            }
            else if (spellEffect && spellEffect->Effect == SPELL_EFFECT_SUMMON)
            {
                targetUnitMap.push_back(m_caster);
                break;
            }

            UnitList tempTargetUnitMap;
            SpellScriptTargetStore::Bounds bounds = sSpellMgr.GetSpellScriptTargets(m_spellInfo->ID);
            // fill real target list if no spell script target defined
            FillAreaTargets(bounds.first != bounds.second ? tempTargetUnitMap : targetUnitMap, radius, PUSH_DEST_CENTER, SPELL_TARGETS_ALL);

            if (!tempTargetUnitMap.empty())
            {
                for (UnitList::const_iterator iter = tempTargetUnitMap.begin(); iter != tempTargetUnitMap.end(); ++iter)
                {
                    Creature* candidate = (*iter)->ToCreature();
                    if (!candidate)
                    {
                        continue;
                    }

                    for (SpellScriptTargetStore::const_iterator i_spellST = bounds.first; i_spellST != bounds.second; ++i_spellST)
                    {
                        if (i_spellST->CanNotHitWithSpellEffect(effIndex))
                        {
                            continue;
                        }

                        // only creature entries supported for this target type
                        if (i_spellST->type == SPELL_TARGET_TYPE_GAMEOBJECT)
                        {
                            continue;
                        }

                        if ((*iter)->GetEntry() == i_spellST->targetEntry)
                        {
                            if (i_spellST->type == SPELL_TARGET_TYPE_DEAD && candidate->IsCorpse())
                            {
                                targetUnitMap.push_back((*iter));
                            }
                            else if (i_spellST->type == SPELL_TARGET_TYPE_CREATURE && (*iter)->IsAlive())
                            {
                                targetUnitMap.push_back((*iter));
                            }

                            break;
                        }
                    }
                }
            }
            else
            {
                // remove not targetable units if spell has no script targets
                for (UnitList::iterator itr = targetUnitMap.begin(); itr != targetUnitMap.end();)
                {
                    if (!(*itr)->IsTargetableForAttack(m_spellInfo->HasAttribute(SPELL_ATTR_EX3_CAST_ON_DEAD)))
                    {
                        targetUnitMap.erase(itr++);
                    }
                    else
                    {
                        ++itr;
                    }
                }
            }
            break;
        }
        case TARGET_AREAEFFECT_GO_AROUND_SOURCE:
        case TARGET_AREAEFFECT_GO_AROUND_DEST:
        case TARGET_GO_IN_FRONT_OF_CASTER_90:
        {
            float x, y, z;

            if (targetMode == TARGET_AREAEFFECT_GO_AROUND_SOURCE && (m_targets.m_targetMask & TARGET_FLAG_SOURCE_LOCATION))
            {
                m_targets.getSource(x, y, z);
            }
            else if (targetMode == TARGET_AREAEFFECT_GO_AROUND_DEST)
            {
                m_targets.getDestination(x, y, z);
            }
            else                                            // can also happen for GO_AROUND_SOURCE without SOURCE_LOCATION
            {
                x = m_caster->Where().X();
                y = m_caster->Where().Y();
                z = m_caster->Where().Z();
            }

            bool fixedTargetExist = false;
            SpellScriptTargetStore::Bounds bounds = sSpellMgr.GetSpellScriptTargets(m_spellInfo->ID);
            for (SpellScriptTargetStore::const_iterator i_spellST = bounds.first; i_spellST != bounds.second; ++i_spellST)
            {
                if (i_spellST->CanNotHitWithSpellEffect(effIndex))
                {
                    continue;
                }

                if (i_spellST->type == SPELL_TARGET_TYPE_GAMEOBJECT)
                {
                    fixedTargetExist = true;
                    // search all GO's with entry, within range of m_destN
                    MaNGOS::GameObjectEntryInPosRangeCheck go_check(*m_caster, i_spellST->targetEntry, x, y, z, radius);
                    MaNGOS::GameObjectListSearcher<MaNGOS::GameObjectEntryInPosRangeCheck> checker(tempTargetGOList, go_check);
                    Cell::VisitGridObjects(m_caster, checker, radius + GetSpellMaxRange(sSpellRangeStore.LookupEntry(m_spellInfo->RangeIndex)));
                }
            }

            if (!fixedTargetExist)
            {
                // Generic handling for spells that require GO-type 33
                if (spellEffect->Effect == SPELL_EFFECT_WMO_DAMAGE || spellEffect->Effect == SPELL_EFFECT_WMO_REPAIR || spellEffect->Effect == SPELL_EFFECT_WMO_CHANGE)
                {
                    MaNGOS::GameObjectTypeInPosRangeCheck go_check(*m_caster, GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING, x, y, z, radius, spellEffect->Effect == SPELL_EFFECT_WMO_DAMAGE, spellEffect->Effect == SPELL_EFFECT_WMO_REPAIR);
                    MaNGOS::GameObjectListSearcher<MaNGOS::GameObjectTypeInPosRangeCheck> checker(tempTargetGOList, go_check);
                    Cell::VisitGridObjects(m_caster, checker, radius + GetSpellMaxRange(sSpellRangeStore.LookupEntry(m_spellInfo->RangeIndex)));
                }
            }

            // Filter some targets for special target-type
            for (std::list<GameObject*>::iterator itr = tempTargetGOList.begin(); itr != tempTargetGOList.end();)
            {
                switch (targetMode)
                {
                    case TARGET_GO_IN_FRONT_OF_CASTER_90:
                        if (!m_caster->Where().HasInArc((*itr)->Where(), M_PI_F / 2))
                        {
                            tempTargetGOList.erase(itr++);
                            continue;
                        }
                        [[fallthrough]];
                    case TARGET_AREAEFFECT_GO_AROUND_SOURCE:
                    case TARGET_AREAEFFECT_GO_AROUND_DEST:
                    default:
                        ++itr;
                }
            }
            break;
        }
        case TARGET_ALL_ENEMY_IN_AREA_INSTANT:
        {
            // targets the ground, not the units in the area
            if (!spellEffect)
            {
                break;
            }

            switch(spellEffect->Effect)
            {
                case SPELL_EFFECT_PERSISTENT_AREA_AURA:
                    break;
                case SPELL_EFFECT_SUMMON:
                    targetUnitMap.push_back(m_caster);
                    break;
                default:
                    // every enemy in the area, the cast's own unit target among them (Mind Sear damages the target it
                    // is channelled at); a friendly target is no enemy and stays out
                    FillAreaTargets(targetUnitMap, radius, PUSH_DEST_CENTER, SPELL_TARGETS_AOE_DAMAGE);
                    break;
            }
            break;
        }
        case TARGET_DUELVSPLAYER_COORDINATES:
        {
            if (Unit* currentTarget = m_targets.getUnitTarget())
            {
                m_targets.setDestination(currentTarget->Where().X(), currentTarget->Where().Y(), currentTarget->Where().Z());
            }
            break;
        }
        case TARGET_ALL_PARTY_AROUND_CASTER:
        {
            if (m_caster->GetObjectGuid().IsPet())
            {
                // only affect pet and owner
                targetUnitMap.push_back(m_caster);
                if (Unit* owner = m_caster->GetOwner())
                {
                    targetUnitMap.push_back(owner);
                }
            }
            else
            {
                FillRaidOrPartyTargets(targetUnitMap, m_caster, m_caster, radius, false, true, true);
            }
            break;
        }
        case TARGET_ALL_PARTY_AROUND_CASTER_2:
        case TARGET_ALL_PARTY:
        {
            FillRaidOrPartyTargets(targetUnitMap, m_caster, m_caster, radius, false, true, true);
            break;
        }
        case TARGET_ALL_RAID_AROUND_CASTER:
        {
            if (m_spellInfo->ID == 57669)                   // Replenishment (special target selection)
            {
                // in arena, target should be only caster
                if (m_caster->GetMap()->IsBattleArena())
                {
                    targetUnitMap.push_back(m_caster);
                }
                else
                {
                    FillRaidOrPartyManaPriorityTargets(targetUnitMap, m_caster, m_caster, radius, 10, true, false, true);
                }
            }
            else
            {
                // the raid stat buffs reach the raid's players and no pets
                bool const withPets = !Spells::IsRaidStatBuffAura(m_spellInfo->ID);
                bool const withCaster = IsPositiveSpell(m_spellInfo->ID);
                FillRaidOrPartyTargets(targetUnitMap, m_caster, m_caster, radius, true, withPets, withCaster);
            }
            break;
        }
        case TARGET_SINGLE_FRIEND:
        case TARGET_SINGLE_FRIEND_2:
            if (m_targets.getUnitTarget())
            {
                targetUnitMap.push_back(m_targets.getUnitTarget());
            }
            break;
        case TARGET_NONCOMBAT_PET:
            if (Unit* target = m_targets.getUnitTarget())
                if (Pet* targetPet = ToPet(target))
                    if (targetPet->getPetType() == MINI_PET)
                    {
                        targetUnitMap.push_back(target);
                    }
            break;
        case TARGET_SUMMONER:
        {
            WorldObject* caster = GetAffectiveCasterObject();
            if (!caster)
            {
                return;
            }

            // a summoner or owner that has left the map is no target
            Creature* casterCreature = caster->ToCreature();
            if (casterCreature && casterCreature->IsTemporarySummon())
            {
                if (Unit* summoner = static_cast<TemporarySummon*>(casterCreature)->GetSummoner())
                {
                    targetUnitMap.push_back(summoner);
                }
            }
            else if (caster->GetTypeId() == TYPEID_GAMEOBJECT && !((GameObject*)caster)->HasStaticDBSpawnData())
            {
                if (Unit* owner = ((GameObject*)caster)->GetOwner())
                {
                    targetUnitMap.push_back(owner);
                }
            }
            else
            {
                sLog.outError("SPELL: Spell ID %u with target ID %u was used by non temporary summon object %s.", m_spellInfo->ID, targetMode, caster->GetGuidStr().c_str());
            }
            break;
        }
        case TARGET_CONTROLLED_VEHICLE:
            if (m_caster->IsBoarded() && m_caster->GetTransportInfo()->IsOnVehicle())
            {
                targetUnitMap.push_back((Unit*)m_caster->GetTransportInfo()->GetTransport());
            }
            break;
        case TARGET_VEHICLE_DRIVER:
            if (m_caster->IsVehicle())
                if (Unit* vehicleDriver = m_caster->GetCharmer())
                {
                    targetUnitMap.push_back(vehicleDriver);
                }
            break;
        case TARGET_VEHICLE_PASSENGER_0:
        case TARGET_VEHICLE_PASSENGER_1:
        case TARGET_VEHICLE_PASSENGER_2:
        case TARGET_VEHICLE_PASSENGER_3:
        case TARGET_VEHICLE_PASSENGER_4:
        case TARGET_VEHICLE_PASSENGER_5:
        case TARGET_VEHICLE_PASSENGER_6:
        case TARGET_VEHICLE_PASSENGER_7:
            if (m_caster->IsVehicle())
                if (Unit* passenger = m_caster->GetVehicleInfo()->GetPassenger(targetMode - TARGET_VEHICLE_PASSENGER_0))
                {
                    targetUnitMap.push_back(passenger);
                }
            break;
        case TARGET_CASTER_COORDINATES:
        {
            // Check original caster is GO - set its coordinates as src cast
            if (WorldObject* caster = GetCastingObject())
            {
                m_targets.setSource(caster->Where().X(), caster->Where().Y(), caster->Where().Z());
            }
            break;
        }
        case TARGET_ALL_HOSTILE_UNITS_AROUND_CASTER:
            FillAreaTargets(targetUnitMap, radius, PUSH_SELF_CENTER, SPELL_TARGETS_HOSTILE);
            break;
        case TARGET_ALL_FRIENDLY_UNITS_AROUND_CASTER:
        {
            SpellTargetAllFriendlyUnitsAroundCasterContext ctx(this, m_caster, targetUnitMap, radius);
            if (SpellHandlerRegistry::Game().Dispatch<SpellTargetAllFriendlyUnitsAroundCasterSite>(m_spellInfo->ID, ctx).IsMiss())
            {
                // selected friendly units (for casting objects) around casting object
                FillAreaTargets(targetUnitMap, radius, PUSH_SELF_CENTER, SPELL_TARGETS_FRIENDLY, GetCastingObject());
            }
            break;
        }
        case TARGET_ALL_FRIENDLY_UNITS_IN_AREA:
            // Death Pact (in fact selection by player selection)
            if (m_spellInfo->ID == 48743)
            {
                // checked in Spell::CheckCast
                if (m_caster->GetTypeId() == TYPEID_PLAYER)
                    if (Unit* target = m_caster->GetMap()->GetPet(m_caster->GetSelectionGuid()))
                    {
                        targetUnitMap.push_back(target);
                    }
            }
            // Wild Growth
            else if (m_spellInfo->GetSpellFamilyName() == SPELLFAMILY_DRUID && m_spellInfo->SpellIconID == 2864)
            {
                Unit* target = m_targets.getUnitTarget();
                if (!target)
                {
                    target = m_caster;
                }
                uint32 count = CalculateDamage(EFFECT_INDEX_2, m_caster); // stored in dummy effect, affected by mods

                FillRaidOrPartyHealthPriorityTargets(targetUnitMap, m_caster, target, radius, count, true, false, true);
            }
            else
            {
                FillAreaTargets(targetUnitMap, radius, PUSH_DEST_CENTER, SPELL_TARGETS_FRIENDLY);
            }
            break;
        // TARGET_SINGLE_PARTY means that the spells can only be casted on a party member and not on the caster (some seals, fire shield from imp, etc..)
        case TARGET_SINGLE_PARTY:
        {
            Unit* target = m_targets.getUnitTarget();
            // Those spells apparently can't be casted on the caster.
            if (target && target != m_caster)
            {
                // Can only be casted on group's members or its pets
                Group*  pGroup = NULL;

                Unit* owner = m_caster->GetCharmerOrOwner();
                Unit* targetOwner = target->GetCharmerOrOwner();
                if (owner)
                {
                    if (Player* ownerPlayer = owner->ToPlayer())
                    {
                        if (target == owner)
                        {
                            targetUnitMap.push_back(target);
                            break;
                        }
                        pGroup = ownerPlayer->GetGroup();
                    }
                }
                else if (Player* casterPlayer = m_caster->ToPlayer())
                {
                    if (targetOwner == m_caster && target->IsPet())
                    {
                        targetUnitMap.push_back(target);
                        break;
                    }
                    pGroup = casterPlayer->GetGroup();
                }

                if (pGroup)
                {
                    // Our target can also be a player's pet who's grouped with us or our pet. But can't be controlled player
                    if (targetOwner)
                    {
                        if (targetOwner->GetTypeId() == TYPEID_PLAYER &&
                            target->IsPet() &&
                            target->GetOwnerGuid() == targetOwner->GetObjectGuid() &&
                            pGroup->IsMember(targetOwner->GetObjectGuid()))
                        {
                            targetUnitMap.push_back(target);
                        }
                    }
                    // 1Our target can be a player who is on our group
                    else if (target->GetTypeId() == TYPEID_PLAYER && pGroup->IsMember(target->GetObjectGuid()))
                    {
                        targetUnitMap.push_back(target);
                    }
                }
            }
            break;
        }
        case TARGET_GAMEOBJECT:
            if (m_targets.getGOTarget())
            {
                AddGOTarget(m_targets.getGOTarget(), effIndex);
            }
            break;
        case TARGET_IN_FRONT_OF_CASTER:
        {
            SpellNotifyPushType pushType = PUSH_IN_FRONT;
            switch (m_spellInfo->SpellVisualID[0])            // Some spell require a different target fill
            {
                case 3879: pushType = PUSH_IN_BACK;     break;
                case 7441: pushType = PUSH_IN_FRONT_15; break;
                case 8669: pushType = PUSH_IN_FRONT_15; break;
            }
            FillAreaTargets(targetUnitMap, radius, pushType, SPELL_TARGETS_AOE_DAMAGE);
            break;
        }
        case TARGET_LARGE_FRONTAL_CONE:
            FillAreaTargets(targetUnitMap, radius, PUSH_IN_FRONT_90, SPELL_TARGETS_AOE_DAMAGE);
            break;
        case TARGET_FRIENDLY_FRONTAL_CONE:
        {
            // Target 59, the friends in a cone in front: the width is the spell's own angle, as target 104 reads it
            float const coneDegrees = ConeDegreesOf(*m_spellInfo);
            if (coneDegrees > 0.0f)
            {
                UnitList inRadius;
                FillAreaTargets(inRadius, radius, PUSH_SELF_CENTER, SPELL_TARGETS_FRIENDLY);
                KeepInCone(GetCastingObject(), coneDegrees, radius, inRadius, targetUnitMap);
            }
            else
            {
                FillAreaTargets(targetUnitMap, radius, PUSH_IN_FRONT_30, SPELL_TARGETS_FRIENDLY);
            }
            break;
        }
        case TARGET_NARROW_FRONTAL_CONE:
        case TARGET_NARROW_FRONTAL_CONE_2:
        {
            SpellTargets targetB = SPELL_TARGETS_AOE_DAMAGE;

            if (spellEffect->Effect == SPELL_EFFECT_SCRIPT_EFFECT)
            {
                targetB = SPELL_TARGETS_ALL;
            }

            UnitList tempTargetUnitMap;
            SpellScriptTargetStore::Bounds bounds = sSpellMgr.GetSpellScriptTargets(m_spellInfo->ID);

            // fill real target list if no spell script target defined
            FillAreaTargets(bounds.first != bounds.second ? tempTargetUnitMap : targetUnitMap,
                            radius, PUSH_IN_FRONT_15, bounds.first != bounds.second ? SPELL_TARGETS_ALL : targetB);

            if (!tempTargetUnitMap.empty())
            {
                for (UnitList::const_iterator iter = tempTargetUnitMap.begin(); iter != tempTargetUnitMap.end(); ++iter)
                {
                    Creature* candidate = (*iter)->ToCreature();
                    if (!candidate)
                    {
                        continue;
                    }

                    for (SpellScriptTargetStore::const_iterator i_spellST = bounds.first; i_spellST != bounds.second; ++i_spellST)
                    {
                        if (i_spellST->CanNotHitWithSpellEffect(effIndex))
                        {
                            continue;
                        }

                        // only creature entries supported for this target type
                        if (i_spellST->type == SPELL_TARGET_TYPE_GAMEOBJECT)
                        {
                            continue;
                        }

                        if ((*iter)->GetEntry() == i_spellST->targetEntry)
                        {
                            if (i_spellST->type == SPELL_TARGET_TYPE_DEAD && candidate->IsCorpse())
                            {
                                targetUnitMap.push_back((*iter));
                            }
                            else if (i_spellST->type == SPELL_TARGET_TYPE_CREATURE && (*iter)->IsAlive())
                            {
                                targetUnitMap.push_back((*iter));
                            }
                            break;
                        }
                    }
                }
            }
            break;
        }
        case TARGET_IN_FRONT_OF_CASTER_30:
        {
            // The client's target 104 ("enemies in a cone in front"): the width is the spell's own angle
            // (ConeDegreesOf); a spell with no angle keeps the 30 degree fill.
            float const coneDegrees = ConeDegreesOf(*m_spellInfo);
            if (coneDegrees > 0.0f)
            {
                UnitList inRadius;
                FillAreaTargets(inRadius, radius, PUSH_SELF_CENTER, SPELL_TARGETS_AOE_DAMAGE);
                KeepInCone(GetCastingObject(), coneDegrees, radius, inRadius, targetUnitMap);
            }
            else
            {
                FillAreaTargets(targetUnitMap, radius, PUSH_IN_FRONT_30, SPELL_TARGETS_AOE_DAMAGE);
            }
            break;
        }
        case TARGET_DUELVSPLAYER:
        {
            if (Unit* target = m_targets.getUnitTarget())
            {
                if (m_caster->IsFriendlyTo(target))
                {
                    targetUnitMap.push_back(target);
                }
                else
                {
                    if (Unit* pUnitTarget = m_caster->Casting().SelectMagnetTarget(target, this, effIndex))
                    {
                        if (target != pUnitTarget)
                        {
                            m_targets.setUnitTarget(pUnitTarget);
                            m_spellFlags |= SPELL_FLAG_REDIRECTED;
                        }
                        targetUnitMap.push_back(pUnitTarget);
                    }
                }
            }
            break;
        }
        case TARGET_GAMEOBJECT_ITEM:
            if (m_targets.getGOTargetGuid())
            {
                AddGOTarget(m_targets.getGOTarget(), effIndex);
            }
            else if (m_targets.getItemTarget())
            {
                AddItemTarget(m_targets.getItemTarget(), effIndex);
            }
            break;
        case TARGET_MASTER:
            if (Unit* owner = m_caster->GetCharmerOrOwner())
            {
                targetUnitMap.push_back(owner);
            }
            break;
        case TARGET_ALL_ENEMY_IN_AREA_CHANNELED:
            // targets the ground, not the units in the area
            if (spellEffect && spellEffect->Effect!=SPELL_EFFECT_PERSISTENT_AREA_AURA)
            {
                FillAreaTargets(targetUnitMap, radius, PUSH_DEST_CENTER, SPELL_TARGETS_AOE_DAMAGE);
            }
            break;
        case TARGET_MINION:
            if (spellEffect && spellEffect->Effect != SPELL_EFFECT_DUEL)
            {
                targetUnitMap.push_back(m_caster);
            }
            break;
        case TARGET_SINGLE_ENEMY:
        {
            if (Unit* pUnitTarget = m_caster->Casting().SelectMagnetTarget(m_targets.getUnitTarget(), this, effIndex))
            {
                if (m_targets.getUnitTarget() && m_targets.getUnitTarget() != pUnitTarget)
                {
                    m_spellFlags |= SPELL_FLAG_REDIRECTED;
                }

                m_targets.setUnitTarget(pUnitTarget);
                targetUnitMap.push_back(pUnitTarget);
            }
            break;
        }
        case TARGET_AREAEFFECT_PARTY:
        {
            Unit* owner = m_caster->GetCharmerOrOwner();
            Player* pTarget = NULL;

            if (owner)
            {
                targetUnitMap.push_back(m_caster);
                pTarget = owner->ToPlayer();
            }
            else if (m_caster->GetTypeId() == TYPEID_PLAYER)
            {
                if (Unit* target = m_targets.getUnitTarget())
                {
                    Player* targetPlayer = target->ToPlayer();
                    if (!targetPlayer)
                    {
                        if (target->IsPet())
                        {
                            Unit* targetOwner = target->GetOwner();
                            if (Player* targetOwnerPlayer = targetOwner ? targetOwner->ToPlayer() : NULL)
                            {
                                pTarget = targetOwnerPlayer;
                            }
                        }
                    }
                    else
                    {
                        pTarget = targetPlayer;
                    }
                }
            }

            Group* pGroup = pTarget ? pTarget->GetGroup() : NULL;

            if (pGroup)
            {
                uint8 subgroup = pTarget->GetSubGroup();

                for (GroupReference* itr = pGroup->GetFirstMember(); itr != NULL; itr = itr->next())
                {
                    Player* Target = itr->getSource();

                    // IsHostileTo check duel and controlled by enemy
                    if (Target && Target->GetSubGroup() == subgroup && !m_caster->IsHostileTo(Target))
                    {
                        if (InReach(*pTarget, *Target, radius))
                        {
                            targetUnitMap.push_back(Target);
                        }

                        if (Pet* pet = Target->GetPet())
                            if (InReach(*pTarget, *pet, radius))
                            {
                                targetUnitMap.push_back(pet);
                            }
                    }
                }
            }
            else if (owner)
            {
                if (InReach(*m_caster, *owner, radius))
                {
                    targetUnitMap.push_back(owner);
                }
            }
            else if (pTarget)
            {
                targetUnitMap.push_back(pTarget);

                if (Pet* pet = pTarget->GetPet())
                    if (InReach(*m_caster, *pet, radius))
                    {
                        targetUnitMap.push_back(pet);
                    }
            }
            break;
        }
        case TARGET_SCRIPT:
        {
            if (m_targets.getUnitTarget())
            {
                targetUnitMap.push_back(m_targets.getUnitTarget());
            }
            if (m_targets.getItemTarget())
            {
                AddItemTarget(m_targets.getItemTarget(), effIndex);
            }
            break;
        }
        case TARGET_SELF_FISHING:
            targetUnitMap.push_back(m_caster);
            break;
        case TARGET_CHAIN_HEAL:
        {
            Unit* pUnitTarget = m_targets.getUnitTarget();
            if (!pUnitTarget)
            {
                break;
            }

            if (EffectChainTarget <= 1)
            {
                targetUnitMap.push_back(pUnitTarget);
            }
            else
            {
                unMaxTargets = EffectChainTarget;
                float const jumpRadius = Spells::ChainJumpRadius(m_spellInfo->ID);
                float max_range = radius + unMaxTargets * jumpRadius;

                UnitList tempTargetUnitMap;

                FillAreaTargets(tempTargetUnitMap, max_range, PUSH_SELF_CENTER, SPELL_TARGETS_FRIENDLY);

                if (m_caster != pUnitTarget && std::find(tempTargetUnitMap.begin(), tempTargetUnitMap.end(), m_caster) == tempTargetUnitMap.end())
                {
                    tempTargetUnitMap.push_front(m_caster);
                }

                // His group (a pet counts with its owner), when the first target is in it: every jump stays in it
                Player const* casterPlayer = m_caster->GetCharmerOrOwnerPlayerOrPlayerItself();
                Group const* casterGroup = casterPlayer ? casterPlayer->GetGroup() : NULL;
                Player const* firstPlayer = pUnitTarget->GetCharmerOrOwnerPlayerOrPlayerItself();
                Group const* firstGroup = casterGroup && firstPlayer && firstPlayer->GetGroup() == casterGroup ? casterGroup : NULL;

                tempTargetUnitMap.remove(pUnitTarget);

                targetUnitMap.push_back(pUnitTarget);
                uint32 t = unMaxTargets - 1;
                Unit* prev = pUnitTarget;

                // Each jump takes, among the candidates within the jump radius of the previous target, in its sight
                // and hurt, the one missing the most health (Spells::ChainHealNextJump); the nearer one wins a tie.
                while (t)
                {
                    std::vector<Spells::ChainHealCandidate> candidates;
                    std::vector<UnitList::iterator> places;
                    for (UnitList::iterator it = tempTargetUnitMap.begin(); it != tempTargetUnitMap.end(); ++it)
                    {
                        Unit* candidate = *it;
                        // A totem holds a handful of health: a hurt one would win the pick
                        if (candidate->IsTotem())
                        {
                            continue;
                        }
                        Player const* member = candidate->GetCharmerOrOwnerPlayerOrPlayerItself();
                        Spells::ChainHealCandidate row;
                        row.health = candidate->GetHealth();
                        row.maxHealth = candidate->GetMaxHealth();
                        row.inGroup = !firstGroup || (member && member->GetGroup() == firstGroup);
                        row.withinJump = prev->Where().WithinDist(candidate->Where(), jumpRadius);
                        bool const eligible = row.inGroup && row.withinJump && row.maxHealth != 0 && row.health < row.maxHealth;
                        row.inSight = eligible && (DisableMgr::IsLineOfSightIgnoredFor(m_spellInfo->ID) || HasLineOfSight(*prev, *candidate));
                        row.distance = row.withinJump ? prev->Where().DistanceTo(candidate->Where()) : 0.0f;
                        candidates.push_back(row);
                        places.push_back(it);
                    }

                    int const pick = Spells::ChainHealNextJump(candidates);
                    UnitList::iterator best = pick < 0 ? tempTargetUnitMap.end() : places[size_t(pick)];

                    if (best == tempTargetUnitMap.end())
                    {
                        break;
                    }

                    prev = *best;
                    targetUnitMap.push_back(prev);
                    tempTargetUnitMap.erase(best);
                    --t;
                }
            }
            break;
        }
        case TARGET_CURRENT_ENEMY_COORDINATES:
        {
            Unit* currentTarget = m_targets.getUnitTarget();
            if (currentTarget)
            {
                targetUnitMap.push_back(currentTarget);
                m_targets.setDestination(currentTarget->Where().X(), currentTarget->Where().Y(), currentTarget->Where().Z());
            }
            break;
        }
        case TARGET_AREAEFFECT_PARTY_AND_CLASS:
        {
            Player* targetPlayer = m_targets.getUnitTarget() ? m_targets.getUnitTarget()->ToPlayer() : NULL;

            Group* pGroup = targetPlayer ? targetPlayer->GetGroup() : NULL;
            if (pGroup)
            {
                for (GroupReference* itr = pGroup->GetFirstMember(); itr != NULL; itr = itr->next())
                {
                    Player* Target = itr->getSource();

                    // IsHostileTo check duel and controlled by enemy
                    if (Target && InReach(*targetPlayer, *Target, radius) &&
                        targetPlayer->getClass() == Target->getClass() &&
                        !m_caster->IsHostileTo(Target))
                    {
                        targetUnitMap.push_back(Target);
                    }
                }
            }
            else if (m_targets.getUnitTarget())
            {
                targetUnitMap.push_back(m_targets.getUnitTarget());
            }
            break;
        }
        case TARGET_TABLE_X_Y_Z_COORDINATES:
        {
            if (SpellTargetPosition const* st = sSpellMgr.GetSpellTargetPosition(m_spellInfo->ID))
            {
                m_targets.setDestination(st->target_X, st->target_Y, st->target_Z);
                // TODO - maybe use an (internal) value for the map for neat far teleport handling

                // far-teleport spells are handled in SpellEffect, elsewise report an error about an unexpected map (spells are always locally)
                if (st->target_mapId != m_caster->GetMapId() && spellEffect && spellEffect->Effect != SPELL_EFFECT_TELEPORT_UNITS && spellEffect->Effect != SPELL_EFFECT_BIND)
                {
                    sLog.outError("SPELL: wrong map (%u instead %u) target coordinates for spell ID %u", st->target_mapId, m_caster->GetMapId(), m_spellInfo->ID);
                }
            }
            else
            {
                sLog.outError("SPELL: unknown target coordinates for spell ID %u", m_spellInfo->ID);
            }
            break;
        }
        case TARGET_INFRONT_OF_VICTIM:
        case TARGET_BEHIND_VICTIM:
        case TARGET_RIGHT_FROM_VICTIM:
        case TARGET_LEFT_FROM_VICTIM:
        {
            Unit* pTarget = NULL;

            // a summon the table names, cast at the caster himself, stands in front of him whatever he attacks or has
            // selected
            if (m_targets.getUnitTarget() == m_caster && Spells::SummonsBeforeCaster(m_spellInfo->ID))
            {
                pTarget = m_caster;
            }
            // explicit cast data from client or server-side cast
            // some spell at client send caster
            else if (m_targets.getUnitTarget() && m_targets.getUnitTarget() != m_caster)
            {
                pTarget = m_targets.getUnitTarget();
            }
            else if (m_caster->getVictim())
            {
                pTarget = m_caster->getVictim();
            }
            else if (m_caster->GetTypeId() == TYPEID_PLAYER)
            {
                pTarget = ObjectLookup::GetUnit(*m_caster, m_caster->GetSelectionGuid());

                // a player with no victim and no selection is the point himself, as a creature with a unit target is
                if (!pTarget)
                {
                    pTarget = m_caster;
                }
            }
            else if (m_targets.getUnitTarget())
            {
                pTarget = m_caster;
            }

            if (pTarget)
            {
                float angle = 0.0f;

                switch (targetMode)
                {
                    case TARGET_INFRONT_OF_VICTIM:                        break;
                    case TARGET_BEHIND_VICTIM:      angle = M_PI_F;       break;
                    case TARGET_RIGHT_FROM_VICTIM:  angle = -M_PI_F / 2;  break;
                    case TARGET_LEFT_FROM_VICTIM:   angle = M_PI_F / 2;   break;
                }

                float _target_x, _target_y, _target_z;
                ClosePointNear(*pTarget, _target_x, _target_y, _target_z, pTarget->Where().Extent(), radius, angle);
                if (HasLineOfSight(*pTarget, Geometry::Vector3(_target_x, _target_y, _target_z)))
                {
                    targetUnitMap.push_back(m_caster);
                    m_targets.setDestination(_target_x, _target_y, _target_z);
                }
            }
            break;
        }
        case TARGET_DYNAMIC_OBJECT_COORDINATES:
            // if parent spell create dynamic object extract area from it
            if (DynamicObject* dynObj = m_caster->Casting().GetDynObject(m_triggeredByAuraSpell ? m_triggeredByAuraSpell->ID : m_spellInfo->ID))
            {
                m_targets.setDestination(dynObj->Where().X(), dynObj->Where().Y(), dynObj->Where().Z());
            }
            // else use destination of target if no destination set (ie for Mind Sear - 53022)
            else if (!(m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION) && m_targets.m_targetMask & TARGET_FLAG_UNIT)
            {
                m_targets.setDestination(m_targets.m_destX, m_targets.m_destY, m_targets.m_destZ);
            }
            break;
        case TARGET_DYNAMIC_OBJECT_FRONT:
        case TARGET_DYNAMIC_OBJECT_BEHIND:
        case TARGET_DYNAMIC_OBJECT_LEFT_SIDE:
        case TARGET_DYNAMIC_OBJECT_RIGHT_SIDE:
        {
            if (!(m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION))
            {
                // General override, we don't want to use max spell range here.
                // Note: 0.0 radius is also for index 36. It is possible that 36 must be defined as
                // "at the base of", in difference to 0 which appear to be "directly in front of".
                // TODO: some summoned will make caster be half inside summoned object. Need to fix
                // that in the below code (nearpoint vs closepoint, etc).
                if (!spellEffect || spellEffect->GetRadiusIndex() == 0)
                {
                    radius = 0.0f;
                }

                if (m_spellInfo->ID == 50019)               // Hawk Hunting, problematic 50K radius
                {
                    radius = 10.0f;
                }

                float angle = m_caster->Where().Facing();
                switch (targetMode)
                {
                    case TARGET_DYNAMIC_OBJECT_FRONT:                           break;
                    case TARGET_DYNAMIC_OBJECT_BEHIND:      angle += M_PI_F;      break;
                    case TARGET_DYNAMIC_OBJECT_LEFT_SIDE:   angle += M_PI_F / 2;  break;
                    case TARGET_DYNAMIC_OBJECT_RIGHT_SIDE:  angle -= M_PI_F / 2;  break;
                }

                float x, y;
                const Geometry::Vector3 near_ = PointNear(*m_caster, radius + m_caster->Where().Extent(), angle);
                x = near_.x;
                y = near_.y;
                m_targets.setDestination(x, y, m_caster->Where().Z());
            }

            targetUnitMap.push_back(m_caster);
            break;
        }
        case TARGET_POINT_AT_NORTH:
        case TARGET_POINT_AT_SOUTH:
        case TARGET_POINT_AT_EAST:
        case TARGET_POINT_AT_WEST:
        case TARGET_POINT_AT_NE:
        case TARGET_POINT_AT_NW:
        case TARGET_POINT_AT_SE:
        case TARGET_POINT_AT_SW:
        {
            if (!(m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION))
            {
                Unit* currentTarget = m_targets.getUnitTarget() ? m_targets.getUnitTarget() : m_caster;
                float angle = currentTarget != m_caster ? currentTarget->Where().BearingTo(m_caster->Where()) : m_caster->Where().Facing();

                switch (targetMode)
                {
                    case TARGET_POINT_AT_NORTH:                         break;
                    case TARGET_POINT_AT_SOUTH: angle +=   M_PI_F;        break;
                    case TARGET_POINT_AT_EAST:  angle -=   M_PI_F / 2;    break;
                    case TARGET_POINT_AT_WEST:  angle +=   M_PI_F / 2;    break;
                    case TARGET_POINT_AT_NE:    angle -=   M_PI_F / 4;    break;
                    case TARGET_POINT_AT_NW:    angle +=   M_PI_F / 4;    break;
                    case TARGET_POINT_AT_SE:    angle -= 3 * M_PI_F / 4;    break;
                    case TARGET_POINT_AT_SW:    angle += 3 * M_PI_F / 4;    break;
                }

                float x, y;
                const Geometry::Vector3 near_ = PointNear(*currentTarget, radius + currentTarget->Where().Extent(), angle);
                x = near_.x;
                y = near_.y;
                m_targets.setDestination(x, y, currentTarget->Where().Z());
            }
            break;
        }
        case TARGET_DIRECTLY_FORWARD:
        {
            if (!(m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION))
            {
                SpellRangeEntry const* rEntry = sSpellRangeStore.LookupEntry(m_spellInfo->RangeIndex);
                float minRange = GetSpellMinRange(rEntry);
                float maxRange = GetSpellMaxRange(rEntry);
                float dist = minRange + rand_norm_f() * (maxRange - minRange);

                float _target_x, _target_y, _target_z;
                ClosePointNear(*m_caster, _target_x, _target_y, _target_z, m_caster->Where().Extent(), dist);
                m_targets.setDestination(_target_x, _target_y, _target_z);
            }

            targetUnitMap.push_back(m_caster);
            break;
        }
        case TARGET_EFFECT_SELECT:
        {
            // add here custom effects that need default target.
            // FOR EVERY TARGET TYPE THERE IS A DIFFERENT FILL!!
            if (!spellEffect)
            {
                break;
            }

            switch(spellEffect->Effect)
            {
                case SPELL_EFFECT_DUMMY:
                {
                    SpellTargetEffectDummyContext ctx(this, m_caster, m_spellInfo, m_targets, targetUnitMap);
                    if (SpellHandlerRegistry::Game().Dispatch<SpellTargetEffectDummySite>(m_spellInfo->ID, ctx).IsReturn())
                    {
                        return;
                    }
                    // Add AoE target-mask to self, if no target-dest provided already
                    if ((m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION) == 0)
                    {
                        m_targets.setDestination(m_caster->Where().X(), m_caster->Where().Y(), m_caster->Where().Z());
                    }
                    break;
                }
                case SPELL_EFFECT_BIND:
                case SPELL_EFFECT_RESURRECT:
                case SPELL_EFFECT_PARRY:
                case SPELL_EFFECT_BLOCK:
                case SPELL_EFFECT_CREATE_ITEM:
                case SPELL_EFFECT_WEAPON:
                case SPELL_EFFECT_TRIGGER_SPELL:
                case SPELL_EFFECT_TRIGGER_MISSILE:
                case SPELL_EFFECT_LEARN_SPELL:
                case SPELL_EFFECT_SKILL_STEP:
                case SPELL_EFFECT_PROFICIENCY:
                case SPELL_EFFECT_SUMMON_OBJECT_WILD:
                case SPELL_EFFECT_SELF_RESURRECT:
                case SPELL_EFFECT_REPUTATION:
                case SPELL_EFFECT_SEND_TAXI:
                    if (m_targets.getUnitTarget())
                    {
                        targetUnitMap.push_back(m_targets.getUnitTarget());
                    }
                    // Triggered spells have additional spell targets - cast them even if no explicit unit target is given (required for spell 50516 for example)
                    else if (spellEffect->Effect == SPELL_EFFECT_TRIGGER_SPELL)
                    {
                        targetUnitMap.push_back(m_caster);
                    }
                    break;
                case SPELL_EFFECT_SUMMON_PLAYER:
                    if (m_caster->GetTypeId() == TYPEID_PLAYER && m_caster->GetSelectionGuid())
                        if (Player* target = sPlayerRegistry.Find(m_caster->GetSelectionGuid()))
                        {
                            targetUnitMap.push_back(target);
                        }
                    break;
                case SPELL_EFFECT_RESURRECT_NEW:
                    if (m_targets.getUnitTarget())
                    {
                        targetUnitMap.push_back(m_targets.getUnitTarget());
                    }
                    if (m_targets.getCorpseTargetGuid())
                    {
                        if (Corpse* corpse = m_caster->GetMap()->GetCorpse(m_targets.getCorpseTargetGuid()))
                            if (Player* owner = sPlayerRegistry.Find(corpse->GetOwnerGuid()))
                            {
                                targetUnitMap.push_back(owner);
                            }
                    }
                    break;
                case SPELL_EFFECT_TELEPORT_UNITS:
                case SPELL_EFFECT_SUMMON:
                case SPELL_EFFECT_SUMMON_CHANGE_ITEM:
                case SPELL_EFFECT_TRANS_DOOR:
                case SPELL_EFFECT_SUMMON_OBJECT_SLOT:   // a slot object at the caster's feet (48018 Demonic Circle: Summon)
                case SPELL_EFFECT_ADD_FARSIGHT:
                case SPELL_EFFECT_APPLY_GLYPH:
                case SPELL_EFFECT_STUCK:
                case SPELL_EFFECT_BREAK_PLAYER_TARGETING:
                case SPELL_EFFECT_SUMMON_ALL_TOTEMS:
                case SPELL_EFFECT_FEED_PET:
                case SPELL_EFFECT_DESTROY_ALL_TOTEMS:
                case SPELL_EFFECT_SKILL:
                    targetUnitMap.push_back(m_caster);
                    break;
                case SPELL_EFFECT_PERSISTENT_AREA_AURA:
                    if (Unit* currentTarget = m_targets.getUnitTarget())
                    {
                        m_targets.setDestination(currentTarget->Where().X(), currentTarget->Where().Y(), currentTarget->Where().Z());
                    }
                    break;
                case SPELL_EFFECT_LEARN_PET_SPELL:
                    if (Pet* pet = m_caster->GetPet())
                    {
                        targetUnitMap.push_back(pet);
                    }
                    break;
                case SPELL_EFFECT_ENCHANT_ITEM:
                case SPELL_EFFECT_ENCHANT_ITEM_TEMPORARY:
                case SPELL_EFFECT_ENCHANT_ITEM_PRISMATIC:
                case SPELL_EFFECT_DISENCHANT:
                case SPELL_EFFECT_PROSPECTING:
                case SPELL_EFFECT_MILLING:
                    if (m_targets.getItemTarget())
                    {
                        AddItemTarget(m_targets.getItemTarget(), effIndex);
                    }
                    break;
                case SPELL_EFFECT_APPLY_AURA:
                    switch(spellEffect->EffectAura)
                    {
                        case SPELL_AURA_ADD_FLAT_MODIFIER:  // some spell mods auras have 0 target modes instead expected TARGET_SELF(1) (and present for other ranks for same spell for example)
                        case SPELL_AURA_ADD_PCT_MODIFIER:
                            targetUnitMap.push_back(m_caster);
                            break;
                        default:                            // apply to target in other case
                            if (m_targets.getUnitTarget())
                            {
                                targetUnitMap.push_back(m_targets.getUnitTarget());
                            }
                            break;
                    }
                    break;
                case SPELL_EFFECT_APPLY_AREA_AURA_PARTY:
                    // AreaAura
                    if ((m_spellInfo->Attributes == (SPELL_ATTR_NOT_SHAPESHIFT | SPELL_ATTR_DONT_AFFECT_SHEATH_STATE | SPELL_ATTR_CASTABLE_WHILE_MOUNTED | SPELL_ATTR_CASTABLE_WHILE_SITTING)) || (m_spellInfo->Attributes == SPELL_ATTR_NOT_SHAPESHIFT))
                    {
                        SetTargetMap(effIndex, TARGET_AREAEFFECT_PARTY, targetUnitMap);
                    }
                    break;
                case SPELL_EFFECT_SKIN_PLAYER_CORPSE:
                    if (m_targets.getUnitTarget())
                    {
                        targetUnitMap.push_back(m_targets.getUnitTarget());
                    }
                    else if (m_targets.getCorpseTargetGuid())
                    {
                        if (Corpse* corpse = m_caster->GetMap()->GetCorpse(m_targets.getCorpseTargetGuid()))
                            if (Player* owner = sPlayerRegistry.Find(corpse->GetOwnerGuid()))
                            {
                                targetUnitMap.push_back(owner);
                            }
                    }
                    break;
                default:
                    break;
            }
            break;
        }
        default:
            // sLog.outError( "SPELL: Unknown implicit target (%u) for spell ID %u", targetMode, m_spellInfo->Id );
            break;
    }

    SelectTargetsContext selectTargetsCtx(*m_caster, *m_spellInfo, effIndex, targetMode, targetUnitMap, unMaxTargets,
                                          m_targets.getUnitTarget(), this, radius, &m_scriptWord);
    bool const targetsFinal = SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(m_spellInfo->ID, selectTargetsCtx).IsReturn();

    // remove caster from the list if required by attribute
    if (!targetsFinal && m_spellInfo->HasAttribute(SPELL_ATTR_EX_CANT_TARGET_SELF))
    {
        const SpellEffectEntry* spellEffect = m_spellInfo->GetSpellEffect(effIndex);

        if (targetMode != TARGET_SELF && targetMode != TARGET_SELF2 && (spellEffect && spellEffect->Effect != SPELL_EFFECT_SUMMON))
        {
            targetUnitMap.remove(m_caster);
        }
    }

    if (!targetsFinal && unMaxTargets && targetUnitMap.size() > unMaxTargets)
    {
        // make sure one unit is always removed per iteration
        uint32 removed_utarget = 0;
        for (UnitList::iterator itr = targetUnitMap.begin(), next; itr != targetUnitMap.end(); itr = next)
        {
            next = itr;
            ++next;
            if (!*itr)
            {
                continue;
            }
            if ((*itr) == m_targets.getUnitTarget())
            {
                targetUnitMap.erase(itr);
                removed_utarget = 1;
                //        break;
            }
        }
        // remove random units from the map
        while (targetUnitMap.size() > unMaxTargets - removed_utarget)
        {
            uint32 poz = urand(0, targetUnitMap.size() - 1);
            for (UnitList::iterator itr = targetUnitMap.begin(); itr != targetUnitMap.end(); ++itr, --poz)
            {
                if (!*itr)
                {
                    continue;
                }

                if (!poz)
                {
                    targetUnitMap.erase(itr);
                    break;
                }
            }
        }
        // the player's target will always be added to the map
        if (removed_utarget && m_targets.getUnitTarget())
        {
            targetUnitMap.push_back(m_targets.getUnitTarget());
        }
    }
    if (!tempTargetGOList.empty())                          // GO CASE
    {
        if (unMaxTargets && tempTargetGOList.size() > unMaxTargets)
        {
            // make sure one go is always removed per iteration
            uint32 removed_utarget = 0;
            for (std::list<GameObject*>::iterator itr = tempTargetGOList.begin(), next; itr != tempTargetGOList.end(); itr = next)
            {
                next = itr;
                ++next;
                if (!*itr)
                {
                    continue;
                }
                if ((*itr) == m_targets.getGOTarget())
                {
                    tempTargetGOList.erase(itr);
                    removed_utarget = 1;
                    //        break;
                }
            }
            // remove random units from the map
            while (tempTargetGOList.size() > unMaxTargets - removed_utarget)
            {
                uint32 poz = urand(0, tempTargetGOList.size() - 1);
                for (std::list<GameObject*>::iterator itr = tempTargetGOList.begin(); itr != tempTargetGOList.end(); ++itr, --poz)
                {
                    if (!*itr)
                    {
                        continue;
                    }

                    if (!poz)
                    {
                        tempTargetGOList.erase(itr);
                        break;
                    }
                }
            }
        }
        // Add resulting GOs as GOTargets
        for (std::list<GameObject*>::iterator iter = tempTargetGOList.begin(); iter != tempTargetGOList.end(); ++iter)
        {
            AddGOTarget(*iter, effIndex);
        }
    }
}
