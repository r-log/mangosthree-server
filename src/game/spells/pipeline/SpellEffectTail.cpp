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

#include <utility>
#include <algorithm>
#include "spells/data/tables/AuraRuleTables.h"
#include "Platform/Define.h"
#include "Common/TimeConstants.h"
#include "Utilities/MathDefines.h"
#include <vector>
#include <list>
#include <ctime>
#include "Database/DatabaseEnv.h"
#include "spells/pipeline/SpellEffectNotices.h"
#include "Log/Log.h"
#include "data/hooks/GameConfig.h"
#include "data/world/ObjectMgr.h"
#include "spells/data/SpellMgr.h"
#include "entities/player/Player.h"
#include "entities/player/spells/RuneMgr.h"
#include "entities/unit/Unit.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/auras/SpellAuras.h"
#include "social/groups/Group.h"
#include "data/dbc/SharedDefines.h"
#include "entities/creature/Pet.h"
#include "entities/gameobject/GameObject.h"
#include "entities/object/GossipDef.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Totem.h"
#include "ai/CreatureAI.h"
#include "data/records/Language.h"
#include "Utilities/Util.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "Geometry/Vector3.h"
#include "economy/LootMgr.h"
#include "entities/motion/MotionMaster.h"
#include <random>
#include "spells/handlers/SpellEffectTailHandlers.h"
#include "maps/GridMap.h"
#include "entities/player/world/PlayerTaxi.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "combat/HostileRefManager.h"
#include "combat/ThreatManager.h"
#include "entities/unit/CharmInfo.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitCasting.h"

/**
 * @brief Removes from the target the holders that carry the effect's mechanic. For the mount mechanic every such
 * holder goes, whatever the effect's value: a mount dispel always dismounts. For any other mechanic at most as many go
 * as the effect's value (after the caster's spell modifiers) says, and a value of 0 removes none, but for one effect
 * (Spells::DispelMechanicCount). The holders go one at
 * a time, in the order of the target's holder map. Blazing Speed removes up to 100 roots and, with Molten Shields'
 * modifier on its third effect, up to 100 snares; Tremor Totem's pulse (8146) and Earthen Power (59566) take every
 * holder of their mechanics through their effect-value rows (shaman/totems/TremorTotem.cpp, EarthbindTotem.cpp).
 *
 * @param effect The effect, whose misc value is the mechanic.
 */
void Spell::EffectDispelMechanic(SpellEffectEntry const* effect)
{
    if (!unitTarget)
    {
        return;
    }

    uint32 mechanic = effect->EffectMiscValue_0;
    bool const dismount = mechanic == MECHANIC_MOUNT;

    int32 left = Spells::DispelMechanicCount(m_spellInfo->ID, effect->EffectIndex, damage);
    if (!dismount && left <= 0)
    {
        return;
    }

    UnitAuras::SpellAuraHolderMap& Auras = unitTarget->Auras().GetSpellAuraHolderMap();
    for (UnitAuras::SpellAuraHolderMap::iterator iter = Auras.begin(), next; iter != Auras.end(); iter = next)
    {
        next = iter;
        ++next;
        if (iter->second->HasMechanic(mechanic))
        {
            unitTarget->Auras().RemoveSpellAuraHolder(iter->second);
            if ((!dismount && --left == 0) || Auras.empty())
            {
                break;
            }
            next = Auras.begin();
        }
    }
}

/**
 * @brief Restores the caster's dead pet and revives it with percentage-based health.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectSummonDeadPet(SpellEffectEntry const* /*effect*/)
{
    Player* _player = m_caster->ToPlayer();
    if (!_player)
    {
        return;
    }
    Pet* pet = _player->GetPet();
    bool const corpseGone = !pet;
    if (corpseGone)
    {
        // his dead pet comes back from its row, dead and beside him, and is revived like one whose corpse still lies
        uint32 const petNumber = Pet::DeadPetNumberOf(*_player);
        if (!petNumber)
        {
            return;
        }
        pet = new Pet;
        if (!pet->LoadPetFromDB(_player, 0, petNumber, true))
        {
            delete pet;
            return;
        }
    }
    if (pet->IsAlive())
    {
        return;
    }

    if (_player->Where().DistanceTo(pet->Where()) >= 2.0f)
    {
        float px, py, pz;
        ClosePointNear(*m_caster, px, py, pz, pet->Where().Extent());
        ((Unit*)pet)->NearTeleportTo(px, py, pz, -m_caster->Where().Facing());
    }

    pet->SetUInt32Value(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_NONE);
    pet->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE);
    pet->SetDeathState(ALIVE);
    pet->clearUnitState(UNIT_STAT_ALL_STATE);
    pet->GetMotionMaster()->ClearPublished();   // the wipe takes the published state with the bits (P5-C2)
    pet->GetMotionMaster()->ClearAllLatches();   // and every latch, as it cleared their bits (P5-C3)
    pet->SetHealth(uint32(pet->GetMaxHealth() * (float(damage) / 100)));

    pet->AIM_Initialize();

    // the action bar is not removed at death, so a revive sends none; a pet loaded dead has sent the bar of a dead one
    if (corpseGone)
    {
        _player->PetSpellInitialize();
    }
    pet->SavePetToDB(PET_SAVE_AS_CURRENT);
}

