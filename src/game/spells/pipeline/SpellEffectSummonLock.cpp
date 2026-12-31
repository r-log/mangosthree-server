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

#include "combat/HitInheritance.h"
#include "Utilities/Errors.h"
#include "Platform/Define.h"
#include "Utilities/MathDefines.h"
#include <algorithm>
#include "Database/DatabaseEnv.h"
#include "spells/pipeline/SpellEffectNotices.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "entities/object/ObjectLookup.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/SummonPetTables.h"
#include "spells/pipeline/SummonRules.h"
#include "entities/player/Player.h"
#include "entities/unit/Unit.h"
#include "spells/pipeline/Spell.h"
#include "spells/auras/SpellAuras.h"
#include "data/dbc/SharedDefines.h"
#include "entities/creature/Pet.h"
#include "entities/gameobject/GameObject.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Totem.h"
#include "ai/CreatureAI.h"
#include "pvp/battleground/BattleGround.h"
#include "data/records/Language.h"
#include "Utilities/Util.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "Geometry/Vector3.h"
#include "economy/LootMgr.h"
#include "data/world/ItemPrototype.h"
#include "data/hooks/GameConfig.h"
#include "spells/pipeline/GatherRules.h"
#include "entities/unit/CharmInfo.h"
#include <random>

namespace
{
    /// The summon properties (SummonProperties.dbc) of Mirror Image's images: friendly, with no title. The client's
    /// data gives them to four other copies too (Hallucination, Voodoo Illusion and two Doppelgangers).
    uint32 const MIRROR_IMAGE_SUMMON_PROPERTIES = 1021;
    /// Snake Trap's snakes (57879; the one other spell of these properties, Scarab Storm 92146, is no player's).
    uint32 const SNAKE_TRAP_SUMMON_PROPERTIES = 2301;

    /// The summon properties of the spells of the pets group that make guardians of the caster, not the pet he saves:
    /// Force of Nature's three treants (3097), the three of the other Force of Nature, 65861
    /// (1562), and Feral Spirit's two Spirit Wolves (1161).
    uint32 const FORCE_OF_NATURE_SUMMON_PROPERTIES = 3097;
    uint32 const OTHER_TREANTS_SUMMON_PROPERTIES = 1562;
    uint32 const FERAL_SPIRIT_SUMMON_PROPERTIES = 1161;

    /// The yards Force of Nature's treants are spread around its spot, as far as the spell's own dummy reaches and
    /// Feral Spirit's wolves are spread: the summon effect has no radius, and all three would stand in one spot.
    float const FORCE_OF_NATURE_SPREAD = 2.0f;

    /// Snake Trap's snakes (57879): its Venomous Snakes (effect 1) have no radius in the client, so they spread within
    /// the one of its Vipers (effect 0), and not all four stand in one spot.
    uint32 const SNAKE_TRAP_SPELL = 57879;

    /// Whether a summon of the pets group (SUMMON_PROP_GROUP_PETS) with these properties makes guardians (DoSummonGuardian:
    /// no pet slot, no `character_pet` row, one guardian for each of its positions) rather than the caster's pet
    /// (DoSummonPet).
    bool PetsGroupMakesGuardians(uint32 propertiesId)
    {
        return propertiesId == FORCE_OF_NATURE_SUMMON_PROPERTIES ||
               propertiesId == OTHER_TREANTS_SUMMON_PROPERTIES || propertiesId == FERAL_SPIRIT_SUMMON_PROPERTIES;
    }

    /**
     * @brief Has a pet or guardian its caster's summon made attack a unit.
     *
     * Nothing when there is no unit, when it is the caster or the pet itself, when it cannot be attacked, or when the
     * caster is friendly to it; a neutral unit the spell was cast at is attacked. Nothing for a creature that has no AI
     * yet (a guardian is given its AI after the summon is made).
     *
     * @param caster The unit that cast the summon.
     * @param victim The unit to attack; NULL when there is none.
     * @param pet The pet or guardian the summon made.
     */
    void StartSummonedPetAttack(Unit& caster, Unit* victim, Creature& pet)
    {
        if (!pet.AI() || !victim || victim == &caster || victim == &pet || !victim->IsTargetableForAttack() ||
            caster.IsFriendlyTo(victim))
        {
            return;
        }
        pet.AI()->AttackStart(victim);
    }

    /// The unit `owner` attacks; failing that, the unit a player has selected when it is hostile to him (a neutral
    /// unit he has only selected is not his target); NULL when there is none.
    Unit* OwnersTarget(Unit& owner)
    {
        if (Unit* victim = owner.getVictim())
        {
            return victim;
        }
        Unit* const selected =
            owner.GetTypeId() == TYPEID_PLAYER ? ObjectLookup::GetUnit(owner, owner.GetSelectionGuid()) : NULL;
        return selected && owner.IsHostileTo(selected) ? selected : NULL;
    }

    /// The level of a herb or ore node that was opened: the highest item level of the herbs, ores and stones it rolled
    /// (the rarer ore beside the common one raises it). 0 for a node that gave none, a quest's plant or ore.
    uint32 GatherNodeLevel(Loot const& loot)
    {
        uint32 level = 0;
        for (LootItem const& item : loot.items)
        {
            ItemPrototype const* proto = item.type == 0 ? ObjectMgr::GetItemPrototype(item.itemid) : NULL;
            if (proto && proto->Class == ITEM_CLASS_TRADE_GOODS &&
                (proto->SubClass == ITEM_SUBCLASS_HERB || proto->SubClass == ITEM_SUBCLASS_METAL_STONE))
            {
                level = std::max(level, proto->ItemLevel);
            }
        }
        return level;
    }
}

/// Whether the guardians a summon of the pets group makes are commanded by their summoner from a pet bar: Feral Spirit's
/// wolves (1161: 51533's text puts them "under the command of the Shaman") and Force of Nature's treants (3097: a 2012
/// wiki says the cast makes a pet bar appear, to choose whom they fight). The client's data gives the two properties the
/// same control, title, slot and flags.
namespace Spells
{
    bool CommandedPetsGroup(uint32 propertiesId)
    {
        return propertiesId == FERAL_SPIRIT_SUMMON_PROPERTIES || propertiesId == FORCE_OF_NATURE_SUMMON_PROPERTIES;
    }

    /// The summon properties whose effect value is a health or a spell id, not a count of creatures.
    bool ValueIsNoCount(uint32 propertiesId)
    {
        return propertiesId == 1381 || propertiesId == 3003 || propertiesId == 3140 || propertiesId == 3141;
    }
}

static_assert(Spells::kTotemSummonTitle == UNITNAME_SUMMON_TITLE_TOTEM, "the leaf's totem title is the client's");

