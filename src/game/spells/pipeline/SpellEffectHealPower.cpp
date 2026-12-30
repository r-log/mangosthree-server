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

#include "Platform/Define.h"
#include <vector>
#include "Database/DatabaseEnv.h"
#include "economy/LivingElements.h"
#include "maps/GridMap.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "spells/data/SpellMgr.h"
#include "entities/player/Player.h"
#include "economy/SkillExtraItems.h"
#include "entities/unit/Unit.h"
#include "spells/pipeline/Spell.h"
#include "entities/unit/DynamicObject.h"
#include "spells/auras/SpellAuras.h"
#include "data/dbc/SharedDefines.h"
#include "entities/gameobject/GameObject.h"
#include "pvp/battleground/BattleGround.h"
#include "data/records/Language.h"
#include "Utilities/Util.h"
#include "data/hooks/DbScriptHooks.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "Geometry/Vector3.h"
#include "economy/LootMgr.h"
#include <random>

#include "maps/Transports.h"
#include "maps/TransportMap.h"
#include "spells/handlers/SpellEffectHealPowerHandlers.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "combat/HostileRefManager.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitCasting.h"

/**
 * @brief Creates and attaches an aura effect to the current unit target.
 *
 * @param effect The aura effect index.
 */
void Spell::EffectApplyAura(SpellEffectEntry const* effect)
{
    if (!unitTarget)
    {
        return;
    }

    // ghost spell check, allow apply any auras at player loading in ghost mode (will be cleanup after load)
    if ((!unitTarget->IsAlive() && !(IsDeathOnlySpell(m_spellInfo) || IsDeathPersistentSpell(m_spellInfo))) &&
            !unitTarget->IsLoading())
        return;

    Unit* caster = GetAffectiveCaster();
    if (!caster)
    {
        // FIXME: currently we can't have auras applied explicitly by gameobjects
        // so for auras from wild gameobjects (no owner) target used
        if (m_originalCasterGUID.IsGameObject())
        {
            caster = unitTarget;
        }
        else
        {
            return;
        }
    }

    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "Spell: Aura is: %u", effect->EffectAura);

    Aura* aur = CreateAura(m_spellInfo, SpellEffectIndex(effect->EffectIndex), &m_currentBasePoints[effect->EffectIndex], m_spellAuraHolder, unitTarget, caster, m_CastItem);
    m_spellAuraHolder->AddAura(aur, SpellEffectIndex(effect->EffectIndex));
}

void Spell::EffectUnlearnSpecialization(SpellEffectEntry const* effect)
{
    Player* _player = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!_player)
    {
        return;
    }

    uint32 spellToUnlearn = effect->EffectTriggerSpell;

    _player->removeSpell(spellToUnlearn);

    if (WorldObject const* caster = GetCastingObject())
    {
        DEBUG_LOG("Spell: %s has unlearned spell %u at %s", _player->GetGuidStr().c_str(), spellToUnlearn, caster->GetGuidStr().c_str());
    }
}

/**
 * @brief Drains power from the unit target and optionally restores mana to the caster.
 *
 * @param effect The effect index defining the drained power type.
 */
void Spell::EffectPowerDrain(SpellEffectEntry const* effect)
{
    if (effect->EffectMiscValue_0 < 0 || uint32(effect->EffectMiscValue_0) >= MAX_POWERS)
    {
        return;
    }

    Powers drain_power = Powers(effect->EffectMiscValue_0);

    if (!unitTarget)
    {
        return;
    }
    if (!unitTarget->IsAlive())
    {
        return;
    }
    if (unitTarget->GetPowerType() != drain_power)
    {
        return;
    }
    if (damage < 0)
    {
        return;
    }

    uint32 curPower = unitTarget->GetPower(drain_power);

    // add spell damage bonus
    damage = m_caster->Combat().SpellDamageBonusDone(unitTarget, m_spellInfo, uint32(damage), SPELL_DIRECT_DAMAGE);
    damage = unitTarget->Combat().SpellDamageBonusTaken(m_caster, m_spellInfo, uint32(damage), SPELL_DIRECT_DAMAGE);

    // Cata 4.0.1: TBC-era crit-resilience mana-drain reduction removed
    // (resilience no longer has a separate crit-specific path).
    uint32 power = damage;

    int32 new_damage;
    if (curPower < power)
    {
        new_damage = curPower;
    }
    else
    {
        new_damage = power;
    }

    unitTarget->ModifyPower(drain_power, -new_damage);

    // Don`t restore from self drain
    if (drain_power == POWER_MANA && m_caster != unitTarget)
    {
        float manaMultiplier = effect->EffectAmplitude;
        if (manaMultiplier==0)
        {
            manaMultiplier = 1;
        }

        if (SpellModMgr* modOwner = m_caster->GetSpellMods())
        {
            modOwner->ApplySpellMod(m_spellInfo->ID, SPELLMOD_MULTIPLE_VALUE, manaMultiplier);
        }

        int32 gain = int32(new_damage * manaMultiplier);

        m_caster->Combat().EnergizeBySpell(m_caster, m_spellInfo->ID, gain, POWER_MANA);
    }
}