void Spell::EffectSummonAllTotems(SpellEffectEntry const* effect)
{
    Player* casterPlayer = m_caster->ToPlayer();
    if (!casterPlayer)
    {
        return;
    }

    int32 start_button = ACTION_BUTTON_SHAMAN_TOTEMS_BAR + effect->EffectMiscValue_0;
    int32 amount_buttons = effect->EffectMiscValue_1;

    for (int32 slot = 0; slot < amount_buttons; ++slot)
        if (ActionButton const* actionButton = casterPlayer->GetActionButton(start_button + slot))
            if (actionButton->GetType() == ACTION_BUTTON_SPELL)
                if (uint32 spell_id = actionButton->GetAction())
                {
                    // Each totem costs what its own cast would (the percent of base mana, Totemic Focus applied), which a
                    // triggered cast does not take: a totem the caster cannot pay for is skipped, a totem that lands is
                    // paid for and remembers the cost for Totemic Recall.
                    SpellEntry const* totemInfo = sSpellStore.LookupEntry(spell_id);
                    uint32 const cost = totemInfo ? CalculatePowerCost(totemInfo, m_caster, this) : 0;
                    if (!Totem::CallOfTheElementsCharge(m_caster->GetPower(POWER_MANA), cost))
                    {
                        continue;
                    }
                    ObjectGuid before[MAX_TOTEM_SLOT];
                    for (int totemSlot = 0; totemSlot < MAX_TOTEM_SLOT; ++totemSlot)
                    {
                        if (Totem* standing = m_caster->GetTotem(TotemSlot(totemSlot)))
                        {
                            before[totemSlot] = standing->GetObjectGuid();
                        }
                    }
                    m_caster->CastSpell(unitTarget, spell_id, true);
                    bool landed = false;
                    for (int totemSlot = 0; totemSlot < MAX_TOTEM_SLOT; ++totemSlot)
                    {
                        Totem* placed = m_caster->GetTotem(TotemSlot(totemSlot));
                        if (placed && placed->GetObjectGuid() != before[totemSlot])
                        {
                            placed->SetSummonCost(cost);
                            landed = true;
                        }
                    }
                    if (landed && cost)
                    {
                        m_caster->ModifyPower(POWER_MANA, -int32(cost));
                    }
                }
}

/**
 * @brief Unsummons all totems currently owned by the caster and gives back a share of the mana each one cost.
 *
 * The share is the effect's value in percent of the mana the cast that summoned the totem took (Totem::SummonCost: the
 * cost the cast reckoned, its modifiers applied; Call of the Elements stores the cost it took on each totem its triggered
 * casts put down, while any other triggered cast stores none). The shares of all his totems are added unrounded and
 * the sum rounded once to the nearest point (Totem::RecallRefund of the summed cost).
 *
 * @param effect Unused effect index.
 */
void Spell::EffectDestroyAllTotems(SpellEffectEntry const* /*effect*/)
{
    uint32 cost = 0;
    for (int slot = 0;  slot < MAX_TOTEM_SLOT; ++slot)
    {
        if (Totem* totem = m_caster->GetTotem(TotemSlot(slot)))
        {
            cost += totem->SummonCost();
            totem->UnSummon();
        }
    }
    int32 mana = int32(Totem::RecallRefund(cost, damage));

    if (mana)
    {
        m_caster->CastCustomSpell(m_caster, 39104, &mana, NULL, NULL, true);
    }
}

void Spell::EffectBreakPlayerTargeting (SpellEffectEntry const* /*effect*/)
{
    if (!unitTarget)
    {
        return;
    }

    sSpellEffectNotices.ClearTarget(*unitTarget);
}

/**
 * @brief Removes a fixed number of durability points from one or more player items.
 *
 * @param effect The effect index containing the inventory slot selector.
 */
void Spell::EffectDurabilityDamage(SpellEffectEntry const* effect)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    int32 slot = effect->EffectMiscValue_0;

    // FIXME: some spells effects have value -1/-2
    // Possibly its mean -1 all player equipped items and -2 all items
    if (slot < 0)
    {
        unitTargetPlayer->DurabilityPointsLossAll(damage, (slot < -1));
        return;
    }

    // invalid slot value
    if (slot >= INVENTORY_SLOT_BAG_END)
    {
        return;
    }

    if (Item* item = unitTargetPlayer->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
    {
        unitTargetPlayer->DurabilityPointsLoss(item, damage);
    }
}

/**
 * @brief Removes a percentage of durability from one or more player items.
 *
 * @param effect The effect index containing the inventory slot selector.
 */
