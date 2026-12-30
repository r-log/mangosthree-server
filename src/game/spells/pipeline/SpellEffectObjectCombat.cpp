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

#include <cmath>
#include "Platform/Define.h"
#include "Common/TimeConstants.h"
#include "Utilities/MathDefines.h"
#include "Database/DatabaseEnv.h"
#include "spells/pipeline/SpellEffectNotices.h"
#include "Log/Log.h"
#include "data/hooks/GameConfig.h"
#include "data/world/ObjectMgr.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/CastRuleTables.h"
#include "spells/data/tables/MovementTables.h"
#include "entities/player/Player.h"
#include "entities/unit/Unit.h"
#include "entities/object/ObjectLookup.h"
#include "spells/pipeline/Spell.h"
#include "entities/unit/DynamicObject.h"
#include "social/groups/Group.h"
#include "data/dbc/SharedDefines.h"
#include "entities/creature/Pet.h"
#include "entities/gameobject/GameObject.h"
#include "entities/creature/Creature.h"
#include "ai/CreatureAI.h"
#include "pvp/battleground/BattleGround.h"
#include "pvp/battleground/BattleGroundEY.h"
#include "pvp/battleground/BattleGroundWS.h"
#include "data/records/Language.h"
#include "Utilities/Util.h"
#include "data/stores/DbScriptStore.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "Geometry/Vector3.h"
#include "economy/LootMgr.h"
#include "movement/typedefs.h"
#include "movement/JumpArc.h"
#include "entities/motion/MotionMaster.h"
#include <random>
#include "spells/handlers/SpellEffectObjectCombatHandlers.h"
#include "spells/SpellScriptQueries.h"
#include "maps/GridMap.h"
#include "spells/pipeline/GatherRules.h"
#include "entities/player/talents/GlyphMgr.h"
#include "entities/player/talents/TalentMgr.h"
#include "entities/player/ClientCallbacks.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "combat/HostileRefManager.h"
#include "entities/player/world/PlayerTransfer.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitCasting.h"

/**
 * @brief Adds flat threat from the caster to the unit target.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectThreat(SpellEffectEntry const* /*effect*/)
{
    if (!unitTarget || !unitTarget->IsAlive() || !m_caster->IsAlive())
    {
        return;
    }

    if (!unitTarget->Combat().CanHaveThreatList())
    {
        return;
    }

    unitTarget->Combat().AddThreat(m_caster, float(damage), false, GetSpellSchoolMask(m_spellInfo), m_spellInfo);
}

/**
 * @brief Heals the target for an amount equal to the caster's maximum health.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectHealMaxHealth(SpellEffectEntry const* /*effect*/)
{
    if (!unitTarget)
    {
        return;
    }
    if (!unitTarget->IsAlive())
    {
        return;
    }

    uint32 heal = m_caster->GetMaxHealth();

    m_healing += heal;
    m_healingBeforeTaken += heal;
}

/**
 * @brief Interrupts interruptible non-melee spells on the unit target. When one of them was being cast or channelled,
 *        the hit's proc event carries PROC_EX_INTERRUPT (SpellMgr::InterruptedACast).
 *
 * @param effect Unused effect index.
 */
void Spell::EffectInterruptCast(SpellEffectEntry const* /*effect*/)
{
    if (!unitTarget)
    {
        return;
    }
    if (!unitTarget->IsAlive())
    {
        return;
    }

    // TODO: not all spells that used this effect apply cooldown at school spells
    // also exist case: apply cooldown to interrupted cast only and to all spells
    for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_MAX_SPELL; ++i)
    {
        Spell* spell = unitTarget->Casting().GetCurrentSpell(CurrentSpellTypes(i));
        if (spell && StopsOnInterrupt(*spell))
        {
            unitTarget->ProhibitSpellSchool(GetSpellSchoolMask(spell->m_spellInfo), GetSpellDuration(m_spellInfo));
            unitTarget->Casting().InterruptSpell(CurrentSpellTypes(i), false);
            m_hitInterruptedCast = true;
        }
    }
}

/**
 * @brief Whether an interrupt effect stops `spell`. The client's test (CGUnit_C::ProcessCastNotInterruptible) reads the
 *        prevention type and Ex7 0x2000 (a cast it never shows as uninterruptible), no interrupt flag; a cast already
 *        released (in flight, SPELL_STATE_DELAYED) is not interrupted, and its school is not locked.
 *
 * @param spell The cast a unit has current.
 * @return true when an interrupt stops it.
 */
bool Spell::StopsOnInterrupt(Spell const& spell)
{
    SpellEntry const* curSpellInfo = spell.m_spellInfo;
    if (!Spells::InterruptStopsCast(curSpellInfo->GetPreventionType(), curSpellInfo->AttributesExG))
    {
        return false;
    }
    return spell.getState() == SPELL_STATE_PREPARING || spell.getState() == SPELL_STATE_CASTING;
}

/**
 * @brief The school mask of the unit's non-melee casts an interrupt effect would stop now.
 *
 * @param unit The unit that may be casting.
 * @return the union of the schools of its casts StopsOnInterrupt accepts; 0 for none.
 */
uint32 Spell::InterruptibleSchools(Unit const& unit)
{
    uint32 schools = 0;
    for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_MAX_SPELL; ++i)
    {
        Spell const* spell = unit.Casting().GetCurrentSpell(CurrentSpellTypes(i));
        if (spell && StopsOnInterrupt(*spell))
        {
            schools |= GetSpellSchoolMask(spell->m_spellInfo);
        }
    }
    return schools;
}

/**
 * @brief Summons a wild game object at the destination or near the caster.
 *
 * @param effect The summon object effect index.
 */