uint32 Spells::SummonPositionCount(int32 value, uint32 title, uint32 propertiesId, bool grows)
{
    if (grows || title == kTotemSummonTitle || propertiesId == kTotemSummonPropertiesBattlestand ||
        propertiesId == kTotemSummonPropertiesAntiMagicZone || ValueIsNoCount(propertiesId))
    {
        return 1;
    }
    return value > 0 ? uint32(value) : 1;
}

bool Spells::SummonSpotBearing(uint32 spellId, uint32 effIndex, uint32 target, float& bearing)
{
    uint32 const summonEmbers = 10869;
    switch (target)
    {
        case TARGET_TOTEM_EARTH: bearing = M_PI_F * 1.75f; return true;
        case TARGET_TOTEM_WATER: bearing = M_PI_F * 1.25f; return true;
        case TARGET_TOTEM_AIR:   bearing = M_PI_F * 0.75f; return true;
        case TARGET_TOTEM_FIRE:  bearing = M_PI_F * 0.25f; return true;
        case TARGET_EFFECT_SELECT:
            bearing = 0.0f;
            return spellId == summonEmbers && effIndex == EFFECT_INDEX_2;
        default:
            return false;
    }
}

bool Spells::SummonMakesTotem(uint32 control, uint32 title, uint32 propertiesId, uint32 spellIconId, uint32 creatureType)
{
    // the routes of Spell::EffectSummonType's wild and friendly groups to Spell::DoSummonTotem; keep both in step
    if (control != SUMMON_PROP_GROUP_WILD && control != SUMMON_PROP_GROUP_FRIENDLY)
    {
        return false;
    }
    if (title == UNITNAME_SUMMON_TITLE_TOTEM)
    {
        return true;
    }
    if (title == UNITNAME_SUMMON_TITLE_NONE)
    {
        return propertiesId == kTotemSummonPropertiesBattlestand || propertiesId == kTotemSummonPropertiesAntiMagicZone;
    }
    if (title == UNITNAME_SUMMON_TITLE_GUARDIAN && propertiesId == 61)
    {
        return spellIconId == 2056 || creatureType == CREATURE_TYPE_TOTEM;
    }
    return false;
}

/**
 * @brief Opens or sends loot for the specified object guid.
 *
 * @param guid The loot source guid.
 * @param loottype The loot type to open.
 * @param lockType The lock interaction type.
 */
void Spell::SendLoot(ObjectGuid guid, LootType loottype, LockType lockType)
{
    if (gameObjTarget)
    {
        switch (gameObjTarget->GetGoType())
        {
            case GAMEOBJECT_TYPE_DOOR:
            case GAMEOBJECT_TYPE_BUTTON:
            case GAMEOBJECT_TYPE_QUESTGIVER:
            case GAMEOBJECT_TYPE_SPELL_FOCUS:
            case GAMEOBJECT_TYPE_GOOBER:
                gameObjTarget->Use(m_caster);
                return;

            case GAMEOBJECT_TYPE_CHEST:
                gameObjTarget->Use(m_caster);
                // Don't return, let loots been taken
                break;

            case GAMEOBJECT_TYPE_TRAP:
                if (lockType == LOCKTYPE_DISARM_TRAP)
                {
                    gameObjTarget->SetLootState(GO_JUST_DEACTIVATED);
                    return;
                }
                sLog.outError("Spell::SendLoot unhandled locktype %u for GameObject trap (entry %u) for spell %u.", lockType, gameObjTarget->GetEntry(), m_spellInfo->ID);
                return;
            default:
                sLog.outError("Spell::SendLoot unhandled GameObject type %u (entry %u) for spell %u.", gameObjTarget->GetGoType(), gameObjTarget->GetEntry(), m_spellInfo->ID);
                return;
        }
    }

    Player* casterPlayer = m_caster->ToPlayer();
    if (!casterPlayer)
    {
        return;
    }

    // Send loot
    casterPlayer->SendLoot(guid, loottype);
}

/**
 * @brief Opens a locked game object or item and awards related skill progress.
 *
 * @param effect The open-lock effect index.
 */
void Spell::EffectOpenLock(SpellEffectEntry const* effect)
{
    Player* player = m_caster ? m_caster->ToPlayer() : NULL;
    if (!player)
    {
        DEBUG_LOG("WORLD: Open Lock - No Player Caster!");
        return;
    }

    uint32 lockId = 0;
    ObjectGuid guid;

    // Get lockId
    if (gameObjTarget)
    {
        GameObjectInfo const* goInfo = gameObjTarget->GetGOInfo();
        // Arathi Basin banner opening !
        if ((goInfo->type == GAMEOBJECT_TYPE_BUTTON && goInfo->button.noDamageImmune) ||
                (goInfo->type == GAMEOBJECT_TYPE_GOOBER && goInfo->goober.losOK))
        {
            // CanUseBattleGroundObject() already called in CheckCast()
            // in battleground check
            if (BattleGround* bg = player->GetBattleGround())
            {
                // check if it's correct bg
                if (bg->GetTypeID() == BATTLEGROUND_AB || bg->GetTypeID() == BATTLEGROUND_AV)
                {
                    bg->EventPlayerClickedOnFlag(player, gameObjTarget);
                }
                return;
            }
        }
        else if (goInfo->type == GAMEOBJECT_TYPE_FLAGSTAND)
        {
            // CanUseBattleGroundObject() already called in CheckCast()
            // in battleground check
            if (BattleGround* bg = player->GetBattleGround())
            {
                if (bg->GetTypeID() == BATTLEGROUND_EY)
                {
                    bg->EventPlayerClickedOnFlag(player, gameObjTarget);
                }
                return;
            }
        }
        lockId = goInfo->GetLockId();
        guid = gameObjTarget->GetObjectGuid();
    }
    else if (itemTarget)
    {
        lockId = itemTarget->GetProto()->LockID;
        guid = itemTarget->GetObjectGuid();
    }
    else
    {
        DEBUG_LOG("WORLD: Open Lock - No GameObject/Item Target!");
        return;
    }

    SkillType skillId = SKILL_NONE;
    int32 reqSkillValue = 0;
    int32 skillValue;

    SpellCastResult res = CanOpenLock(SpellEffectIndex(effect->EffectIndex), lockId, skillId, reqSkillValue, skillValue);
    if (res != SPELL_CAST_OK)
    {
        SendCastResult(res);
        return;
    }

    // mark item as unlocked
    if (itemTarget)
    {
        itemTarget->SetFlag(ITEM_FIELD_FLAGS, ITEM_DYNFLAG_UNLOCKED);
    }

    SendLoot(guid, LOOT_SKINNING, LockType(effect->EffectMiscValue_0));

    // a herb or ore node also gives experience, once per node and player and not from an emptied one; it counts as a
    // kill's does (the kill-XP auras, the rested bonus and the kill rate)
    if (!m_CastItem && gameObjTarget && (skillId == SKILL_MINING || skillId == SKILL_HERBALISM) &&
        player->GetLootGuid() == guid && !gameObjTarget->loot.isLooted())
    {
        uint32 const nodeLevel = GatherNodeLevel(gameObjTarget->loot);
        if (nodeLevel && gameObjTarget->AddToGatherXpList(player))
        {
            float const rate = sGameConfig.getConfig(CONFIG_FLOAT_RATE_XP_KILL);
            player->GiveXP(uint32(Spells::GatherXp(nodeLevel, player->getLevel()) * rate), NULL, true);
        }
    }

    // not allow use skill grow at item base open
    if (!m_CastItem && skillId != SKILL_NONE && skillId != SKILL_ARCHAEOLOGY)    // a find gives it when looted
    {
        // update skill if really known
        if (uint32 pureSkillValue = player->GetPureSkillValue(skillId))
        {
            if (gameObjTarget)
            {
                // Allow one skill-up until respawned
                if (!gameObjTarget->IsInSkillupList(player) &&
                        player->UpdateGatherSkill(skillId, pureSkillValue, reqSkillValue))
                    gameObjTarget->AddToSkillupList(player);
            }
            else if (itemTarget)
            {
                // Do one skill-up
                player->UpdateGatherSkill(skillId, pureSkillValue, reqSkillValue);
            }
        }
    }
}