void Spell::EffectDurabilityDamagePCT(SpellEffectEntry const* effect)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    int32 slot = effect->EffectMiscValue_0;

    // FIXME: some spells effects have value -1/-2
    // Possibly its mean -1 all player equipped items and -2 all items
    if (slot < 0)
    {
        unitTargetPlayer->DurabilityLossAll(double(damage) / 100.0f, (slot < -1));
        return;
    }

    // invalid slot value
    if (slot >= INVENTORY_SLOT_BAG_END)
    {
        return;
    }

    if (damage <= 0)
    {
        return;
    }

    if (Item* item = unitTargetPlayer->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
    {
        unitTargetPlayer->DurabilityLoss(item, double(damage) / 100.0f);
    }
}

/**
 * @brief Modifies the caster's threat on the target by a percentage.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectModifyThreatPercent(SpellEffectEntry const* /*effect*/)
{
    if (!unitTarget)
    {
        return;
    }

    unitTarget->Combat().GetThreatManager().modifyThreatPercent(m_caster, damage);
}

/**
 * @brief Summons a transmitted game object such as fishing nodes, rituals, or spell casters.
 *
 * @param effect The effect index containing the game object entry.
 */
void Spell::EffectTransmitted(SpellEffectEntry const* effect)
{
    uint32 name_id = effect->EffectMiscValue_0;

    SpellEffectTransmittedContext ctx(m_caster, name_id);
    if (SpellHandlerRegistry::Game().Dispatch<SpellEffectTransmittedSite>(m_spellInfo->ID, ctx).IsReturn())
    {
        return;
    }

    GameObjectInfo const* goinfo = ObjectMgr::GetGameObjectInfo(name_id);

    if (!goinfo)
    {
        sLog.outErrorDb("Gameobject (Entry: %u) not exist and not created at spell (ID: %u) cast", name_id, m_spellInfo->ID);
        return;
    }

    float fx, fy, fz;

    if (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION)
    {
        m_targets.getDestination(fx, fy, fz);
    }
    // FIXME: this can be better check for most objects but still hack
    else if (effect->GetRadiusIndex() && m_spellInfo->Speed == 0)
    {
        float dis = GetSpellRadius(sSpellRadiusStore.LookupEntry(effect->GetRadiusIndex()));
        ClosePointNear(*m_caster, fx, fy, fz, DEFAULT_WORLD_OBJECT_SIZE, dis);
    }
    else
    {
        float min_dis = GetSpellMinRange(sSpellRangeStore.LookupEntry(m_spellInfo->RangeIndex));
        float max_dis = GetSpellMaxRange(sSpellRangeStore.LookupEntry(m_spellInfo->RangeIndex));
        float dis = rand_norm_f() * (max_dis - min_dis) + min_dis;

        // special code for fishing bobber (TARGET_SELF_FISHING), should not try to avoid objects
        // nor try to find ground level, but randomly vary in angle
        if (goinfo->type == GAMEOBJECT_TYPE_FISHINGNODE)
        {
            // calculate angle variation for roughly equal dimensions of target area
            float max_angle = (max_dis - min_dis) / (max_dis + m_caster->Where().Extent());
            float angle_offset = max_angle * (rand_norm_f() - 0.5f);
            const Geometry::Vector3 near_ = PointNear(*m_caster, dis + m_caster->Where().Extent(), m_caster->Where().Facing() + angle_offset);
            fx = near_.x;
            fy = near_.y;

            // the probe has the bobber's x, y but the caster's height, which from a bank or a dock is above the
            // surface: any liquid under the column there will do, while IsInWater accepts only one over the probe
            GridMapLiquidData liqData;
            if (m_caster->GetTerrain()->getLiquidStatus(fx, fy, m_caster->Where().Z() + 1.f, MAP_ALL_LIQUIDS,
                    &liqData) == LIQUID_MAP_NO_WATER)
            {
                SendCastResult(SPELL_FAILED_NOT_FISHABLE);
                SendChannelUpdate(0);
                return;
            }

            fz = liqData.level;
            // finally, check LoS
            if (!HasLineOfSight(*m_caster, Geometry::Vector3(fx, fy, fz)))
            {
                SendCastResult(SPELL_FAILED_LINE_OF_SIGHT);
                SendChannelUpdate(0);
                return;
            }
        }
        else
        {
            ClosePointNear(*m_caster, fx, fy, fz, DEFAULT_WORLD_OBJECT_SIZE, dis);
        }
    }

    Map* cMap = m_caster->GetMap();

    // if gameobject is summoning object, it should be spawned right on caster's position
    if (goinfo->type == GAMEOBJECT_TYPE_SUMMONING_RITUAL)
    {
        fx = m_caster->Where().X();
        fy = m_caster->Where().Y();
        fz = m_caster->Where().Z();
    }

    GameObject* pGameObj = new GameObject;

    if (!pGameObj->Create(cMap->GenerateLocalLowGuid(HIGHGUID_GAMEOBJECT), name_id, cMap,
                          m_caster->GetPhaseMask(), fx, fy, fz, m_caster->Where().Facing()))
    {
        delete pGameObj;
        return;
    }

    int32 duration = m_duration;

    switch (goinfo->type)
    {
        case GAMEOBJECT_TYPE_FISHINGNODE:
        {
            m_caster->SetChannelObjectGuid(pGameObj->GetObjectGuid());
            m_caster->Casting().AddGameObject(pGameObj);              // will removed at spell cancel

            // end time of range when possible catch fish (FISHING_BOBBER_READY_TIME..GetDuration(m_spellInfo))
            // start time == fish-FISHING_BOBBER_READY_TIME (0..GetDuration(m_spellInfo)-FISHING_BOBBER_READY_TIME)
            int32 lastSec = 0;
            switch (urand(0, 3))
            {
                case 0: lastSec =  3; break;
                case 1: lastSec =  7; break;
                case 2: lastSec = 13; break;
                case 3: lastSec = 17; break;
            }

            duration = duration - lastSec * IN_MILLISECONDS + FISHING_BOBBER_READY_TIME * IN_MILLISECONDS;
            break;
        }
        case GAMEOBJECT_TYPE_SUMMONING_RITUAL:
        {
            if (Player* casterPlayer = m_caster->ToPlayer())
            {
                pGameObj->AddUniqueUse(casterPlayer);
                m_caster->Casting().AddGameObject(pGameObj);          // will removed at spell cancel
            }
            break;
        }
        case GAMEOBJECT_TYPE_SPELLCASTER:
        {
            m_caster->Casting().AddGameObject(pGameObj);
            break;
        }
        case GAMEOBJECT_TYPE_FISHINGHOLE:
        case GAMEOBJECT_TYPE_CHEST:
        default:
            break;
    }

    pGameObj->SetRespawnTime(duration > 0 ? duration / IN_MILLISECONDS : 0);

    pGameObj->SetOwnerGuid(m_caster->GetObjectGuid());

    pGameObj->SetUInt32Value(GAMEOBJECT_LEVEL, m_caster->getLevel());
    pGameObj->SetSpellId(m_spellInfo->ID);

    DEBUG_LOG("AddObject at SpellEffectTail.cpp EffectTransmitted");
    // m_caster->AddGameObject(pGameObj);
    // m_ObjToDel.push_back(pGameObj);

    cMap->Add(pGameObj);

    pGameObj->SummonLinkedTrapIfAny();

    if (m_caster->GetTypeId() == TYPEID_UNIT && m_caster->AI())
    {
        m_caster->AI()->JustSummoned(pGameObj);
    }
    if (m_originalCaster && m_originalCaster != m_caster && m_originalCaster->GetTypeId() == TYPEID_UNIT && m_originalCaster->AI())
    {
        m_originalCaster->AI()->JustSummoned(pGameObj);
    }
}