void Spell::EffectSummonObjectWild(SpellEffectEntry const* effect)
{
    Player* const casterPlayer = m_caster->ToPlayer();

    uint32 gameobject_id = effect->EffectMiscValue_0;

    GameObject* pGameObj = new GameObject;

    WorldObject* target = focusObject;
    if (!target)
    {
        target = m_caster;
    }

    float x, y, z;
    if (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION)
    {
        m_targets.getDestination(x, y, z);
    }
    else
    {
        ClosePointNear(*m_caster, x, y, z, DEFAULT_WORLD_OBJECT_SIZE);
    }

    Map* map = target->GetMap();

    if (!pGameObj->Create(map->GenerateLocalLowGuid(HIGHGUID_GAMEOBJECT), gameobject_id, map,
                          m_caster->GetPhaseMask(), x, y, z, target->Where().Facing()))
    {
        delete pGameObj;
        return;
    }

    pGameObj->SetRespawnTime(m_duration > 0 ? m_duration / IN_MILLISECONDS : 0);
    pGameObj->SetSpellId(m_spellInfo->ID);

    // Wild object not have owner and check clickable by players
    map->Add(pGameObj);

    // Store the GO to the caster
    m_caster->Casting().AddWildGameObject(pGameObj);

    if (pGameObj->GetGoType() == GAMEOBJECT_TYPE_FLAGDROP && casterPlayer)
    {
        BattleGround* bg = casterPlayer->GetBattleGround();

        switch (pGameObj->GetMapId())
        {
            case 489:                                       // WS
            {
                if (bg && bg->GetTypeID() == BATTLEGROUND_WS && bg->GetStatus() == STATUS_IN_PROGRESS)
                {
                    Team team = casterPlayer->GetTeam() == ALLIANCE ? HORDE : ALLIANCE;

                    ((BattleGroundWS*)bg)->SetDroppedFlagGuid(pGameObj->GetObjectGuid(), team);
                }
                break;
            }
            case 566:                                       // EY
            {
                if (bg && bg->GetTypeID() == BATTLEGROUND_EY && bg->GetStatus() == STATUS_IN_PROGRESS)
                {
                    ((BattleGroundEY*)bg)->SetDroppedFlagGuid(pGameObj->GetObjectGuid());
                }
                break;
            }
        }
    }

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

/**
 * @brief Clears combat and threat state for the target.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectSanctuary(SpellEffectEntry const* /*effect*/)
{
    if (!unitTarget)
    {
        return;
    }
    // unitTarget->CombatStop();

    unitTarget->Combat().CombatStop();
    unitTarget->Combat().GetHostileRefManager().deleteReferences();  // stop all fighting
}

/**
 * @brief Adds combo points to the caster for the unit target.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectAddComboPoints(SpellEffectEntry const* /*effect*/)
{
    if (!unitTarget)
    {
        return;
    }

    if (damage <= 0)
    {
        return;
    }

    Spells::GiveComboPoints(*m_caster, *unitTarget, int8(damage));
}

/**
 * @brief Creates a duel flag object and starts a duel request between two players.
 *
 * @param effect The effect index containing the duel flag game object id.
 */
void Spell::EffectDuel(SpellEffectEntry const* effect)
{
    Player* caster = m_caster ? m_caster->ToPlayer() : NULL;
    Player* target = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!caster || !target)
    {
        return;
    }


    // caster or target already have requested duel
    if (caster->duel || target->duel || !target->GetSocial() || target->GetSocial()->HasIgnore(caster->GetObjectGuid()))
    {
        return;
    }

    // Players can only fight a duel with each other outside (=not inside dungeons and not in capital cities)
    AreaTableEntry const* casterAreaEntry = GetAreaEntryByAreaID(caster->GetTerrain()->GetAreaId(caster->Where().X(), caster->Where().Y(), caster->Where().Z()));
    if (casterAreaEntry && !(casterAreaEntry->Flags & AREA_FLAG_DUEL))
    {
        SendCastResult(SPELL_FAILED_NO_DUELING);            // Dueling isn't allowed here
        return;
    }

    AreaTableEntry const* targetAreaEntry = GetAreaEntryByAreaID(target->GetTerrain()->GetAreaId(target->Where().X(), target->Where().Y(), target->Where().Z()));
    if (targetAreaEntry && !(targetAreaEntry->Flags & AREA_FLAG_DUEL))
    {
        SendCastResult(SPELL_FAILED_NO_DUELING);            // Dueling isn't allowed here
        return;
    }

    // CREATE DUEL FLAG OBJECT
    GameObject* pGameObj = new GameObject;

    uint32 gameobject_id = effect->EffectMiscValue_0;

    Map* map = m_caster->GetMap();
    float x = (m_caster->Where().X() + unitTarget->Where().X()) * 0.5f;
    float y = (m_caster->Where().Y() + unitTarget->Where().Y()) * 0.5f;
    float z = m_caster->Where().Z();
    ClampToAllowedZ(*m_caster, x, y, z);
    if (!pGameObj->Create(map->GenerateLocalLowGuid(HIGHGUID_GAMEOBJECT), gameobject_id, map, m_caster->GetPhaseMask(), x, y, z, m_caster->Where().Facing()))
    {
        delete pGameObj;
        return;
    }

    pGameObj->SetUInt32Value(GAMEOBJECT_FACTION, m_caster->getFaction());
    pGameObj->SetUInt32Value(GAMEOBJECT_LEVEL, m_caster->getLevel() + 1);

    pGameObj->SetRespawnTime(m_duration > 0 ? m_duration / IN_MILLISECONDS : 0);
    pGameObj->SetSpellId(m_spellInfo->ID);

    m_caster->Casting().AddGameObject(pGameObj);
    map->Add(pGameObj);
    // END

    // Send request
    sSpellEffectNotices.DuelRequested(*caster, *target, pGameObj->GetObjectGuid());

    // create duel-info
    DuelInfo* duel   = new DuelInfo;
    duel->initiator  = caster;
    duel->opponent   = target;
    duel->startTime  = 0;
    duel->startTimer = 0;
    caster->duel     = duel;

    DuelInfo* duel2   = new DuelInfo;
    duel2->initiator  = caster;
    duel2->opponent   = caster;
    duel2->startTime  = 0;
    duel2->startTimer = 0;
    target->duel      = duel2;

    caster->SetGuidValue(PLAYER_DUEL_ARBITER, pGameObj->GetObjectGuid());
    target->SetGuidValue(PLAYER_DUEL_ARBITER, pGameObj->GetObjectGuid());
}