/**
 * @brief Starts a scripted event defined by the spell effect.
 *
 * @param effect The effect index providing the event identifier.
 */
void Spell::EffectSendEvent(SpellEffectEntry const* effect)
{
    /*
    we do not handle a flag dropping or clicking on flag in battleground by sendevent system
    TODO: Actually, why not...
    */
    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "Spell ScriptStart %u for spellid %u in EffectSendEvent ", effect->EffectMiscValue_0, m_spellInfo->ID);
    StartEvents_Event(m_caster->GetMap(), effect->EffectMiscValue_0, m_caster, focusObject, true, m_caster);
}

/**
 * @brief Burns target power and converts it into spell damage.
 *
 * @param effect The effect index defining the burned power type.
 */
void Spell::EffectPowerBurn(SpellEffectEntry const* effect)
{
    if (effect->EffectMiscValue_0 < 0 || uint32(effect->EffectMiscValue_0) >= MAX_POWERS)
    {
        return;
    }

    Powers powertype = Powers(effect->EffectMiscValue_0);

    if (!unitTarget)
    {
        return;
    }
    if (!unitTarget->IsAlive())
    {
        return;
    }
    if (unitTarget->GetPowerType() != powertype)
    {
        return;
    }
    if (damage < 0)
    {
        return;
    }

    // burn x% of target's mana, up to maximum of 2x% of caster's mana (Mana Burn)
    if (m_spellInfo->GetManaCostPercentage())
    {
        int32 maxdamage = m_caster->GetMaxPower(powertype) * damage * 2 / 100;
        damage = unitTarget->GetMaxPower(powertype) * damage / 100;
        if (damage > maxdamage)
        {
            damage = maxdamage;
        }
    }

    int32 curPower = int32(unitTarget->GetPower(powertype));

    // Cata 4.0.1: TBC-era crit-resilience mana-drain reduction removed
    // (resilience no longer has a separate crit-specific path).
    int32 power = damage;

    int32 new_damage = (curPower < power) ? curPower : power;

    unitTarget->ModifyPower(powertype, -new_damage);
    float multiplier = effect->EffectAmplitude;

    if (SpellModMgr* modOwner = m_caster->GetSpellMods())
    {
        modOwner->ApplySpellMod(m_spellInfo->ID, SPELLMOD_MULTIPLE_VALUE, multiplier);
    }

    new_damage = int32(new_damage * multiplier);
    m_damage += new_damage;
}