void Spell::EffectProspecting(SpellEffectEntry const* /*effect*/)
{
    Player* p_caster = m_caster->ToPlayer();
    if (!p_caster || !itemTarget)
    {
        return;
    }


    if (sGameConfig.getConfig(CONFIG_BOOL_SKILL_PROSPECTING))
    {
        uint32 SkillValue = p_caster->GetPureSkillValue(SKILL_JEWELCRAFTING);
        uint32 reqSkillValue = itemTarget->GetProto()->RequiredSkillRank;
        p_caster->UpdateGatherSkill(SKILL_JEWELCRAFTING, SkillValue, reqSkillValue);
    }

    p_caster->SendLoot(itemTarget->GetObjectGuid(), LOOT_PROSPECTING);
}

void Spell::EffectMilling(SpellEffectEntry const* /*effect*/)
{
    Player* p_caster = m_caster->ToPlayer();
    if (!p_caster || !itemTarget)
    {
        return;
    }


    if (sGameConfig.getConfig(CONFIG_BOOL_SKILL_MILLING))
    {
        uint32 SkillValue = p_caster->GetPureSkillValue(SKILL_INSCRIPTION);
        uint32 reqSkillValue = itemTarget->GetProto()->RequiredSkillRank;
        p_caster->UpdateGatherSkill(SKILL_INSCRIPTION, SkillValue, reqSkillValue);
    }

    p_caster->SendLoot(itemTarget->GetObjectGuid(), LOOT_MILLING);
}

void Spell::EffectSkill(SpellEffectEntry const* /*effect*/)
{
    DEBUG_LOG("WORLD: SkillEFFECT");
}

/**
 * @brief Fully resurrects a dead player target as part of a spirit heal effect.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectSpiritHeal(SpellEffectEntry const* /*effect*/)
{
    // TODO player can't see the heal-animation - he should respawn some ticks later
    if (!unitTarget || unitTarget->IsAlive())
    {
        return;
    }
    Player* unitTargetPlayer = unitTarget->ToPlayer();
    if (!unitTargetPlayer)
    {
        return;
    }
    if (!unitTarget->IsInWorld())
    {
        return;
    }
    if (m_spellInfo->ID == 22012 && !unitTarget->Auras().HasAura(2584))
    {
        return;
    }

    unitTargetPlayer->ResurrectPlayer(1.0f);
    unitTargetPlayer->SpawnCorpseBones();
}