/**
 * @brief Teleports a player target to its homebind as an unstuck action.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectStuck(SpellEffectEntry const* /*effect*/)
{
    Player* pTarget = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!pTarget)
    {
        return;
    }

    if (!sGameConfig.getConfig(CONFIG_BOOL_CAST_UNSTUCK))
    {
        return;
    }

    DEBUG_LOG("Spell Effect: Stuck");
    DETAIL_LOG("Player %s (guid %u) used auto-unstuck future at map %u (%f, %f, %f)", pTarget->GetName(), pTarget->GetGUIDLow(), m_caster->GetMapId(), m_caster->Where().X(), pTarget->Where().Y(), pTarget->Where().Z());

    if (pTarget->IsTaxiFlying())
    {
        return;
    }

    // homebind location is loaded always
    pTarget->TeleportToHomebind(unitTarget == m_caster ? TELE_TO_SPELL : 0);

    // Stuck spell trigger Hearthstone cooldown
    SpellEntry const* spellInfo = sSpellStore.LookupEntry(8690);
    if (!spellInfo)
    {
        return;
    }
    Spell spell(pTarget, spellInfo, true);
    spell.SendSpellCooldown();
}

/**
 * @brief Sends a summon request to a player target.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectSummonPlayer(SpellEffectEntry const* /*effect*/)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    // Evil Twin (ignore player summon, but hide this for summoner)
    if (unitTarget->Auras().GetDummyAura(23445))
    {
        return;
    }

    float x, y, z;
    ClosePointNear(*m_caster, x, y, z, unitTarget->Where().Extent());

    unitTargetPlayer->SetSummonPoint(m_caster->GetMapId(), x, y, z);

    if (ClientCallbacks const* client = unitTarget->GetClientCallbacks())
    {
        SummonRequestFact fact;
        fact.summoner = m_caster->GetObjectGuid();
        fact.zone = m_caster->GetTerrain()->GetZoneId(m_caster->Where().X(), m_caster->Where().Y(), m_caster->Where().Z());
        fact.autoDeclineMs = MAX_PLAYER_SUMMON_DELAY * IN_MILLISECONDS;
        ReportClientFact(client->summonRequest, fact);
    }
}

/**
 * @brief Builds the default script command used to activate a game object.
 *
 * @return ScriptInfo Preconfigured activation command data.
 */
static ScriptInfo generateActivateCommand()
{
    ScriptInfo si;
    si.command = SCRIPT_COMMAND_ACTIVATE_OBJECT;
    si.id = 0;
    si.buddyEntry = 0;
    si.searchRadiusOrGuid = 0;
    si.data_flags = 0x00;
    return si;
}

/**
 * @brief Activates or manipulates the targeted game object based on the effect misc value.
 *
 * @param effect The activation effect index.
 */
void Spell::EffectActivateObject(SpellEffectEntry const* effect)
{
    if (!gameObjTarget)
    {
        return;
    }

    uint32 misc_value = uint32(effect->EffectMiscValue_0);

    switch (misc_value)
    {
        case 1:                     // GO simple use
        case 2:                     // unk - 2 spells
        case 4:                     // unk - 1 spell
        case 5:                     // GO trap usage
        case 7:                     // unk - 2 spells
        case 8:                     // GO usage with TargetB = none or random
        case 10:                    // GO explosions
        case 11:                    // unk - 1 spell
        case 19:                    // unk - 1 spell
        case 20:                    // unk - 2 spells
        {
            static ScriptInfo activateCommand = generateActivateCommand();

            int32 delay_secs = effect->CalculateSimpleValue();
            gameObjTarget->GetMap()->ScriptCommandStart(activateCommand, delay_secs, m_caster, gameObjTarget);
            break;
        }
        case 3:                     // GO custom anim - found mostly in Lunar Fireworks spells
            gameObjTarget->SendGameObjectCustomAnim(gameObjTarget->GetObjectGuid());
            break;
        case 12:                    // GO state active alternative - found mostly in Simon Game spells
            gameObjTarget->UseDoorOrButton(0, true);
            break;
        case 13:                    // GO state ready - found only in Simon Game spells
            gameObjTarget->ResetDoorOrButton();
            break;
        case 15:                    // GO destroy
            gameObjTarget->SetLootState(GO_JUST_DEACTIVATED);
            break;
        case 16:                    // GO custom use - found mostly in Wind Stones spells, Simon Game spells and other GO target summoning spells
        {
            SpellEffectActivateObjectContext ctx(gameObjTarget, m_caster, m_spellInfo);
            if (SpellHandlerRegistry::Game().Dispatch<SpellEffectActivateObjectSite>(m_spellInfo->ID, ctx).IsReturn())
            {
                return;
            }
            break;
        }
        case 17:                    // GO unlock - found mostly in Simon Game spells
            gameObjTarget->RemoveFlag(GAMEOBJECT_FLAGS, GO_FLAG_NO_INTERACT);
            break;
        default:
            sLog.outError("Spell::EffectActivateObject called with unknown misc value. Spell Id %u", m_spellInfo->ID);
            break;
    }
}