/**
 * @brief Accumulates healing for the current unit target.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectHeal(SpellEffectEntry const* /*effect*/)
{
    Player* const targetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;

    if (unitTarget && unitTarget->IsAlive() && damage >= 0)
    {
        // Try to get original caster
        Unit* caster = GetAffectiveCaster();
        if (!caster)
        {
            return;
        }

        int32 addhealth = damage;

        // Seal of Light proc
        if (m_spellInfo->ID == 20167)
        {
            float ap = caster->GetTotalAttackPowerValue(BASE_ATTACK);
            int32 holy = caster->Combat().SpellBaseHealingBonusDone(GetSpellSchoolMask(m_spellInfo));
            if (holy < 0)
            {
                holy = 0;
            }
            addhealth += int32(ap * 0.15) + int32(holy * 15 / 100);
        }
        // Vessel of the Naaru (Vial of the Sunwell trinket)
        else if (m_spellInfo->ID == 45064)
        {
            // Amount of heal - depends from stacked Holy Energy
            int damageAmount = 0;
            UnitAuras::AuraList const& mDummyAuras = m_caster->Auras().GetAurasByType(SPELL_AURA_DUMMY);
            for (UnitAuras::AuraList::const_iterator i = mDummyAuras.begin(); i != mDummyAuras.end(); ++i)
                if ((*i)->GetId() == 45062)
                {
                    damageAmount += (*i)->GetModifier()->m_amount;
                }
            if (damageAmount)
            {
                m_caster->Auras().RemoveAurasDueToSpell(45062);
            }

            addhealth += damageAmount;
        }
        // Death Pact (percent heal)
        else if (m_spellInfo->ID == 48743)
        {
            addhealth = addhealth * unitTarget->GetMaxHealth() / 100;
        }
        // Runic Healing Injector & Healing Potion Injector effect increase for engineers
        else if ((m_spellInfo->ID == 67486 || m_spellInfo->ID == 67489) && targetPlayer)
        {
            if (targetPlayer->HasSkill(SKILL_ENGINEERING))
            {
                addhealth += int32(addhealth * 0.25);
            }
        }

        // the cast's word reaches the heal-done rows (Chain Heal's reads what its first target held)
        float done = 0.0f;
        addhealth = caster->Combat().SpellHealingBonusDone(unitTarget, m_spellInfo, addhealth, HEAL, 1, &m_scriptWord, &done);
        // a chain's jump cuts the whole done amount, spell power share included
        if (m_hitMultiplier != 1.0f)
        {
            addhealth = int32(addhealth * m_hitMultiplier);
            done *= m_hitMultiplier;
        }
        m_healingBeforeTaken += addhealth;
        addhealth = unitTarget->Combat().SpellHealingBonusTaken(caster, m_spellInfo, done, HEAL);

        m_healing += addhealth;
    }
}

void Spell::EffectHealPct(SpellEffectEntry const* /*effect*/)
{
    if (unitTarget && unitTarget->IsAlive() && damage >= 0)
    {
        // Try to get original caster
        Unit* caster = GetAffectiveCaster();
        if (!caster)
        {
            return;
        }

        uint32 addhealth = unitTarget->GetMaxHealth() * damage / 100;

        float done = 0.0f;
        addhealth = caster->Combat().SpellHealingBonusDone(unitTarget, m_spellInfo, addhealth, HEAL, 1, NULL, &done);
        // the hit deals it, as EffectHeal's: its crit, its absorb and its procs
        m_healingBeforeTaken += addhealth;
        m_healing += unitTarget->Combat().SpellHealingBonusTaken(caster, m_spellInfo, done, HEAL);
    }
}

/**
 * @brief Heals a mechanical target immediately.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectHealMechanical(SpellEffectEntry const* /*effect*/)
{
    // Mechanic creature type should be correctly checked by targetCreatureType field
    if (unitTarget && unitTarget->IsAlive() && damage >= 0)
    {
        // Try to get original caster
        Unit* caster = GetAffectiveCaster();
        if (!caster)
        {
            return;
        }

        float done = 0.0f;
        caster->Combat().SpellHealingBonusDone(unitTarget, m_spellInfo, damage, HEAL, 1, NULL, &done);
        uint32 const addhealth = unitTarget->Combat().SpellHealingBonusTaken(caster, m_spellInfo, done, HEAL);

        uint32 absorb = 0;
        unitTarget->Combat().CalculateHealAbsorb(addhealth, &absorb);

        caster->Combat().DealHeal(unitTarget, addhealth - absorb, m_spellInfo, false, absorb);
    }
}

/**
 * @brief Damages the target and heals the caster for a portion of the damage dealt.
 *
 * @param effect The effect index providing the leech multiplier.
 */
void Spell::EffectHealthLeech(SpellEffectEntry const* effect)
{
    if (!unitTarget)
    {
        return;
    }
    if (!unitTarget->IsAlive())
    {
        return;
    }

    if (damage < 0)
    {
        return;
    }

    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "HealthLeech :%i", damage);

    uint32 curHealth = unitTarget->GetHealth();
    damage = m_caster->Combat().SpellNonMeleeDamageLog(unitTarget, m_spellInfo->ID, damage);
    if ((int32)curHealth < damage)
    {
        damage = curHealth;
    }

    float multiplier = effect->EffectAmplitude;

    if (SpellModMgr* modOwner = m_caster->GetSpellMods())
    {
        modOwner->ApplySpellMod(m_spellInfo->ID, SPELLMOD_MULTIPLE_VALUE, multiplier);
    }

    int32 heal = int32(damage * multiplier);
    if (m_caster->IsAlive())
    {
        heal = m_caster->Combat().SpellHealingBonusTaken(m_caster, m_spellInfo, heal, HEAL);

        uint32 absorb = 0;
        m_caster->Combat().CalculateHealAbsorb(heal, &absorb);

        m_caster->Combat().DealHeal(m_caster, heal - absorb, m_spellInfo, false, absorb);
    }
}