// remove insignia spell effect
void Spell::EffectSkinPlayerCorpse(SpellEffectEntry const* /*effect*/)
{
    Player* const targetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;

    Player* const casterPlayer = m_caster->ToPlayer();

    DEBUG_LOG("Effect: SkinPlayerCorpse");
    if ((!casterPlayer) || (!targetPlayer) || (unitTarget->IsAlive()))
    {
        return;
    }

    targetPlayer->RemovedInsignia(casterPlayer);
}

void Spell::EffectStealBeneficialBuff(SpellEffectEntry const* effect)
{
    DEBUG_LOG("Effect: StealBeneficialBuff");

    if (!unitTarget || unitTarget == m_caster)              // can't steal from self
    {
        return;
    }

    typedef std::vector<SpellAuraHolder*> StealList;
    StealList steal_list;
    // Create dispel mask by dispel type
    uint32 dispelMask  = GetDispellMask( DispelType(effect->EffectMiscValue_0) );
    UnitAuras::SpellAuraHolderMap const& auras = unitTarget->Auras().GetSpellAuraHolderMap();
    for (UnitAuras::SpellAuraHolderMap::const_iterator itr = auras.begin(); itr != auras.end(); ++itr)
    {
        SpellAuraHolder *holder = itr->second;
        if (holder && (1<<holder->GetSpellProto()->GetDispel()) & dispelMask)
        {
            // Need check for passive? this
            if (holder->IsPositive() && !holder->IsPassive() &&
                (!holder->GetSpellProto()->HasAttribute(SPELL_ATTR_EX4_NOT_STEALABLE) ||
                 Spells::StealOnlyRemoves(holder->GetId())))
            {
                steal_list.push_back(holder);
            }
        }
    }
    // Ok if exist some buffs for dispel try dispel it
    if (!steal_list.empty())
    {
        typedef std::list < std::pair<uint32, ObjectGuid> > SuccessList;
        SuccessList success_list;
        int32 list_size = steal_list.size();
        // Dispell N = damage buffs (or while exist buffs for dispel)
        for (int32 count = 0; count < damage && list_size > 0; ++count)
        {
            // Random select buff for dispel
            SpellAuraHolder* holder = steal_list[urand(0, list_size - 1)];
            // Not use chance for steal
            // TODO possible need do it
            success_list.push_back(SuccessList::value_type(holder->GetId(), holder->GetCasterGuid()));

            // Remove buff from list for prevent doubles
            for (StealList::iterator j = steal_list.begin(); j != steal_list.end();)
            {
                SpellAuraHolder* stealed = *j;
                if (stealed->GetId() == holder->GetId() && stealed->GetCasterGuid() == holder->GetCasterGuid())
                {
                    j = steal_list.erase(j);
                    --list_size;
                }
                else
                {
                    ++j;
                }
            }
        }
        // Really try steal and send log
        if (!success_list.empty())
        {
            std::vector<uint32> stolen;
            stolen.reserve(success_list.size());
            for (SuccessList::iterator j = success_list.begin(); j != success_list.end(); ++j)
            {
                SpellEntry const* spellInfo = sSpellStore.LookupEntry(j->first);
                stolen.push_back(spellInfo->ID);
                if (Spells::StealOnlyRemoves(spellInfo->ID))
                {
                    unitTarget->Auras().RemoveAurasByCasterSpell(spellInfo->ID, j->second, AURA_REMOVE_BY_DISPEL);
                }
                else
                {
                    unitTarget->Auras().RemoveAurasDueToSpellBySteal(spellInfo->ID, j->second, m_caster);
                }
            }
            sSpellEffectNotices.StealLog(*this, *unitTarget, stolen);
        }
    }
}

void Spell::EffectWMODamage(SpellEffectEntry const* /*effect*/)
{
    DEBUG_LOG("Effect: WMODamage");

    if (!gameObjTarget)
    {
        return;
    }

    if (gameObjTarget->GetGoType() != GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING)
    {
        sLog.outError("Spell::EffectWMODamage called without valid targets. Spell Id %u", m_spellInfo->ID);
        return;
    }

    if (!gameObjTarget->GetHealth())
    {
        return;
    }

    Unit* caster = GetAffectiveCaster();
    if (!caster)
    {
        return;
    }

    DEBUG_LOG("Spell::EffectWMODamage, spell Id %u, go entry %u, damage %u", m_spellInfo->ID, gameObjTarget->GetEntry(), uint32(damage));
    gameObjTarget->DealGameObjectDamage(uint32(damage), m_spellInfo->ID, caster);
}

void Spell::EffectWMORepair(SpellEffectEntry const* /*effect*/)
{
    DEBUG_LOG("Effect: WMORepair");

    if (!gameObjTarget)
    {
        return;
    }

    if (gameObjTarget->GetGoType() != GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING)
    {
        sLog.outError("Spell::EffectWMORepair called without valid targets. Spell Id %u", m_spellInfo->ID);
        return;
    }

    Unit* caster = GetAffectiveCaster();
    if (!caster)
    {
        return;
    }

    DEBUG_LOG("Spell::EffectWMORepair, spell Id %u, go entry %u", m_spellInfo->ID, gameObjTarget->GetEntry());
    gameObjTarget->RebuildGameObject(m_spellInfo->ID, caster);
}