void Spell::EffectApplyGlyph(SpellEffectEntry const* effect)
{
    Player* player = m_caster->ToPlayer();
    if (!player)
    {
        return;
    }

    // glyph sockets level requirement
    uint8 minLevel = 0;
    switch (m_glyphIndex)
    {
        case 0:
        case 1:
        case 6: minLevel = 25; break;
        case 2:
        case 3:
        case 7: minLevel = 50; break;
        case 4:
        case 5:
        case 8: minLevel = 75; break;
    }

    if (minLevel && m_caster->getLevel() < minLevel)
    {
        SendCastResult(SPELL_FAILED_GLYPH_SOCKET_LOCKED);
        return;
    }

    // apply new one
    if (uint32 glyph = effect->EffectMiscValue_0)
    {
        if (GlyphPropertiesEntry const* gp = sGlyphPropertiesStore.LookupEntry(glyph))
        {
            if (GlyphSlotEntry const* gs = sGlyphSlotStore.LookupEntry(player->GetGlyphSlot(m_glyphIndex)))
            {
                if (gp->GlyphSlotFlags != gs->Type)
                {
                    SendCastResult(SPELL_FAILED_INVALID_GLYPH);
                    return;                                 // glyph slot mismatch
                }
            }

            // remove old glyph
            player->ApplyGlyph(m_glyphIndex, false);
            player->SetGlyph(m_glyphIndex, glyph);
            player->ApplyGlyph(m_glyphIndex, true);
            player->SendTalentsInfoData(false);
        }
    }

}

/**
 * @brief Reads the primary talent tree and the glyph slots of a player's active specialization.
 *
 * @param unit The unit read; any unit but a player reads all 0.
 * @return The specialization's primary tree and glyphs.
 */
Spells::SpecializationView Spells::ActiveSpecialization(Unit const& unit)
{
    SpecializationView view;
    Player const* player = unit.ToPlayer();
    if (!player)
    {
        return view;
    }
    uint8 const spec = player->GetTalentMgr().ActiveSpec();
    view.primaryTree = player->GetTalentMgr().PrimaryTree(spec);
    for (uint8 slot = 0; slot < MAX_GLYPH_SLOT_INDEX; ++slot)
    {
        view.glyphs[slot] = player->GetGlyphMgr().GetGlyph(spec, slot);
    }
    return view;
}

/**
 * @brief Reads the combo points a player holds.
 *
 * @param unit The unit read; any unit but a player reads 0.
 * @return The combo points.
 */
uint32 Spells::ComboPointsOf(Unit const& unit)
{
    Player const* player = unit.ToPlayer();
    return player ? player->GetComboPoints() : 0;
}

/**
 * @brief Reads whether a player's combo points stand on a target.
 *
 * @param unit The unit read; any unit but a player answers false.
 * @param target The unit asked about.
 * @return True when the player holds points and they stand on the target.
 */
bool Spells::ComboPointsOn(Unit const& unit, Unit const& target)
{
    Player const* player = unit.ToPlayer();
    return player && player->GetComboPoints() && player->GetComboTargetGuid() == target.GetObjectGuid();
}

/**
 * @brief Finds the unit a player's combo points stand on.
 *
 * @param unit The unit read; any unit but a player answers NULL.
 * @return The unit, or NULL when there is none.
 */
Unit* Spells::ComboTargetOf(Unit const& unit)
{
    Player const* player = unit.ToPlayer();
    return player ? ObjectLookup::GetUnit(unit, player->GetComboTargetGuid()) : NULL;
}

/**
 * @brief Gives a player combo points on a target.
 *
 * @param unit The unit given them; nothing happens for any unit but a player.
 * @param target The unit the points stand on.
 * @param count The points added.
 */
void Spells::GiveComboPoints(Unit& unit, Unit& target, int8 count)
{
    if (Player* player = unit.ToPlayer())
    {
        player->AddComboPoints(&target, count);
    }
}

/**
 * @brief Applies a temporary enchantment to the main-hand item of the player target.
 *
 * @param effect The enchant effect index.
 */
void Spell::EffectEnchantHeldItem(SpellEffectEntry const* effect)
{
    // this is only item spell effect applied to main-hand weapon of target player (players in area)
    Player* item_owner = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!item_owner)
    {
        return;
    }

    Item* item = item_owner->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);

    if (!item)
    {
        return;
    }

    // must be equipped
    if (!item ->IsEquipped())
    {
        return;
    }

    if (effect->EffectMiscValue_0)
    {
        uint32 enchant_id = effect->EffectMiscValue_0;
        int32 duration = m_duration;                        // Try duration index first...
        if (!duration)
        {
            duration = m_currentBasePoints[SpellEffectIndex(effect->EffectIndex)];        // Base points after...
        }
        if (!duration)
            duration = 10;                                  // 10 seconds for enchants which don't have listed duration

        SpellItemEnchantmentEntry const* pEnchant = sSpellItemEnchantmentStore.LookupEntry(enchant_id);
        if (!pEnchant)
        {
            return;
        }

        // Always go to temp enchantment slot
        EnchantmentSlot slot = TEMP_ENCHANTMENT_SLOT;

        // Enchantment will not be applied if a different one already exists
        if (item->GetEnchantmentId(slot) && item->GetEnchantmentId(slot) != enchant_id)
        {
            return;
        }

        // Apply the temporary enchantment
        item->SetEnchantment(slot, enchant_id, duration * IN_MILLISECONDS, 0, m_caster->GetObjectGuid());
        item_owner->ApplyEnchantment(item, slot, true);
    }
}

/**
 * @brief Starts disenchanting loot generation for the target item.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectDisEnchant(SpellEffectEntry const* /*effect*/)
{
    Player* const casterPlayer = m_caster->ToPlayer();

    Player* p_caster = m_caster->ToPlayer();
    if (!p_caster)
    {
        return;
    }

    if (!itemTarget || !itemTarget->GetProto()->DisenchantID)
    {
        return;
    }

    p_caster->UpdateCraftSkill(m_spellInfo->ID);

    casterPlayer->SendLoot(itemTarget->GetObjectGuid(), LOOT_DISENCHANTING);

    // item will be removed at disenchanting end
}

/**
 * @brief Increases the drunk state of a player target.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectInebriate(SpellEffectEntry const* /*effect*/)
{
    Player* player = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!player)
    {
        return;
    }

    uint8 drunkValue = player->GetDrunkValue() + (uint8)damage;
    if (drunkValue > 100)
    {
        drunkValue = 100;
        if (roll_chance_i(25))
        {
            player->CastSpell(player, 67468, false);    // Drunken Vomit
        }
    }
    player->SetDrunkValue(drunkValue, m_CastItem ? m_CastItem->GetEntry() : 0);
}