/**
 * @brief Creates an item and stores it in the player's inventory.
 *
 * @param effect The effect index creating the item.
 * @param itemtype The item entry to create.
 * @return How many times over the craft's amount was stored (1, or more by a mastery's extra); 0 when nothing was.
 */
uint32 Spell::DoCreateItem(SpellEffectEntry const* effect, uint32 itemtype)
{
    Player* player = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!player)
    {
        return 0;
    }

    // a jewelcrafter's cut of an uncommon gem sometimes comes out perfect; without room for that one it is the plain
    // cut, whose room was checked before the cast
    uint32 newitemid = itemtype;
    if (uint32 const perfect = RollPerfectItem(m_spellInfo->ID))
    {
        ItemPosCountVec room;
        if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, room, perfect, 1) == EQUIP_ERR_OK)
        {
            newitemid = perfect;
        }
    }
    ItemPrototype const* pProto = ObjectMgr::GetItemPrototype(newitemid);
    if (!pProto)
    {
        player->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, NULL, NULL);
        return 0;
    }

    uint32 num_to_add = damage;

    if (num_to_add < 1)
    {
        num_to_add = 1;
    }
    if (num_to_add > pProto->GetMaxStackSize())
    {
        num_to_add = pProto->GetMaxStackSize();
    }

    // init items_count to 1, since 1 item will be created regardless of specialization
    int items_count = 1;
    // the chance to create additional items
    float additionalCreateChance = 0.0f;
    // the maximum number of created additional items
    uint8 additionalMaxNum = 0;
    // get the chance and maximum number for creating extra items
    if (canCreateExtraItems(player, m_spellInfo->ID, additionalCreateChance, additionalMaxNum))
    {
        // roll with this chance till we roll not to create or we create the max num
        while (roll_chance_f(additionalCreateChance) && items_count <= additionalMaxNum)
            ++items_count;
    }

    // really will be created more items
    num_to_add *= items_count;

    // can the player store the new item?
    ItemPosCountVec dest;
    uint32 no_space = 0;
    InventoryResult msg = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, newitemid, num_to_add, &no_space);
    if (msg != EQUIP_ERR_OK)
    {
        // convert to possible store amount
        if (msg == EQUIP_ERR_INVENTORY_FULL || msg == EQUIP_ERR_CANT_CARRY_MORE_OF_THIS)
        {
            num_to_add -= no_space;
        }
        else
        {
            // ignore mana gem case (next effect will recharge existing example)
            if (effect->EffectIndex == EFFECT_INDEX_0 && m_spellInfo->GetSpellEffectIdByIndex(EFFECT_INDEX_1) == SPELL_EFFECT_DUMMY )
            {
                return 0;
            }

            // if not created by another reason from full inventory or unique items amount limitation
            player->SendEquipError(msg, NULL, NULL, newitemid);
            return 0;
        }
    }

    if (num_to_add)
    {
        // create the new item and store it
        Item* pItem = player->StoreNewItem(dest, newitemid, true, Item::GenerateItemRandomPropertyId(newitemid));

        // was it successful? return error if not
        if (!pItem)
        {
            player->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, NULL, NULL);
            return 0;
        }

        // set the "Crafted by ..." property of the item
        if (pItem->GetProto()->Class != ITEM_CLASS_CONSUMABLE && pItem->GetProto()->Class != ITEM_CLASS_QUEST)
        {
            pItem->SetGuidValue(ITEM_FIELD_CREATOR, player->GetObjectGuid());
        }

        // send info to the client
        player->SendNewItem(pItem, num_to_add, true, true);

        // we succeeded in creating at least one item, so a levelup is possible
        player->UpdateCraftSkill(m_spellInfo->ID);
        return items_count;
    }

    return 0;
}

/// Rolls Living Elements' loot and stores it: the main helping, which takes the element of the zone the player stands
/// in, or a Transmutation Master's extra one, smaller and random wherever he is.
static void StoreLivingElements(Player& player, bool extra)
{
    Loot loot(NULL);
    loot.FillLoot(LivingElements::SPELL, LootTemplates_Spell, &player, true);
    uint32 const zone = player.GetTerrain()->GetZoneId(player.Where().X(), player.Where().Y(), player.Where().Z());
    uint32 const element = extra ? 0 : LivingElements::ElementOfZone(zone);
    for (LootItem& item : loot.items)
    {
        if (element)
        {
            item.itemid = element;
        }
        if (extra)
        {
            item.count = urand(4, 8);                       // the main helping is 14 to 16
        }
    }
    player.AutoStoreLoot(loot);
}