void Spell::EffectWMOChange(SpellEffectEntry const* effect)
{
    DEBUG_LOG("Effect: WMOChange");

    if (!gameObjTarget)
    {
        return;
    }

    if (gameObjTarget->GetGoType() != GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING)
    {
        sLog.outError("Spell::EffectWMOChange called without valid targets. Spell Id %u", m_spellInfo->ID);
        return;
    }

    DEBUG_LOG("Spell::EffectWMOChange, spell Id %u, object %u, misc-value %u", m_spellInfo->ID, gameObjTarget->GetEntry(), effect->EffectMiscValue_0);

    Unit* caster = GetAffectiveCaster();
    if (!caster)
    {
        return;
    }

    switch (effect->EffectMiscValue_0)
    {
        case 0:                                             // Set to full health
            gameObjTarget->ForceGameObjectHealth(gameObjTarget->GetMaxHealth(), caster);
            break;
        case 1:                                             // Set to damaged
            gameObjTarget->ForceGameObjectHealth(gameObjTarget->GetGOInfo()->destructibleBuilding.damagedNumHits, caster);
            break;
        case 2:                                             // Set to destroyed
            gameObjTarget->ForceGameObjectHealth(-int32(gameObjTarget->GetHealth()), caster);
            break;
        case 3:                                             // Set to rebuilding
            gameObjTarget->ForceGameObjectHealth(0, caster);
            break;
        default:
            sLog.outError("Spell::EffectWMOChange, spell Id %u with undefined change value %u", m_spellInfo->ID, effect->EffectMiscValue_0);
            break;
    }
}

void Spell::EffectKillCreditPersonal(SpellEffectEntry const* effect)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    unitTargetPlayer->KilledMonsterCredit(effect->EffectMiscValue_0);
}

void Spell::EffectKillCreditGroup(SpellEffectEntry const* effect)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    unitTargetPlayer->RewardPlayerAndGroupAtEvent(effect->EffectMiscValue_0, unitTarget);
}

void Spell::EffectQuestFail(SpellEffectEntry const* effect)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    unitTargetPlayer->FailQuest(effect->EffectMiscValue_0);
}

void Spell::EffectActivateRune(SpellEffectEntry const* effect)
{
    Player* plr = m_caster->ToPlayer();
    if (!plr)
    {
        return;
    }

    if (plr->getClass() != CLASS_DEATH_KNIGHT)
    {
        return;
    }

    // A spell that also converts runes to the type it names (Blood Tap) readies the rune it then converts: one of the
    // aura's own type. The effect runs before the aura is applied.
    RuneMgr& runes = plr->GetRuneMgr();
    uint8 slots = 0;
    bool converts = false;
    for (uint32 i = 0; i < MAX_EFFECT_INDEX && !converts; ++i)
    {
        SpellEffectEntry const* convert = m_spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (convert && convert->EffectAura == SPELL_AURA_CONVERT_RUNE &&
            convert->EffectMiscValue_1 == effect->EffectMiscValue_0)
        {
            slots = runes.ReadyForConversion(RuneType(convert->EffectMiscValue_0));
            converts = true;
        }
    }
    if (!converts)
    {
        slots = runes.ReadyRunes(RuneType(effect->EffectMiscValue_0), uint32(std::max(damage, 0)));
    }

    for (uint8 i = 0; i < MAX_RUNES; ++i)
    {
        if (slots & (1 << i))
        {
            plr->AddRunePower(i);
        }
    }
}

void Spell::EffectTitanGrip(SpellEffectEntry const* effect)
{
    // Make sure "Titan's Grip" (49152) penalty spell does not silently change
    if (effect->EffectMiscValue_0 != 49152)
    {
        sLog.outError("Spell::EffectTitanGrip: Spell %u has unexpected EffectMiscValue '%u'", m_spellInfo->ID, effect->EffectMiscValue_0);
    }
    Player* plr = m_caster->ToPlayer();
    if (plr && unitTarget && unitTarget->GetTypeId() == TYPEID_PLAYER)
    {
        plr->SetCanTitanGrip(true);
        if (plr->HasTwoHandWeaponInOneHand() && !plr->Auras().HasAura(49152))
        {
            plr->CastSpell(plr, 49152, true);
        }
    }
}

void Spell::EffectRenamePet(SpellEffectEntry const* /*effect*/)
{
    Pet* targetPet = ToPet(unitTarget);
    if (!targetPet || targetPet->getPetType() != HUNTER_PET)
        return;

    unitTarget->RemoveByteFlag(UNIT_FIELD_BYTES_2, 2, UNIT_CAN_BE_RENAMED);
}

void Spell::EffectPlaySound(SpellEffectEntry const* effect)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    uint32 soundId = effect->EffectMiscValue_0;
    if (!sSoundEntriesStore.LookupEntry(soundId))
    {
        sLog.outError("EffectPlaySound: Sound (Id: %u) in spell %u does not exist.", soundId, m_spellInfo->ID);
        return;
    }

    unitTarget->PlayDirectSound(soundId, unitTargetPlayer);
}