/**
 * @brief Feeds the caster's pet and triggers the associated benefit spell.
 *
 * @param effect The effect index containing the triggered spell id.
 */
void Spell::EffectFeedPet(SpellEffectEntry const* effect)
{
    Player* _player = m_caster->ToPlayer();
    if (!_player)
    {
        return;
    }

    Item* foodItem = m_targets.getItemTarget();
    if (!foodItem)
    {
        return;
    }

    Pet* pet = _player->GetPet();
    if (!pet)
    {
        return;
    }

    if (!pet->IsAlive())
    {
        return;
    }

    if (!pet->EatsFoodOfLevel(foodItem->GetProto()->ItemLevel))
    {
        return;
    }

    uint32 count = 1;
    _player->DestroyItemCount(foodItem, count, true);
    // Clear item target to prevent dangling pointer if another effect targets the same item
    m_targets.setItemTarget(NULL);

    m_caster->CastSpell(pet, effect->EffectTriggerSpell, true);
}

/**
 * @brief Dismisses the caster's living pet.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectDismissPet(SpellEffectEntry const* /*effect*/)
{
    if (m_caster->GetTypeId() != TYPEID_PLAYER)
    {
        return;
    }

    Pet* pet = m_caster->GetPet();

    // not let dismiss dead pet
    if (!pet || !pet->IsAlive())
    {
        return;
    }

    pet->Unsummon(PET_SAVE_NOT_IN_SLOT, m_caster);
}

/**
 * @brief Drops a raid world marker at the targeted point.
 *
 * The client places these by casting one spell per colour at a destination; the
 * slot the marker occupies is the effect's base points. Every member is told
 * which slots are filled so the dropdown can tick them.
 *
 * @param effect The raid marker effect index.
 */
void Spell::EffectSummonRaidMarker(SpellEffectEntry const* effect)
{
    Player* player = m_caster->ToPlayer();
    if (!player)
    {
        return;
    }

    Group* group = player->GetGroup();
    if (!group)
    {
        return;
    }

    if (!(m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION))
    {
        return;
    }

    // re-placing the same colour moves it, so drop the previous one first
    player->Casting().RemoveDynObject(m_spellInfo->ID);

    float x, y, z;
    m_targets.getDestination(x, y, z);

    int32 duration = GetSpellDuration(m_spellInfo);
    float radius = GetSpellRadius(sSpellRadiusStore.LookupEntry(effect->GetRadiusIndex()));

    DynamicObject* dynObj = new DynamicObject;
    if (!dynObj->Create(player->GetMap()->GenerateLocalLowGuid(HIGHGUID_DYNAMICOBJECT), player,
                        m_spellInfo->ID, SpellEffectIndex(effect->EffectIndex),
                        x, y, z, duration, radius, DYNAMIC_OBJECT_RAID_MARKER))
    {
        delete dynObj;
        return;
    }

    player->Casting().AddDynObject(dynObj);
    player->GetMap()->Add(dynObj);

    group->SetRaidMarker(uint8(effect->EffectBasePoints), player->GetObjectGuid(), m_spellInfo->ID,
                         x, y, z, player->GetMapId());
    group->SendRaidMarkerUpdate();
}

/**
 * @brief Summons a persistent object into one of the caster's object slots.
 *
 * @param effect The summon object effect index.
 */
void Spell::EffectSummonObject(SpellEffectEntry const* effect)
{
    uint32 go_id = effect->EffectMiscValue_0;
    uint8 slot = effect->EffectMiscValue_1;
    if (slot >= MAX_OBJECT_SLOT)
    {
        return;
    }

    if (ObjectGuid guid = m_caster->Casting().GetObjectSlotGuid(slot))
    {
        if (GameObject* obj = m_caster ? m_caster->GetMap()->GetGameObject(guid) : NULL)
        {
            obj->SetLootState(GO_JUST_DEACTIVATED);
        }
        m_caster->Casting().SetObjectSlotGuid(slot, ObjectGuid());
    }

    GameObject* pGameObj = new GameObject;

    float x, y, z;
    // If dest location if present
    if (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION)
    {
        m_targets.getDestination(x, y, z);
    }
    // Summon in random point all other units if location present
    else
    {
        ClosePointNear(*m_caster, x, y, z, DEFAULT_WORLD_OBJECT_SIZE);
    }

    Map* map = m_caster->GetMap();
    if (!pGameObj->Create(map->GenerateLocalLowGuid(HIGHGUID_GAMEOBJECT), go_id, map,
                          m_caster->GetPhaseMask(), x, y, z, m_caster->Where().Facing()))
    {
        delete pGameObj;
        return;
    }

    pGameObj->SetUInt32Value(GAMEOBJECT_LEVEL, m_caster->getLevel());
    pGameObj->SetRespawnTime(m_duration > 0 ? m_duration / IN_MILLISECONDS : 0);
    pGameObj->SetSpellId(m_spellInfo->ID);
    m_caster->Casting().AddGameObject(pGameObj);

    map->Add(pGameObj);

    m_caster->Casting().SetObjectSlotGuid(slot, pGameObj->GetObjectGuid());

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

/**
 * @brief Sends a resurrection request with percentage-based health and mana restoration.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectResurrect(SpellEffectEntry const* effect)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    if (unitTarget->IsAlive() || !unitTarget->IsInWorld())
    {
        return;
    }

    SpellEffectResurrectContext ctx(m_caster, m_CastItem, m_spellInfo);
    if (SpellHandlerRegistry::Game().Dispatch<SpellEffectResurrectSite>(m_spellInfo->ID, ctx).IsReturn())
    {
        return;
    }

    Player* pTarget = (unitTargetPlayer);

    if (pTarget->isRessurectRequested())      // already have one active request
    {
        return;
    }

    uint32 health = pTarget->GetMaxHealth() * damage / 100;
    // the mana comes from the effect's own value: the modifiers of a resurrection (Glyph of Soulstone, Glyph of
    // Rebirth) raise the health alone
    int32 const manaPct = m_spellInfo->CalculateSimpleValue(SpellEffectIndex(effect->EffectIndex));
    uint32 mana   = pTarget->GetMaxPower(POWER_MANA) * manaPct / 100;

    pTarget->setResurrectRequestData(m_caster->GetObjectGuid(), m_caster->GetMapId(), m_caster->Where().X(), m_caster->Where().Y(), m_caster->Where().Z(), health, mana);
    pTarget->m_resurrectIsBattle = m_spellInfo->HasAttribute(SPELL_ATTR_EX3_UNK4);
    SendResurrectRequest(pTarget);
}

/**
 * @brief Adds queued extra attacks to the target unit.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectAddExtraAttacks(SpellEffectEntry const* /*effect*/)
{
    if (!unitTarget || !unitTarget->IsAlive())
    {
        return;
    }

    if (unitTarget->Combat().m_extraAttacks)
    {
        return;
    }

    unitTarget->Combat().m_extraAttacks = damage;
}