/**
 * @brief Replaces the cast item with another item entry.
 *
 * @param effect The effect index defining the replacement item.
 */
void Spell::EffectSummonChangeItem(SpellEffectEntry const* effect)
{
    Player* player = m_caster->ToPlayer();
    if (!player)
    {
        return;
    }

    // applied only to using item
    if (!m_CastItem)
    {
        return;
    }

    // ... only to item in own inventory/bank/equip_slot
    if (m_CastItem->GetOwnerGuid() != player->GetObjectGuid())
    {
        return;
    }

    uint32 newitemid = effect->EffectItemType;
    if (!newitemid)
    {
        return;
    }

    Item* oldItem = m_CastItem;

    // prevent crash at access and unexpected charges counting with item update queue corrupt
    ClearCastItem();

    player->ConvertItem(oldItem, newitemid);
}

/**
 * @brief Grants weapon or armor proficiency to a player target.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectProficiency(SpellEffectEntry const* /*effect*/)
{
    Player* p_target = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!p_target)
    {
        return;
    }

    SpellEquippedItemsEntry const* eqItems = m_spellInfo->GetSpellEquippedItems();

    if (!eqItems)
    {
        return;
    }

    if (eqItems->EquippedItemClass == ITEM_CLASS_WEAPON && !(p_target->GetWeaponProficiency() & eqItems->EquippedItemSubclass))
    {
        p_target->AddWeaponProficiency(eqItems->EquippedItemSubclass);
        p_target->SendProficiency(ITEM_CLASS_WEAPON, p_target->GetWeaponProficiency());
    }
    if (eqItems->EquippedItemClass == ITEM_CLASS_ARMOR && !(p_target->GetArmorProficiency() & eqItems->EquippedItemSubclass))
    {
        p_target->AddArmorProficiency(eqItems->EquippedItemSubclass);
        p_target->SendProficiency(ITEM_CLASS_ARMOR, p_target->GetArmorProficiency());
    }
}

/**
 * @brief Creates and attaches an area aura for the current unit target.
 *
 * @param effect The area aura effect index.
 */
void Spell::EffectApplyAreaAura(SpellEffectEntry const* effect)
{
    if (!unitTarget)
    {
        return;
    }
    if (!unitTarget->IsAlive())
    {
        return;
    }

    AreaAura* Aur = new AreaAura(m_spellInfo, SpellEffectIndex(effect->EffectIndex), &m_currentBasePoints[effect->EffectIndex], m_spellAuraHolder, unitTarget, m_caster, m_CastItem);
    m_spellAuraHolder->AddAura(Aur, SpellEffectIndex(effect->EffectIndex));
}