/**
 * @brief Handles item-creation effects and related special target cleanup.
 *
 * @param effect The effect index creating the item.
 */
void Spell::EffectCreateItem(SpellEffectEntry const* effect)
{
    DoCreateItem(effect, effect->EffectItemType);
}

void Spell::EffectCreateItem2(SpellEffectEntry const* effect)
{
    Player* player = m_caster->ToPlayer();
    if (!player)
    {
        return;
    }

    // explicit item (possible fake)
    uint32 item_id = effect->EffectItemType;

    uint32 const held = item_id ? player->GetInventoryMgr().GetItemCount(item_id) : 0;
    uint32 batches = 1;                                     // a mastery's extra gives loot once more
    if (item_id)
    {
        batches = DoCreateItem(effect, item_id);
    }

    // not explicit loot (with fake item drop if need)
    if (IsLootCraftingSpell(m_spellInfo))
    {
        if (item_id)
        {
            // the named item only stands for the loot: all of what was just made of it goes again
            uint32 const made = player->GetInventoryMgr().GetItemCount(item_id) - held;
            if (!made)
            {
                return;
            }
            player->DestroyItemCount(item_id, made, true);
        }

        // create some random items
        for (uint32 i = 0; i < batches; ++i)
        {
            if (m_spellInfo->ID == LivingElements::SPELL)   // its element goes by the zone
            {
                StoreLivingElements(*player, i != 0);
            }
            else
            {
                player->AutoStoreLoot(NULL, m_spellInfo->ID, LootTemplates_Spell);
            }
        }

        // a craft that names no item has had no skill-up from DoCreateItem
        if (!item_id)
        {
            player->UpdateCraftSkill(m_spellInfo->ID);
        }
    }
}

void Spell::EffectCreateRandomItem(SpellEffectEntry const* /*effect*/)
{
    Player* player = m_caster->ToPlayer();
    if (!player)
    {
        return;
    }

    // create some random items
    player->AutoStoreLoot(NULL, m_spellInfo->ID, LootTemplates_Spell);
}

/**
 * @brief Creates a persistent area aura dynamic object.
 *
 * @param effect The persistent area aura effect index.
 */
void Spell::EffectPersistentAA(SpellEffectEntry const* effect)
{
    Unit* pCaster = GetAffectiveCaster();
    // FIXME: in case wild GO will used wrong affective caster (target in fact) as dynobject owner
    if (!pCaster)
    {
        pCaster = m_caster;
    }

    float radius = GetSpellRadius(sSpellRadiusStore.LookupEntry(effect->GetRadiusIndex()));

    if (SpellModMgr* modOwner = pCaster->GetSpellMods())
    {
        modOwner->ApplySpellMod(m_spellInfo->ID, SPELLMOD_RADIUS, radius);
    }

    DynamicObject* dynObj = new DynamicObject;
    if (!dynObj->Create(pCaster->GetMap()->GenerateLocalLowGuid(HIGHGUID_DYNAMICOBJECT), pCaster, m_spellInfo->ID, SpellEffectIndex(effect->EffectIndex), m_targets.m_destX, m_targets.m_destY, m_targets.m_destZ, m_duration, radius, DYNAMIC_OBJECT_AREA_SPELL))
    {
        delete dynObj;
        return;
    }

    // A deck-anchored area effect belongs to the deck spot, not to the sea underneath.
    // Two ways to be on a deck: the point was ground-targeted on one (the dest carries its
    // guid), or the caster is simply standing on one (a self-centred aura).
    if (ObjectGuid destVessel = m_targets.getDestTransportGuid())
    {
        float lx, ly, lz;
        m_targets.getDestTransportOffset(lx, ly, lz);
        dynObj->BindToTransport(destVessel, lx, ly, lz);
    }
    else if (TransportMap* vessel = pCaster->GetMap()->AsTransport())
    {
        // A self-centred aura on a caster aboard: its anchor is simply the caster's own
        // position on the ship -- exact, and asking for nothing the server has to estimate.
        if (const auto local = vessel->PositionOf(*pCaster))
        {
            dynObj->BindToTransport(vessel->Vessel()->GetObjectGuid(),
                                    local->X(), local->Y(), local->Z());
        }
    }

    pCaster->Casting().AddDynObject(dynObj);
    pCaster->GetMap()->Add(dynObj);
}