void Spell::EffectPlayMusic(SpellEffectEntry const* effect)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    uint32 soundId = effect->EffectMiscValue_0;
    if (!sSoundEntriesStore.LookupEntry(soundId))
    {
        sLog.outError("EffectPlayMusic: Sound (Id: %u) in spell %u does not exist.", soundId, m_spellInfo->ID);
        return;
    }

    m_caster->PlayMusic(soundId, unitTargetPlayer);
}

void Spell::EffectSpecCount(SpellEffectEntry const* /*effect*/)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    unitTargetPlayer->UpdateSpecCount(damage);
}

void Spell::EffectActivateSpec(SpellEffectEntry const* /*effect*/)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    uint32 spec = damage - 1;

    unitTargetPlayer->ActivateSpec(spec);
}

/**
 * @brief Sets the player's homebind location to the current position.
 *
 * @param effect The bind effect index.
 */
void Spell::EffectBind(SpellEffectEntry const* effect)
{
    Player* player = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!player)
    {
        return;
    }

    uint32 area_id = uint32(effect->EffectMiscValue_0);
    WorldLocation loc;
    if (effect->ImplicitTarget_0 == TARGET_TABLE_X_Y_Z_COORDINATES ||
        effect->ImplicitTarget_1 == TARGET_TABLE_X_Y_Z_COORDINATES)
    {
        SpellTargetPosition const* st = sSpellMgr.GetSpellTargetPosition(m_spellInfo->ID);
        if (!st)
        {
            sLog.outError("Spell::EffectBind - unknown Teleport coordinates for spell ID %u", m_spellInfo->ID);
            return;
        }

        loc.mapid       = st->target_mapId;
        loc.coord_x     = st->target_X;
        loc.coord_y     = st->target_Y;
        loc.coord_z     = st->target_Z;
        loc.orientation = st->target_Orientation;
        if (!area_id)
        {
            area_id = sTerrainMgr.GetAreaId(loc.mapid, loc.coord_x, loc.coord_y, loc.coord_z);
        }
    }
    else
    {
        loc = WorldLocation(player->GetMapId(), player->Where().X(), player->Where().Y(), player->Where().Z(), player->Where().Facing());
        if (!area_id)
        {
            area_id = player->GetTerrain()->GetAreaId(player->Where().X(), player->Where().Y(), player->Where().Z());
        }
    }

    player->SetHomebindToLocation(loc, area_id);

    sSpellEffectNotices.HomeBound(*player, m_caster->GetObjectGuid(), loc, area_id);

    DEBUG_LOG("New Home Position for %s: XYZ: %f %f %f on Map %u", player->GetGuidStr().c_str(), loc.coord_x, loc.coord_y, loc.coord_z, loc.mapid);
}

void Spell::EffectRestoreItemCharges(SpellEffectEntry const* effect)
{
    Player* player = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!player)
    {
        return;
    }

    ItemPrototype const* itemProto = ObjectMgr::GetItemPrototype(effect->EffectItemType);
    if (!itemProto)
    {
        return;
    }

    // In case item from limited category recharge any from category, is this valid checked early in spell checks
    Item* item;
    if (itemProto->ItemLimitCategory)
    {
        item = player->GetInventoryMgr().GetItemByLimitedCategory(itemProto->ItemLimitCategory);
    }
    else
    {
        item = player->GetInventoryMgr().GetItemByEntry(effect->EffectItemType);
    }

    if (!item)
    {
        return;
    }

    item->RestoreCharges();
}

/**
 * @brief Moves a share of the threat the caster causes to the target.
 *
 * The effect's misc value is how long each moved part stays on the target, in milliseconds; 0: it stays for good. A
 * spell with proc flags (Misdirection, Tricks of the Trade) waits for the proc: its next attack.
 *
 * @param effect The redirect effect.
 */
void Spell::EffectRedirectThreat(SpellEffectEntry const* effect)
{
    if (!unitTarget)
    {
        return;
    }

    m_caster->Combat().GetHostileRefManager().SetThreatRedirection(unitTarget->GetObjectGuid(), uint32(damage),
        uint32(effect->EffectMiscValue_0), m_spellInfo->GetProcFlags() != 0);
}

void Spell::EffectTeachTaxiNode(SpellEffectEntry const* effect)
{
    Player* player = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!player)
    {
        return;
    }

    uint32 taxiNodeId = effect->EffectMiscValue_0;
    if (!sTaxiNodesStore.LookupEntry(taxiNodeId))
    {
        return;
    }

    if (player->m_taxi->SetTaximaskNode(taxiNodeId))
    {
        sSpellEffectNotices.TaxiNodeLearned(*player, m_caster->GetObjectGuid());
    }
}

void Spell::EffectQuestOffer(SpellEffectEntry const* effect)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    if (Quest const* quest = sObjectMgr.GetQuestTemplate(effect->EffectMiscValue_0))
    {
        Player* player = unitTargetPlayer;

        if (player->CanTakeQuest(quest, false))
        {
            player->PlayerTalkClass->SendQuestGiverQuestDetails(quest, player->GetObjectGuid(), true);
        }
    }
}