void Spell::EffectSummonType(SpellEffectEntry const* effect)
{
    // if this spell already have an aura applied cancel the summon, unless the spell summons past it
    if (m_caster->Auras().HasAura(m_spellInfo->ID) && !SummonsPastOwnAura(m_spellInfo->ID))
    {
        return;
    }

    // an area summon at a point summons once for the cast, not once for each unit its area finds there
    if (IsAreaEffectTarget(Targets(effect->ImplicitTarget_0)) && !effect->ImplicitTarget_1 &&
        (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION))
    {
        uint8 const bit = uint8(1 << effect->EffectIndex);
        if (m_summonedEffects & bit)
        {
            return;
        }
        m_summonedEffects |= bit;
    }

    uint32 prop_id = effect->EffectMiscValue_1;
    SummonPropertiesEntry const *summon_prop = sSummonPropertiesStore.LookupEntry(prop_id);
    if (!summon_prop)
    {
        sLog.outError("EffectSummonType: Unhandled summon type %u", prop_id);
        return;
    }

    // Pet's are atm handled differently
    if (summon_prop->Control == SUMMON_PROP_GROUP_PETS && !PetsGroupMakesGuardians(prop_id))
    {
        DoSummonPet(effect);
    }

    // Expected Amount: TODO - there are quite some exceptions (like engineering dragonlings..); a totem is one
    SpellScalingEntry const* scaling = m_spellInfo->GetSpellScaling();
    bool const grows = effect->EffectRealPointsPerLevel != 0.0f ||
                       (scaling && scaling->IsScalableEffect(SpellEffectIndex(effect->EffectIndex)));
    uint32 amount = Spells::SummonPositionCount(damage, summon_prop->Title, prop_id, grows);

    // basepoints of SUMMON_PROP_GROUP_VEHICLE is often a spellId, set amount to 1
    if ((summon_prop->Control == SUMMON_PROP_GROUP_VEHICLE || (prop_id == 1961)) || summon_prop->Control == SUMMON_PROP_GROUP_UNCONTROLLABLE_VEHICLE || summon_prop->Control == SUMMON_PROP_GROUP_CONTROLLABLE)
    {
        amount = 1;
    }

    // Get casting object
    WorldObject* realCaster = GetCastingObject();
    if (!realCaster)
    {
        sLog.outError("EffectSummonType: No Casting Object found for spell %u, (caster = %s)", m_spellInfo->ID, m_caster->GetGuidStr().c_str());
        return;
    }

    Unit* responsibleCaster = m_originalCaster;
    if (realCaster->GetTypeId() == TYPEID_GAMEOBJECT)
    {
        responsibleCaster = ((GameObject*)realCaster)->GetOwner();
    }

    // Expected Level                                       (Totem, Pet and Critter may not use this)
    uint32 level = responsibleCaster ? responsibleCaster->getLevel() : m_caster->getLevel();
    // level of creature summoned using engineering item based at engineering skill level
    Player* casterPlayer = m_caster->ToPlayer();
    if (casterPlayer && m_CastItem)
    {
        ItemPrototype const* proto = m_CastItem->GetProto();
        if (proto && proto->RequiredSkill == SKILL_ENGINEERING)
            if (uint16 engineeringSkill = casterPlayer->GetSkillValue(SKILL_ENGINEERING))
            {
                level = engineeringSkill / 5;
                amount = 1;                                 // TODO HACK (needs a neat way of doing)
            }
    }

    CreatureSummonPositions summonPositions;
    summonPositions.resize(amount, CreaturePosition());

    // Set middle position
    if (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION)
    {
        m_targets.getDestination(summonPositions[0].x, summonPositions[0].y, summonPositions[0].z);
    }
    else
    {
        summonPositions[0].x = realCaster->Where().X();
        summonPositions[0].y = realCaster->Where().Y();
        summonPositions[0].z = realCaster->Where().Z();

        // TODO - Is this really an error?
        sLog.outDebug("Spell Effect EFFECT_SUMMON (%u) - summon without destination (spell id %u, effIndex %u)", effect->Effect, m_spellInfo->ID, SpellEffectIndex(effect->EffectIndex));
    }

    // Set summon positions
    float radius = GetSpellRadius(sSpellRadiusStore.LookupEntry(effect->GetRadiusIndex()));
    // a helper with a spot of its own and no distance in the data stands there, as far from the caster as a totem; on
    // the caster's spot when he does not see the point or its ground is off his, as a totem does. The point is this
    // effect's alone: the cast keeps one destination for all its effects. A totem has its own point (DoSummonTotem).
    float bearing = 0.0f;
    if (radius <= 0.0f && Spells::SummonSpotBearing(m_spellInfo->ID, effect->EffectIndex, effect->ImplicitTarget_0, bearing))
    {
        Geometry::Vector3 spot = PointNear(*realCaster, Spells::kTotemPlacementDistance, realCaster->Where().Facing() + bearing);
        ClampToAllowedZ(*realCaster, spot.x, spot.y, spot.z);
        if (!Spells::TotemPointUsable(HasLineOfSight(*realCaster, spot), spot.z, realCaster->Where().Z()))
        {
            spot = realCaster->Where().Pos();
        }
        summonPositions[0].x = spot.x;
        summonPositions[0].y = spot.y;
        summonPositions[0].z = spot.z;
    }
    if (prop_id == FORCE_OF_NATURE_SUMMON_PROPERTIES)
    {
        radius = std::max(radius, FORCE_OF_NATURE_SPREAD);
    }
    SpellEffectEntry const* vipers = m_spellInfo->ID == SNAKE_TRAP_SPELL && effect->EffectIndex == EFFECT_INDEX_1
                                         ? m_spellInfo->GetSpellEffect(EFFECT_INDEX_0)
                                         : NULL;
    if (vipers)
    {
        radius = GetSpellRadius(sSpellRadiusStore.LookupEntry(vipers->GetRadiusIndex()));
    }
    CreatureSummonPositions::iterator itr = summonPositions.begin();
    for (++itr; itr != summonPositions.end(); ++itr)        // In case of multiple summons around position for not-fist positions
    {
        if (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION || radius > 1.0f)
        {
            const Geometry::Vector3 spot = RandomGroundPointNear(*realCaster, Geometry::Vector3(summonPositions[0].x, summonPositions[0].y, summonPositions[0].z), radius);
            itr->x = spot.x;
            itr->y = spot.y;
            itr->z = spot.z;
            if (realCaster->GetMap()->GetHitPosition(summonPositions[0].x, summonPositions[0].y, summonPositions[0].z, itr->x, itr->y, itr->z, m_caster->GetPhaseMask(), -0.5f))
            {
                ClampToAllowedZ(*realCaster, itr->x, itr->y, itr->z);
            }
        }
        else                                                // Get a point near the caster
        {
            const Geometry::Vector3 spot = RandomGroundPointNear(*realCaster, Geometry::Vector3(summonPositions[0].x, summonPositions[0].y, summonPositions[0].z), radius);
            itr->x = spot.x;
            itr->y = spot.y;
            itr->z = spot.z;
            if (realCaster->GetMap()->GetHitPosition(summonPositions[0].x, summonPositions[0].y, summonPositions[0].z, itr->x, itr->y, itr->z, m_caster->GetPhaseMask(), -0.5f))
            {
                ClampToAllowedZ(*realCaster, itr->x, itr->y, itr->z);
            }
        }
    }

    bool summonResult = false;
    switch (summon_prop->Control)
    {
            // faction handled later on, or loaded from template
        case SUMMON_PROP_GROUP_WILD:
        case SUMMON_PROP_GROUP_FRIENDLY:
        {
            // Spells::SummonMakesTotem mirrors the routes below to DoSummonTotem; keep both in step
            switch (summon_prop->Title)                     // better from known way sorting summons by AI types
            {
                case UNITNAME_SUMMON_TITLE_NONE:
                {
                    // those are classical totems - effectbasepoints is their hp and not summon ammount!
                    // 121: 23035, battlestands
                    // 647: 52893, Anti-Magic Zone (npc used)
                    if (prop_id == 121 || prop_id == 647)
                    {
                        summonResult = DoSummonTotem(effect);
                    }
                    // a player's images of himself and his trap's snakes: his guardians, of his level and faction
                    else if ((prop_id == MIRROR_IMAGE_SUMMON_PROPERTIES || prop_id == SNAKE_TRAP_SUMMON_PROPERTIES) &&
                             m_caster->GetTypeId() == TYPEID_PLAYER)
                    {
                        summonResult = DoSummonGuardian(summonPositions, summon_prop, effect, level);
                    }
                    else
                    {
                        summonResult = DoSummonWild(summonPositions, summon_prop, effect, level);
                    }
                    break;
                }
                case UNITNAME_SUMMON_TITLE_PET:
                case UNITNAME_SUMMON_TITLE_MINION:
                case UNITNAME_SUMMON_TITLE_RUNEBLADE:
                    summonResult = DoSummonGuardian(summonPositions, summon_prop, effect, level);
                    break;
                case UNITNAME_SUMMON_TITLE_GUARDIAN:
                {
                    if (prop_id == 61)                      // mixed guardians, totems, statues
                    {
                        // * Stone Statue, etc  -- fits much better totem AI
                        if (m_spellInfo->SpellIconID == 2056)
                        {
                            summonResult = DoSummonTotem(effect);
                        }
                        else
                        {
                            // possible sort totems/guardians only by summon creature type
                            CreatureInfo const* cInfo = ObjectMgr::GetCreatureTemplate(effect->EffectMiscValue_0);

                            if (!cInfo)
                            {
                                return;
                            }

                            // FIXME: not all totems and similar cases selected by this check...
                            if (cInfo->CreatureType == CREATURE_TYPE_TOTEM)
                            {
                                summonResult = DoSummonTotem(effect);
                            }
                            else
                            {
                                summonResult = DoSummonGuardian(summonPositions, summon_prop, effect, level);
                            }
                        }
                    }
                    else
                    {
                        summonResult = DoSummonGuardian(summonPositions, summon_prop, effect, level);
                    }
                    break;
                }
                case UNITNAME_SUMMON_TITLE_CONSTRUCT:
                {
                    if (prop_id == 2913)                    // Scrapbot
                    {
                        summonResult = DoSummonWild(summonPositions, summon_prop, effect, level);
                    }
                    else
                    {
                        summonResult = DoSummonGuardian(summonPositions, summon_prop, effect, level);
                    }
                    break;
                }
                case UNITNAME_SUMMON_TITLE_TOTEM:
                    summonResult = DoSummonTotem(effect, summon_prop->Slot);
                    break;
                case UNITNAME_SUMMON_TITLE_COMPANION:
                    // slot 6 set for critters that can help to player in fighting
                    if (summon_prop->Slot == 6)
                    {
                        summonResult = DoSummonGuardian(summonPositions, summon_prop, effect, level);
                    }
                    else
                    {
                        summonResult = DoSummonCritter(summonPositions, summon_prop, effect, level);
                    }
                    break;
                case UNITNAME_SUMMON_TITLE_OPPONENT:
                case UNITNAME_SUMMON_TITLE_VEHICLE:
                case UNITNAME_SUMMON_TITLE_MOUNT:
                case UNITNAME_SUMMON_TITLE_LIGHTWELL:
                case UNITNAME_SUMMON_TITLE_BUTLER:
                case UNITNAME_SUMMON_TITLE_ABSENT:
                    summonResult = DoSummonWild(summonPositions, summon_prop, effect, level);
                    break;
                default:
                    sLog.outError("EffectSummonType: Unhandled summon title %u", summon_prop->Title);
                    break;
            }
            break;
        }
        case SUMMON_PROP_GROUP_PETS:
        {
            // FIXME : multiple summons -  not yet supported as pet
            // 3097 - force of nature  - sid 33831; 1562 - the other one, sid 65861
            // 1161 - feral spirit - sid 51533
            if (PetsGroupMakesGuardians(prop_id))           // 3 or 2 uncontrolable instead of one controllable :/
            {
                summonResult = DoSummonGuardian(summonPositions, summon_prop, effect, level);
            }
            break;
        }
        case SUMMON_PROP_GROUP_CONTROLLABLE:
        {
            summonResult = DoSummonPossessed(summonPositions, summon_prop, effect, level);
            break;
        }
        case SUMMON_PROP_GROUP_VEHICLE:
        case SUMMON_PROP_GROUP_UNCONTROLLABLE_VEHICLE:
        {
            summonResult = DoSummonVehicle(summonPositions, summon_prop, effect, level);
            break;
        }
        default:
            sLog.outError("EffectSummonType: Unhandled summon group type %u", summon_prop->Control);
            break;
    }

    if (!summonResult)
    {
        return;                                             // No further handling required
    }

    for (itr = summonPositions.begin(); itr != summonPositions.end(); ++itr)
    {
        MANGOS_ASSERT(itr->creature || itr != summonPositions.begin());
        if (!itr->creature)
        {
            sLog.outError("EffectSummonType: Expected to have %u NPCs summoned, but some failed (Spell id %u)", amount, m_spellInfo->ID);
            continue;
        }

        if (summon_prop->Faction)
        {
            itr->creature->setFaction(summon_prop->Faction);
        }
        // Else set faction to summoner's faction for pet-like summoned
        else if ((summon_prop->Flags & SUMMON_PROP_FLAG_INHERIT_FACTION) || !itr->creature->IsTemporarySummon())
        {
            itr->creature->setFaction(responsibleCaster ? responsibleCaster->getFaction() : m_caster->getFaction());
        }

        if (!itr->creature->IsTemporarySummon())
        {
            itr->creature->AIM_Initialize();

            m_caster->GetMap()->Add(itr->creature);

            // a guardian made in the Assist stance attacks what its summoner attacks or has selected, now that it has
            // its AI and stands in the world
            if (CharmInfo* charmInfo = itr->creature->GetCharmInfo())
            {
                if (charmInfo->HasReactState(REACT_ASSIST))
                {
                    StartSummonedPetAttack(*m_caster, OwnersTarget(*m_caster), *itr->creature);
                }
            }

            // Notify Summoner
            if (m_caster->GetTypeId() == TYPEID_UNIT && m_caster->AI())
            {
                m_caster->AI()->JustSummoned(itr->creature);
            }
            if (m_originalCaster && m_originalCaster != m_caster && m_originalCaster->GetTypeId() == TYPEID_UNIT && m_originalCaster->AI())
            {
                m_originalCaster->AI()->JustSummoned(itr->creature);
            }

        }
    }

    // the commanded guardians are in the world now: the player who commands them is sent the bar of the first (the
    // wolves' spells reach it as each learns them)
    if (casterPlayer && summon_prop->Control == SUMMON_PROP_GROUP_PETS && Spells::CommandedPetsGroup(prop_id))
    {
        casterPlayer->PetSpellInitialize();
    }
}