/**
 * @brief Restores power to the current unit target.
 *
 * @param effect The effect index defining the power type.
 */
void Spell::EffectEnergize(SpellEffectEntry const* effect)
{
    if (!unitTarget)
    {
        return;
    }
    if (!unitTarget->IsAlive())
    {
        return;
    }

    if (effect->EffectMiscValue_0 < 0 || uint32(effect->EffectMiscValue_0) >= MAX_POWERS)
    {
        return;
    }

    Powers power = Powers(effect->EffectMiscValue_0);

    // a melee strike pays its Holy Power for the hit: the caster has his own entry in the target list, which no roll
    // decides, so the named enemy's result is asked here
    if (power == POWER_HOLY_POWER && unitTarget == m_caster &&
        m_spellInfo->GetDmgClass() == SPELL_DAMAGE_CLASS_MELEE && NamedTargetAvoided())
    {
        return;
    }

    // Some level depends spells
    int level_multiplier = 0;
    int level_diff = 0;
    SpellEffectEnergizeContext ctx(m_caster, unitTarget, damage, level_diff, level_multiplier);
    if (SpellHandlerRegistry::Game().Dispatch<SpellEffectEnergizeSite>(m_spellInfo->ID, ctx).IsReturn())
    {
        return;
    }

    if (level_diff > 0)
    {
        damage -= level_multiplier * level_diff;
    }

    // an amount below 0 moves the signed Eclipse bar towards lunar
    if (damage < 0 && power != POWER_ECLIPSE)
    {
        return;
    }

    if (unitTarget->GetMaxPower(power) == 0)
    {
        return;
    }

    m_caster->Combat().EnergizeBySpell(unitTarget, m_spellInfo->ID, damage, power);

    // Mad Alchemist's Potion
    if (m_spellInfo->ID == 45051)
    {
        // find elixirs on target
        uint32 elixir_mask = 0;
        UnitAuras::SpellAuraHolderMap& Auras = unitTarget->Auras().GetSpellAuraHolderMap();
        for (UnitAuras::SpellAuraHolderMap::iterator itr = Auras.begin(); itr != Auras.end(); ++itr)
        {
            uint32 spell_id = itr->second->GetId();
            if (uint32 mask = sSpellMgr.GetSpellElixirMask(spell_id))
            {
                elixir_mask |= mask;
            }
        }

        // get available elixir mask any not active type from battle/guardian (and flask if no any)
        elixir_mask = (elixir_mask & ELIXIR_FLASK_MASK) ^ ELIXIR_FLASK_MASK;

        // get all available elixirs by mask and spell level
        std::vector<uint32> elixirs;
        SpellElixirMap const& m_spellElixirs = sSpellMgr.GetSpellElixirMap();
        for (SpellElixirMap::const_iterator itr = m_spellElixirs.begin(); itr != m_spellElixirs.end(); ++itr)
        {
            if (itr->second & elixir_mask)
            {
                if (itr->second & (ELIXIR_UNSTABLE_MASK | ELIXIR_SHATTRATH_MASK))
                {
                    continue;
                }

                SpellEntry const *spellInfo = sSpellStore.LookupEntry(itr->first);
                if (spellInfo && (spellInfo->GetSpellLevel() < m_spellInfo->GetSpellLevel() || spellInfo->GetSpellLevel() > unitTarget->getLevel()))
                {
                    continue;
                }

                elixirs.push_back(itr->first);
            }
        }

        if (!elixirs.empty())
        {
            // cast random elixir on target
            uint32 rand_spell = urand(0, elixirs.size() - 1);
            m_caster->CastSpell(unitTarget, elixirs[rand_spell], true, m_CastItem);
        }
    }
}

void Spell::EffectEnergisePct(SpellEffectEntry const* effect)
{
    if (!unitTarget)
    {
        return;
    }
    if (!unitTarget->IsAlive())
    {
        return;
    }

    if (effect->EffectMiscValue_0 < 0 || uint32(effect->EffectMiscValue_0) >= MAX_POWERS)
    {
        return;
    }

    Powers power = Powers(effect->EffectMiscValue_0);

    uint32 maxPower = unitTarget->GetMaxPower(power);
    if (maxPower == 0)
    {
        return;
    }

    uint32 gain = damage * maxPower / 100;
    m_caster->Combat().EnergizeBySpell(unitTarget, m_spellInfo->ID, gain, power);
}