/**
 * @brief Grants the ability to parry to a player target.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectParry(SpellEffectEntry const* /*effect*/)
{
    Player* const targetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;

    if (targetPlayer)
    {
        targetPlayer->SetCanParry(true);
    }
}

/**
 * @brief Grants the ability to block to a player target.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectBlock(SpellEffectEntry const* /*effect*/)
{
    Player* const targetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;

    if (targetPlayer)
    {
        targetPlayer->SetCanBlock(true);
    }
}

/**
 * @brief Teleports the target forward while avoiding steep terrain, water edges, and obstacles.
 *
 * @param effect The effect index providing the leap distance.
 */
void Spell::EffectLeapForward(SpellEffectEntry const* effect)
{
    float dist = GetSpellRadius(sSpellRadiusStore.LookupEntry(effect->GetRadiusIndex()));
    const float IN_OR_UNDER_LIQUID_RANGE = 0.8f;                // range to make player under liquid or on liquid surface from liquid level

    Geometry::Vector3 prevPos, nextPos;
    float orientation = unitTarget->Where().Facing();

    prevPos.x = unitTarget->Where().X();
    prevPos.y = unitTarget->Where().Y();
    prevPos.z = unitTarget->Where().Z();

    float groundZ = prevPos.z;

    // falling case
    if (!unitTarget->GetMap()->GetHeightInRange(unitTarget->GetPhaseMask(), prevPos.x, prevPos.y, groundZ, 3.0f) && unitTarget->ClientStatus().HasMovementFlag(MOVEFLAG_FALLING))
    {
        nextPos.x = prevPos.x + dist * cos(orientation);
        nextPos.y = prevPos.y + dist * sin(orientation);
        nextPos.z = prevPos.z - 2.0f; // little hack to avoid the impression to go up when teleporting instead of continue to fall. This value may need some tweak

        //
        GridMapLiquidData liquidData;
        if (unitTarget->GetMap()->GetTerrain()->IsInWater(nextPos.x, nextPos.y, nextPos.z, &liquidData))
        {
            if (fabs(nextPos.z - liquidData.level) < 10.0f)
            {
                nextPos.z = liquidData.level - IN_OR_UNDER_LIQUID_RANGE;
            }
        }
        else
        {
            // fix z to ground if near of it
            unitTarget->GetMap()->GetHeightInRange(unitTarget->GetPhaseMask(), nextPos.x, nextPos.y, nextPos.z, 10.0f);
        }

        // check any obstacle and fix coords
        unitTarget->GetMap()->GetHitPosition(prevPos.x, prevPos.y, prevPos.z + 0.5f, nextPos.x, nextPos.y, nextPos.z, unitTarget->GetPhaseMask(), -0.5f);

        // teleport
        unitTarget->NearTeleportTo(nextPos.x, nextPos.y, nextPos.z, orientation, unitTarget == m_caster);

        //sLog.outString("Falling BLINK!");
        return;
    }

    // fix origin position if player was jumping and near of the ground but not in ground
    if (fabs(prevPos.z - groundZ) > 0.5f)
    {
        prevPos.z = groundZ;
    }

    //check if in liquid
    bool isPrevInLiquid = unitTarget->GetMap()->GetTerrain()->IsInWater(prevPos.x, prevPos.y, prevPos.z);

    const float step = 2.0f;                                    // step length before next check slope/edge/water
    const float maxSlope = 50.0f;                               // 50(degree) max seem best value for walkable slope
    const float MAX_SLOPE_IN_RADIAN = maxSlope / 180.0f * M_PI_F;
    float nextZPointEstimation = 1.0f;
    float destx = prevPos.x + dist * cos(orientation);
    float desty = prevPos.y + dist * sin(orientation);
    const uint32 numChecks = ceil(fabs(dist / step));
    const float DELTA_X = (destx - prevPos.x) / numChecks;
    const float DELTA_Y = (desty - prevPos.y) / numChecks;

    for (uint32 i = 1; i < numChecks + 1; ++i)
    {
        // compute next point average position
        nextPos.x = prevPos.x + DELTA_X;
        nextPos.y = prevPos.y + DELTA_Y;
        nextPos.z = prevPos.z + nextZPointEstimation;

        bool isInLiquid = false;
        bool isInLiquidTested = false;
        bool isOnGround = false;
        GridMapLiquidData liquidData;

        // try fix height for next position
        if (!unitTarget->GetMap()->GetHeightInRange(unitTarget->GetPhaseMask(), nextPos.x, nextPos.y, nextPos.z))
        {
            // we cant so test if we are on water
            if (!unitTarget->GetMap()->GetTerrain()->IsInWater(nextPos.x, nextPos.y, nextPos.z, &liquidData))
            {
                // not in water and cannot get correct height, maybe flying?
                //sLog.outString("Can't get height of point %u, point value %s", i, nextPos.toString().c_str());
                nextPos = prevPos;
                break;
            }
            else
            {
                isInLiquid = true;
                isInLiquidTested = true;
            }
        }
        else
        {
            isOnGround = true;                                  // player is on ground
        }

        if (isInLiquid || (!isInLiquidTested && unitTarget->GetMap()->GetTerrain()->IsInWater(nextPos.x, nextPos.y, nextPos.z, &liquidData)))
        {
            if (!isPrevInLiquid && fabs(liquidData.level - prevPos.z) > 2.0f)
            {
                // on edge of water with difference a bit to high to continue
                //sLog.outString("Ground vs liquid edge detected!");
                nextPos = prevPos;
                break;
            }

            if ((liquidData.level - IN_OR_UNDER_LIQUID_RANGE) > nextPos.z)
            {
                nextPos.z = prevPos.z;                                      // we are under water so next z equal prev z
            }
            else
            {
                nextPos.z = liquidData.level - IN_OR_UNDER_LIQUID_RANGE;    // we are on water surface, so next z equal liquid level
            }

            isInLiquid = true;

            float ground = nextPos.z;
            if (unitTarget->GetMap()->GetHeightInRange(unitTarget->GetPhaseMask(), nextPos.x, nextPos.y, ground))
            {
                if (nextPos.z < ground)
                {
                    nextPos.z = ground;
                    isOnGround = true;                          // player is on ground of the water
                }
            }
        }

        //unitTarget->SummonCreature(VISUAL_WAYPOINT, nextPos.x, nextPos.y, nextPos.z, 0, TEMPSPAWN_TIMED_DESPAWN, 15000);
        float hitZ = nextPos.z + 1.5f;
        if (unitTarget->GetMap()->GetHitPosition(prevPos.x, prevPos.y, prevPos.z + 1.5f, nextPos.x, nextPos.y, hitZ, unitTarget->GetPhaseMask(), -1.0f))
        {
            //sLog.outString("Blink collision detected!");
            nextPos = prevPos;
            break;
        }

        if (isOnGround)
        {
            // project vector to get only positive value
            float ac = fabs(prevPos.z - nextPos.z);

            // compute slope (in radian)
            float slope = atan(ac / step);

            // check slope value
            if (slope > MAX_SLOPE_IN_RADIAN)
            {
                //sLog.outString("bad slope detected! %4.2f max %4.2f, ac(%4.2f)", slope * 180 / M_PI_F, maxSlope, ac);
                nextPos = prevPos;
                break;
            }
            //sLog.outString("slope is ok! %4.2f max %4.2f, ac(%4.2f)", slope * 180 / M_PI_F, maxSlope, ac);
        }

        //sLog.outString("point %u is ok, coords %s", i, nextPos.toString().c_str());
        nextZPointEstimation = (nextPos.z - prevPos.z) / 2.0f;
        isPrevInLiquid = isInLiquid;
        prevPos = nextPos;
    }

    unitTarget->NearTeleportTo(nextPos.x, nextPos.y, nextPos.z, orientation, unitTarget == m_caster);
}