bool Spell::DoSummonWild(CreatureSummonPositions& list, SummonPropertiesEntry const* prop, SpellEffectEntry const* effect, uint32 /*level*/)
{
    MANGOS_ASSERT(!list.empty() && prop);

    uint32 creature_entry = effect->EffectMiscValue_0;
    CreatureInfo const* cInfo = ObjectMgr::GetCreatureTemplate(creature_entry);
    if (!cInfo)
    {
        sLog.outErrorDb("Spell::DoSummonWild: creature entry %u not found for spell %u.", creature_entry, m_spellInfo->ID);
        return false;
    }

    TempSpawnType summonType = (m_duration == 0) ? TEMPSPAWN_DEAD_DESPAWN : TEMPSPAWN_TIMED_OOC_OR_DEAD_DESPAWN;

    for (CreatureSummonPositions::iterator itr = list.begin(); itr != list.end(); ++itr)
        if (Creature* summon = m_caster->SummonCreature(creature_entry, itr->x, itr->y, itr->z, m_caster->Where().Facing(), summonType, m_duration))
        {
            itr->creature = summon;

            summon->SetUInt32Value(UNIT_CREATED_BY_SPELL, m_spellInfo->ID);

            // UNIT_FIELD_CREATEDBY are not set for these kind of spells.
            // Does exceptions exist? If so, what are they?
            // summon->SetCreatorGuid(m_caster->GetObjectGuid());

            // Notify original caster if not done already
            if (m_originalCaster && m_originalCaster != m_caster && m_originalCaster->GetTypeId() == TYPEID_UNIT && m_originalCaster->AI())
            {
                m_originalCaster->AI()->JustSummoned(summon);
            }
        }
        else
        {
            return false;
        }

    return true;
}