void Spell::EffectCancelAura(SpellEffectEntry const* effect)
{
    if (!unitTarget)
    {
        return;
    }

    uint32 spellId = effect->EffectTriggerSpell;

    if (!sSpellStore.LookupEntry(spellId))
    {
        sLog.outError("Spell::EffectCancelAura: spell %u doesn't exist", spellId);
        return;
    }

    unitTarget->Auras().RemoveAurasDueToSpell(spellId);
}

void Spell::EffectKnockBackFromPosition(SpellEffectEntry const* effect)
{
    if (!unitTarget)
    {
        return;
    }

    float x, y, z;
    if (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION)
    {
        m_targets.getDestination(x, y, z);
    }
    else
    {
        x = m_caster->Where().X();
        y = m_caster->Where().Y();
        z = m_caster->Where().Z();
    }

    float angle = unitTarget->Where().BearingTo(Geometry::Vector2(x, y)) + M_PI_F;
    float horizontalSpeed = effect->EffectMiscValue_0 * 0.1f;
    float verticalSpeed = damage * 0.1f;
    unitTarget->KnockBackWithAngle(angle, horizontalSpeed, verticalSpeed);
}

void Spell::EffectGravityPull(SpellEffectEntry const* effect)
{
    if (!unitTarget)
    {
        return;
    }

    float x, y, z;
    if (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION)
    {
        m_targets.getDestination(x, y, z);
    }
    else
    {
        x = m_caster->Where().X();
        y = m_caster->Where().Y();
        z = m_caster->Where().Z();
    }

    float speed = float(effect->EffectMiscValue_0) * 0.15f;
    float height = float(unitTarget->Where().DistanceTo(Geometry::Vector3(x, y, z)) * 0.2f);

    unitTarget->GetMotionMaster()->MoveJump(x, y, z, speed, height);
}

void Spell::EffectCreateTamedPet(SpellEffectEntry const* effect)
{
    Player* hunter = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!hunter || hunter->getClass() != CLASS_HUNTER)
    {
        return;
    }

    uint32 creatureEntry = effect->EffectMiscValue_0;

    CreatureInfo const* cInfo = ObjectMgr::GetCreatureTemplate(creatureEntry);
    if (creatureEntry && !cInfo)
    {
        sLog.outErrorDb("EffectCreateTamedPet: Creature entry %u not found for spell %u.", creatureEntry, m_spellInfo->ID);
        return;
    }

    Pet* newTamedPet = new Pet(HUNTER_PET);
    CreatureCreatePos pos(unitTarget, unitTarget->Where().Facing());

    Map* map = unitTarget->GetMap();
    uint32 petNumber = sObjectMgr.GeneratePetNumber();
    if (!newTamedPet->Create(map->GenerateLocalLowGuid(HIGHGUID_PET), pos, cInfo, petNumber))
    {
        delete newTamedPet;
        return;
    }

    newTamedPet->SetSpawn(pos);

    newTamedPet->SetOwnerGuid(unitTarget->GetObjectGuid());
    newTamedPet->SetCreatorGuid(unitTarget->GetObjectGuid());
    newTamedPet->SetUInt32Value(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_NONE);
    newTamedPet->setFaction(unitTarget->getFaction());
    newTamedPet->SetUInt32Value(UNIT_FIELD_PET_NAME_TIMESTAMP, uint32(time(NULL)));
    newTamedPet->SetUInt32Value(UNIT_CREATED_BY_SPELL, m_spellInfo->ID);

    newTamedPet->GetCharmInfo()->SetPetNumber(petNumber, true);
    newTamedPet->GetCharmInfo()->SetReactState(REACT_ASSIST);

    if (unitTarget->IsPvP())
    {
        newTamedPet->SetPvP(true);
    }

    if (unitTarget->IsFFAPvP())
    {
        newTamedPet->SetFFAPvP(true);
    }

    newTamedPet->InitStatsForLevel(unitTarget->getLevel());
    newTamedPet->InitPetCreateSpells();
    newTamedPet->InitLevelupSpellsForLevel();
    newTamedPet->InitTalentForLevel();

    newTamedPet->SetByteFlag(UNIT_FIELD_BYTES_2, 2, UNIT_CAN_BE_RENAMED);
    newTamedPet->SetByteFlag(UNIT_FIELD_BYTES_2, 2, UNIT_CAN_BE_ABANDONED);

    newTamedPet->AIM_Initialize();

    float x, y, z;
    ClosePointNear(*unitTarget, x, y, z, newTamedPet->Where().Extent());
    newTamedPet->Place().MoveTo(x, y, z, unitTarget->Where().Facing());

    map->Add<Creature>(newTamedPet);
    // full focus, what its passives add to the maximum included
    newTamedPet->SetPower(POWER_FOCUS, newTamedPet->GetMaxPower(POWER_FOCUS));
    m_caster->SetPet(newTamedPet);

    newTamedPet->SavePetToDB(PET_SAVE_AS_CURRENT);
    hunter->PetSpellInitialize();
}