void Spell::EffectLeapBack(SpellEffectEntry const* effect)
{
    if (unitTarget->IsTaxiFlying())
    {
        return;
    }

    m_caster->KnockBackFrom(unitTarget, float(effect->EffectMiscValue_0) / 10, float(damage) / 10);
}

/**
 * @brief Modifies player reputation for the faction referenced by the effect.
 *
 * @param effect The effect index containing faction and reputation values.
 */
void Spell::EffectReputation(SpellEffectEntry const* effect)
{
    Player* _player = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!_player)
    {
        return;
    }

    int32  rep_change = m_currentBasePoints[effect->EffectIndex];
    uint32 faction_id = effect->EffectMiscValue_0;

    FactionEntry const* factionEntry = sFactionStore.LookupEntry(faction_id);

    if (!factionEntry)
    {
        return;
    }

    rep_change = _player->CalculateReputationGain(REPUTATION_SOURCE_SPELL, rep_change, faction_id);

    _player->ModifyReputation(factionEntry, rep_change);
}

/**
 * @brief Marks the referenced quest objective as completed for the player target.
 *
 * @param effect The effect index containing the quest id.
 */
void Spell::EffectQuestComplete(SpellEffectEntry const* effect)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    // A few spells has additional value from basepoints, check condition here.
    SpellEffectQuestCompleteContext ctx(unitTarget, effect);
    if (SpellHandlerRegistry::Game().Dispatch<SpellEffectQuestCompleteSite>(m_spellInfo->ID, ctx).IsReturn())
    {
        return;
    }

    uint32 quest_id = effect->EffectMiscValue_0;
    unitTargetPlayer->AreaExploredOrEventHappens(quest_id);
}

/**
 * @brief Resurrects the target player with flat or percentage-based health and mana.
 *
 * @param effect The effect index containing resurrection resource data.
 */
void Spell::EffectSelfResurrect(SpellEffectEntry const* effect)
{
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

    uint32 health = 0;
    uint32 mana = 0;

    // flat case
    if (damage < 0)
    {
        health = uint32(-damage);
        mana = effect->EffectMiscValue_0;
    }
    // percent case
    else
    {
        health = uint32(damage / 100.0f * unitTarget->GetMaxHealth());
        if (unitTarget->GetMaxPower(POWER_MANA) > 0)
        {
            // the mana is the effect's misc value where it holds one (Use Soulstone's 30), which no modifier of the
            // health (Glyph of Soulstone) raises
            int32 const manaPct = effect->EffectMiscValue_0 > 0 ? effect->EffectMiscValue_0 : damage;
            mana = uint32(manaPct / 100.0f * unitTarget->GetMaxPower(POWER_MANA));
        }
    }

    Player* plr = (unitTargetPlayer);
    plr->ResurrectPlayer(0.0f);

    plr->SetHealth(health);
    plr->SetPower(POWER_MANA, mana);
    plr->SetPower(POWER_RAGE, 0);
    plr->SetPower(POWER_ENERGY, plr->GetMaxPower(POWER_ENERGY));

    plr->SpawnCorpseBones();
}