bool Spell::DoSummonCritter(CreatureSummonPositions& list, SummonPropertiesEntry const* prop, SpellEffectEntry const* effect, uint32 /*level*/)
{
    MANGOS_ASSERT(!list.empty() && prop);

    // ATM only first position is supported for summoning
    uint32 pet_entry = effect->EffectMiscValue_0;
    CreatureInfo const* cInfo = ObjectMgr::GetCreatureTemplate(pet_entry);
    if (!cInfo)
    {
        sLog.outErrorDb("Spell::DoSummonCritter: creature entry %u not found for spell %u.", pet_entry, m_spellInfo->ID);
        return false;
    }

    Pet* old_critter = m_caster->GetMiniPet();

    // for same pet just despawn (player unsummon command)
    if (m_caster->GetTypeId() == TYPEID_PLAYER && old_critter && old_critter->GetEntry() == pet_entry)
    {
        m_caster->RemoveMiniPet();
        return false;
    }

    // despawn old pet before summon new
    if (old_critter)
    {
        m_caster->RemoveMiniPet();
    }

    // for (CreatureSummonPositions::iterator itr = list.begin(); itr != list.end(); ++itr)
    CreatureCreatePos pos(m_caster->GetMap(), list[0].x, list[0].y, list[0].z, m_caster->Where().Facing(), m_caster->GetPhaseMask());

    // summon new pet
    Pet* critter = new Pet(MINI_PET);

    uint32 pet_number = sObjectMgr.GeneratePetNumber();
    if (!critter->Create(m_caster->GetMap()->GenerateLocalLowGuid(HIGHGUID_PET), pos, cInfo, pet_number))
    {
        sLog.outError("Spell::EffectSummonCritter, spellid %u: no such creature entry %u", m_spellInfo->ID, pet_entry);
        delete critter;
        return false;
    }

    // itr!
    list[0].creature = critter;

    critter->SetSpawn(pos);

    // critter->SetName("");                                // generated by client
    critter->SetOwnerGuid(m_caster->GetObjectGuid());
    critter->SetCreatorGuid(m_caster->GetObjectGuid());

    critter->SetUInt32Value(UNIT_CREATED_BY_SPELL, m_spellInfo->ID);

    critter->InitPetCreateSpells();                         // e.g. disgusting oozeling has a create spell as critter...
    // critter->InitLevelupSpellsForLevel();                // none?
    critter->SelectLevel(critter->GetCreatureInfo());       // some summoned creaters have different from 1 DB data for level/hp
    critter->SetUInt32Value(UNIT_NPC_FLAGS, critter->GetCreatureInfo()->NpcFlags);
    // some mini-pets have quests
    // set timer for unsummon
    if (m_duration > 0)
    {
        critter->SetDuration(m_duration);
    }

    m_caster->SetMiniPet(critter);

    return true;
}

bool Spell::DoSummonGuardian(CreatureSummonPositions& list, SummonPropertiesEntry const* prop, SpellEffectEntry const* effect, uint32 level)
{
    MANGOS_ASSERT(!list.empty() && prop);

    uint32 pet_entry = effect->EffectMiscValue_0;
    CreatureInfo const* cInfo = ObjectMgr::GetCreatureTemplate(pet_entry);
    if (!cInfo)
    {
        sLog.outErrorDb("Spell::DoSummonGuardian: creature entry %u not found for spell %u.", pet_entry, m_spellInfo->ID);
        return false;
    }

    PetType petType = prop->Title == UNITNAME_SUMMON_TITLE_COMPANION ? PROTECTOR_PET : GUARDIAN_PET;

    // second direct cast unsummon guardian(s) (guardians without like functionality have cooldown > spawn time)
    if (!m_IsTriggeredSpell && m_caster->GetTypeId() == TYPEID_PLAYER)
    {
        bool found = false;
        // including protector
        while (Pet* old_summon = m_caster->FindGuardianWithEntry(pet_entry))
        {
            old_summon->Unsummon(PET_SAVE_AS_DELETED, m_caster);
            found = true;
        }

        if (found)
        {
            return false;
        }
    }

    // protectors allowed only in single amount
    if (petType == PROTECTOR_PET)
        if (Pet* old_protector = m_caster->GetProtectorPet())
        {
            old_protector->Unsummon(PET_SAVE_AS_DELETED, m_caster);
        }

    // in another case summon new
    bool const commanded = Spells::CommandedPetsGroup(prop->ID);

    for (CreatureSummonPositions::iterator itr = list.begin(); itr != list.end(); ++itr)
    {
        Pet* spawnCreature = new Pet(petType);

        CreatureCreatePos pos(m_caster->GetMap(), itr->x, itr->y, itr->z, -m_caster->Where().Facing(), m_caster->GetPhaseMask());

        uint32 pet_number = sObjectMgr.GeneratePetNumber();
        if (!spawnCreature->Create(m_caster->GetMap()->GenerateLocalLowGuid(HIGHGUID_PET), pos, cInfo, pet_number))
        {
            sLog.outError("Spell::DoSummonGuardian: can't create creature entry %u for spell %u.", pet_entry, m_spellInfo->ID);
            delete spawnCreature;
            return false;
        }

        itr->creature = spawnCreature;

        spawnCreature->SetSpawn(pos);

        if (m_duration > 0)
        {
            spawnCreature->SetDuration(m_duration);
        }

        CreatureInfo const* cInfo = spawnCreature->GetCreatureInfo();

        // spawnCreature->SetName("");                      // generated by client
        spawnCreature->SetOwnerGuid(m_caster->GetObjectGuid());
        spawnCreature->SetUInt32Value(UNIT_FIELD_FLAGS, cInfo->UnitFlags);
        spawnCreature->SetUInt32Value(UNIT_NPC_FLAGS, cInfo->NpcFlags);
        spawnCreature->setFaction(m_caster->getFaction());
        spawnCreature->SetUInt32Value(UNIT_FIELD_PET_NAME_TIMESTAMP, 0);
        spawnCreature->SetCreatorGuid(m_caster->GetObjectGuid());
        spawnCreature->SetUInt32Value(UNIT_CREATED_BY_SPELL, m_spellInfo->ID);

        spawnCreature->InitStatsForLevel(level);
        Combat::TakeOwnerHitSnapshot(*spawnCreature);

        if (CharmInfo* charmInfo = spawnCreature->GetCharmInfo())
        {
            charmInfo->SetPetNumber(pet_number, false);

            if (spawnCreature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE))
            {
                charmInfo->SetReactState(REACT_PASSIVE);
            }
            else if ((cInfo->ExtraFlags & CREATURE_FLAG_EXTRA_NO_MELEE) || petType == PROTECTOR_PET)
            {
                charmInfo->SetReactState(REACT_DEFENSIVE);
            }
            else
            {
                charmInfo->SetReactState(ReactStates(Spells::GuardianSummonStance(m_spellInfo->ID)));
            }
        }

        // Feral Spirit's wolves and the treants are commanded from a pet bar: the commands and reactions reach them
        if (commanded)
        {
            spawnCreature->SetCommanded(true);
            if (CharmInfo* charmInfo = spawnCreature->GetCharmInfo())
            {
                charmInfo->InitPetActionBar();
            }
        }

        m_caster->AddGuardian(spawnCreature);
    }

    return true;
}

bool Spell::DoSummonTotem(SpellEffectEntry const* effect, uint8 slot_dbc)
{
    Player* const casterPlayer = m_caster->ToPlayer();

    // DBC store slots starting from 1, with no slot 0 value)
    int slot = slot_dbc ? slot_dbc - 1 : TOTEM_SLOT_NONE;

    // unsummon old totem
    if (slot < MAX_TOTEM_SLOT)
        if (Totem* OldTotem = m_caster->GetTotem(TotemSlot(slot)))
        {
            OldTotem->UnSummon();
        }

    // the totem stands at the point the cast's target selection gave (a totem effect's targets 41-44 set it: 3 yards
    // from the shaman at the slot's bearing where the effect has no radius, its own radius where it has one, his own
    // spot out of sight), and that point never goes through ClosePointNear, which adds both units' placement extents;
    // a cast with no destination keeps today's free-spot search at the slot's bearing, kTotemFallbackDistance plus
    // both extents
    float const angle = slot < MAX_TOTEM_SLOT ? M_PI_F / MAX_TOTEM_SLOT - (slot * 2 * M_PI_F / MAX_TOTEM_SLOT) : 0;
    float const facing = m_caster->Where().Facing();
    float x = 0.0f, y = 0.0f, z = 0.0f;
    bool const totemTarget = (effect->ImplicitTarget_0 >= TARGET_TOTEM_EARTH && effect->ImplicitTarget_0 <= TARGET_TOTEM_FIRE) ||
                            (effect->ImplicitTarget_1 >= TARGET_TOTEM_EARTH && effect->ImplicitTarget_1 <= TARGET_TOTEM_FIRE);
    bool const hasDestination = totemTarget && (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION) != 0;
    if (hasDestination)
    {
        m_targets.getDestination(x, y, z);
    }
    CreatureCreatePos pos = hasDestination
                                ? CreatureCreatePos(m_caster->GetMap(), x, y, z, facing, m_caster->GetPhaseMask())
                                : CreatureCreatePos(m_caster, facing, Spells::kTotemFallbackDistance, angle);

    CreatureInfo const* cinfo = ObjectMgr::GetCreatureTemplate(effect->EffectMiscValue_0);
    if (!cinfo)
    {
        sLog.outErrorDb("Creature entry %u does not exist but used in spell %u totem summon.", m_spellInfo->ID, effect->EffectMiscValue_0);
        return false;
    }

    Totem* pTotem = new Totem;

    if (!pTotem->Create(m_caster->GetMap()->GenerateLocalLowGuid(HIGHGUID_UNIT), pos, cinfo, m_caster))
    {
        delete pTotem;
        return false;
    }

    pTotem->SetSpawn(pos);

    if (slot < MAX_TOTEM_SLOT)
    {
        m_caster->_AddTotem(TotemSlot(slot), pTotem);
    }

    // pTotem->SetName("");                                 // generated by client
    pTotem->SetOwner(m_caster);
    pTotem->SetTypeBySummonSpell(m_spellInfo);              // must be after Create call where m_spells initialized

    pTotem->SetDuration(m_duration);

    // the mana this cast took, its modifiers applied (a triggered cast took none): Totemic Recall gives a share of it back
    pTotem->SetSummonCost(m_powerCost);

    if (damage)                                             // if not spell info, DB values used
    {
        pTotem->SetMaxHealth(damage);
        pTotem->SetHealth(damage);
    }

    pTotem->SetUInt32Value(UNIT_CREATED_BY_SPELL, m_spellInfo->ID);

    if (casterPlayer)
    {
        pTotem->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    }

    if (m_caster->IsPvP())
    {
        pTotem->SetPvP(true);
    }

    if (m_caster->IsFFAPvP())
    {
        pTotem->SetFFAPvP(true);
    }

    // sending SMSG_TOTEM_CREATED before add to map (done in Summon)
    if (slot < MAX_TOTEM_SLOT && casterPlayer)
    {
        sSpellEffectNotices.TotemCreated(*casterPlayer, uint8(slot), pTotem->GetObjectGuid(), uint32(m_duration), m_spellInfo->ID);
    }

    pTotem->Summon(m_caster);

    return false;
}

bool Spell::DoSummonPossessed(CreatureSummonPositions& list, SummonPropertiesEntry const* prop, SpellEffectEntry const* effect, uint32 /*level*/)
{
    MANGOS_ASSERT(!list.empty() && prop);

    uint32 const& creatureEntry = effect->EffectMiscValue_0;

    Creature* newCreature = m_caster->TakePossessOf(m_spellInfo, prop, effect, list[0].x, list[0].y, list[0].z, m_caster->Where().Facing());
    if (!newCreature)
    {
        sLog.outError("Spell::DoSummonPossessed: creature entry %d for spell %u could not be summoned.", creatureEntry, m_spellInfo->ID);
        return false;
    }

    list[0].creature = newCreature;

    // Notify Summoner
    if (m_originalCaster && m_originalCaster != m_caster && m_originalCaster->GetTypeId() == TYPEID_UNIT && m_originalCaster->AI())
    {
        m_originalCaster->AI()->JustSummoned(list[0].creature);
    }

    return true;
}