/**
 * @brief Opens skinning loot for a creature and updates the player's gathering skill.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectSkinning(SpellEffectEntry const* /*effect*/)
{
    Creature* creature = unitTarget->ToCreature();
    if (!creature)
    {
        return;
    }
    Player* casterPlayer = m_caster ? m_caster->ToPlayer() : NULL;
    if (!casterPlayer)
    {
        return;
    }

    int32 targetLevel = creature->getLevel();

    uint32 skill = creature->GetCreatureInfo()->GetRequiredLootSkill();

    casterPlayer->SendLoot(creature->GetObjectGuid(), LOOT_SKINNING);
    creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE);

    int32 reqValue = skill == SKILL_SKINNING ? int32(Spells::SkinningSkillNeeded(targetLevel, creature->GetEntry()))
                     : targetLevel < 10 ? 0 : targetLevel < 20 ? (targetLevel - 10) * 10 : targetLevel * 5;

    int32 skillValue = casterPlayer->GetPureSkillValue(skill);

    // Double chances for elites
    casterPlayer->UpdateGatherSkill(skill, skillValue, reqValue, creature->IsElite() ? 2 : 1);
}

/**
 * @brief Moves the caster into melee contact with the target and starts attacking if appropriate.
 *
 * @param effect Unused effect index.
 */
void Spell::EffectCharge(SpellEffectEntry const* /*effect*/)
{
    if (!unitTarget)
    {
        return;
    }

    // The charge is a kernel point that tracks its target (P5-B family 1 section 6): the goal
    // is the target's contact point, re-laid as the target moves. The creature target is no
    // longer stopped -- it was stopped only to hold the old fixed destination true -- so it
    // keeps running and the charge re-targets it, as retail does.
    // The speed: the spell tables' for a charge they name (Spells::ChargeSpeed), else 24.
    const float tableSpeed = Spells::ChargeSpeed(m_spellInfo->ID);
    m_caster->GetMotionMaster()->MoveCharge(unitTarget, tableSpeed > 0.0f ? tableSpeed : 24.0f);

    // not all charge effects used in negative spells
    if (unitTarget != m_caster && !IsPositiveSpell(m_spellInfo->ID))
    {
        m_caster->Combat().Attack(unitTarget, true);
    }
}

void Spell::EffectCharge2(SpellEffectEntry const* /*effect*/)
{
    if (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION)
    {
        // The swoop: a fixed goal and no target to track (and none to dereference -- the
        // destination branch read unitTarget's type before anything checked it).
        float x, y, z;
        m_targets.getDestination(x, y, z);
        m_caster->GetMotionMaster()->MoveCharge(x, y, z, 24.0f);
    }
    else if (unitTarget && unitTarget != m_caster)
    {
        m_caster->GetMotionMaster()->MoveCharge(unitTarget, 24.0f);
    }
    else
    {
        return;
    }

    // not all charge effects used in negative spells
    if (unitTarget && unitTarget != m_caster && !IsPositiveSpell(m_spellInfo->ID))
    {
        m_caster->Combat().Attack(unitTarget, true);
    }
}

/**
 * @brief Applies a knockback to a player target.
 *
 * @param effect The effect index containing horizontal speed data.
 */
void Spell::EffectKnockBack(SpellEffectEntry const* effect)
{
    if (!unitTarget)
    {
        return;
    }

    unitTarget->KnockBackFrom(m_caster, float(effect->EffectMiscValue_0) / 10, float(damage) / 10);
}

/**
 * @brief Starts the taxi path referenced by the spell effect for a player target.
 *
 * @param effect The effect index containing the taxi path id.
 */
void Spell::EffectSendTaxi(SpellEffectEntry const* effect)
{
    Player* unitTargetPlayer = unitTarget ? unitTarget->ToPlayer() : NULL;
    if (!unitTargetPlayer)
    {
        return;
    }

    unitTargetPlayer->ActivateTaxiPathTo(effect->EffectMiscValue_0, m_spellInfo->ID);
}

/**
 * @brief Pulls a player target toward the caster using reverse knockback.
 *
 * @param effect The effect index containing vertical speed data.
 */
void Spell::EffectPlayerPull(SpellEffectEntry const* /*effect*/)
{
    if (!unitTarget)
    {
        return;
    }

    float x, y, z;
    x = m_caster->Where().X();
    y = m_caster->Where().Y();
    z = m_caster->Where().Z();

    // move back a bit
    x = x - (0.6 * cos(m_caster->Where().Facing() + M_PI_F));
    y = y - (0.6 * sin(m_caster->Where().Facing() + M_PI_F));

    // Try to normalize Z coord because GetContactPoint do nothing with Z axis
    ClampToAllowedZ(*unitTarget, x, y, z);

    float speed = m_spellInfo->Speed ? m_spellInfo->Speed : 27.0f;

    // The same chord-bow correction as Spell::EffectJump, without its height pair:
    // SPELL_EFFECT_PLAYER_PULL's EffectMiscValue is a horizontal speed, not a height, so this
    // one has no floor and no ceiling of its own and takes the plain gravity arc g*T^2/8. The
    // fixed 2.5 f it used to pass had the same defect as the leap's -- a pull down a slope was
    // rendered as a straight descent.
    const float deltaZ = z - unitTarget->Where().Z();
    const float length = unitTarget->Where().CentreDistanceTo(Geometry::Vector3(x, y, z));
    const float amplitude = Movement::JumpArc::AmplitudeForLeg(0.5f, 1000.0f, length, speed,
                                                               deltaZ, float(Movement::gravity));

    unitTarget->GetMotionMaster()->MoveJump(x, y, z, speed, amplitude);
}