bool Spell::DoSummonPet(SpellEffectEntry const* effect)
{
    Player* const casterPlayer = m_caster->ToPlayer();

    if (m_caster->GetPetGuid())
    {
        return false;
    }

    if (!unitTarget)
    {
        return false;
    }

    uint32 pet_entry = effect->EffectMiscValue_0;
    CreatureInfo const* cInfo = ObjectMgr::GetCreatureTemplate(pet_entry);
    if (!cInfo)
    {
        sLog.outErrorDb("Spell::DoSummonPet: creature entry %u not found for spell %u.", pet_entry, m_spellInfo->ID);
        return false;
    }

    Pet* spawnCreature = new Pet();

    // set timer for unsummon
    if (m_duration > 0)
    {
        spawnCreature->SetDuration(m_duration);
    }

    if (casterPlayer)
    {
        // a pet on a timer is made afresh: nothing of it is saved, and nothing saved is brought back as it
        if (m_duration <= 0 && spawnCreature->LoadPetFromDB(casterPlayer, pet_entry))
        {
            // Summon in dest location. LoadPetFromDB has added the pet to the map, so it is moved through the map.
            if (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION)
            {
                spawnCreature->NearTeleportTo(m_targets.m_destX, m_targets.m_destY, m_targets.m_destZ, -m_caster->Where().Facing());
            }

            // a pet of a spell that names one for the Assist stance comes back in it, on the bar too, and attacks
            if (Spells::SummonedPetAssists(m_spellInfo->ID))
            {
                spawnCreature->GetCharmInfo()->SetReactState(REACT_ASSIST);
                casterPlayer->PetSpellInitialize();
                StartSummonedPetAttack(*m_caster, m_targets.getUnitTarget(), *spawnCreature);
            }

            return true;
        }

        spawnCreature->setPetType(SUMMON_PET);
    }
    else
    {
        spawnCreature->setPetType(GUARDIAN_PET);
    }

    // Summon in dest location
    CreatureCreatePos pos(m_caster->GetMap(), m_targets.m_destX, m_targets.m_destY, m_targets.m_destZ, -m_caster->Where().Facing(), m_caster->GetPhaseMask());

    if (!(m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION))
    {
        pos = CreatureCreatePos(m_caster, -m_caster->Where().Facing());
    }

    Map* map = m_caster->GetMap();
    uint32 pet_number = sObjectMgr.GeneratePetNumber();
    if (!spawnCreature->Create(map->GenerateLocalLowGuid(HIGHGUID_PET), pos, cInfo, pet_number))
    {
        sLog.outErrorDb("Spell::EffectSummon: can't create creature with entry %u for spell %u", cInfo->Entry, m_spellInfo->ID);
        delete spawnCreature;
        return false;
    }

    uint32 level = std::max(m_caster->getLevel() + effect->EffectAmplitude, 1.0f);

    spawnCreature->SetSpawn(pos);

    spawnCreature->SetOwnerGuid(m_caster->GetObjectGuid());
    spawnCreature->setFaction(m_caster->getFaction());
    spawnCreature->SetUInt32Value(UNIT_FIELD_PET_NAME_TIMESTAMP, 0);
    spawnCreature->SetCreatorGuid(m_caster->GetObjectGuid());
    spawnCreature->SetUInt32Value(UNIT_CREATED_BY_SPELL, m_spellInfo->ID);

    spawnCreature->InitStatsForLevel(level);
    if (m_duration > 0)
    {
        Combat::TakeOwnerHitSnapshot(*spawnCreature);
    }

    spawnCreature->GetCharmInfo()->SetPetNumber(pet_number, false);

    spawnCreature->InitPetCreateSpells();
    spawnCreature->InitLevelupSpellsForLevel();

    // spawnCreature->SetName("");                          // generated by client

    map->Add<Creature>(spawnCreature);
    spawnCreature->AIM_Initialize();

    m_caster->SetPet(spawnCreature);

    if (casterPlayer)
    {
        // a pet of a spell that names one takes the Assist stance in place of Defensive, before the bar is sent
        bool const assists = Spells::SummonedPetAssists(m_spellInfo->ID);
        spawnCreature->GetCharmInfo()->SetReactState(assists ? REACT_ASSIST : REACT_DEFENSIVE);
        spawnCreature->SavePetToDB(PET_SAVE_AS_CURRENT);
        casterPlayer->PetSpellInitialize();
        if (assists)
        {
            StartSummonedPetAttack(*m_caster, m_targets.getUnitTarget(), *spawnCreature);
        }
    }
    else
    {
        // Notify Summoner
        if (m_originalCaster && (m_originalCaster != m_caster)
            && (m_originalCaster->GetTypeId() == TYPEID_UNIT) && m_originalCaster->AI())
        {
            m_originalCaster->AI()->JustSummoned(spawnCreature);
            if (m_originalCaster->IsInCombat() && !(spawnCreature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE)))
            {
                spawnCreature->AI()->AttackStart(m_originalCaster->getAttackerForHelper());
            }
        }
        else if ((m_caster->GetTypeId() == TYPEID_UNIT) && m_caster->AI())
        {
            m_caster->AI()->JustSummoned(spawnCreature);
            if (m_caster->IsInCombat() && !(spawnCreature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE)))
            {
                spawnCreature->AI()->AttackStart(m_caster->getAttackerForHelper());
            }
        }
    }

    return true;
}

bool Spell::DoSummonVehicle(CreatureSummonPositions& list, SummonPropertiesEntry const* prop, SpellEffectEntry const * effect, uint32 /*level*/)
{
    MANGOS_ASSERT(!list.empty() && prop);

    uint32 creatureEntry = effect->EffectMiscValue_0;
    CreatureInfo const* cInfo = ObjectMgr::GetCreatureTemplate(creatureEntry);
    if (!cInfo)
    {
        sLog.outErrorDb("Spell::DoSummonVehicle: creature entry %u not found for spell %u.", creatureEntry, m_spellInfo->ID);
        return false;
    }

    Creature* spawnCreature = m_caster->SummonCreature(creatureEntry, list[0].x, list[0].y, list[0].z, m_caster->Where().Facing(),
                              (m_duration == 0) ? TEMPSPAWN_CORPSE_DESPAWN : TEMPSPAWN_TIMED_OOC_OR_CORPSE_DESPAWN, m_duration);

    if (!spawnCreature)
    {
        sLog.outError("Spell::DoSummonVehicle: creature entry %u for spell %u could not be summoned.", creatureEntry, m_spellInfo->ID);
        return false;
    }

    list[0].creature = spawnCreature;

    // Changes to be sent
    spawnCreature->SetCreatorGuid(m_caster->GetObjectGuid());
    spawnCreature->SetUInt32Value(UNIT_CREATED_BY_SPELL, m_spellInfo->ID);
    //spawnCreature->SetLevel(level); // Do we need to set level for vehicles?

    // Board the caster right after summoning
    SpellEntry const* controlSpellEntry = sSpellStore.LookupEntry(effect->CalculateSimpleValue());
    if (controlSpellEntry && IsSpellHaveAura(controlSpellEntry, SPELL_AURA_CONTROL_VEHICLE))
    {
        m_caster->CastSpell(spawnCreature, controlSpellEntry, true);
    }
    else
    {
        m_caster->CastSpell(spawnCreature, SPELL_RIDE_VEHICLE_HARDCODED, true);
    }

    // If the boarding failed...
    if (!spawnCreature->Auras().HasAuraType(SPELL_AURA_CONTROL_VEHICLE))
    {
        spawnCreature->ForcedDespawn();
        return false;
    }

    // Notify Summoner
    if (m_originalCaster && m_originalCaster != m_caster && m_originalCaster->GetTypeId() == TYPEID_UNIT && m_originalCaster->AI())
    {
        m_originalCaster->AI()->JustSummoned(spawnCreature);
    }
    return true;
}
