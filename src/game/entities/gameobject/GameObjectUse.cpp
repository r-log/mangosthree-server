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
#include "Utilities/Errors.h"
#include <sstream>
#include "Utilities/MathDefines.h"
#include "GameObject.h"
#include "Geometry/Quat.h"
#include "data/world/QuestDef.h"
#include "data/world/ObjectMgr.h"
#include "data/world/PoolManager.h"
#include "spells/pipeline/Spell.h"
#include "spells/data/SpellMgr.h"
#include "entities/object/UpdateMask.h"
#include "entities/object/WorldObjectNotices.h"
#include "data/hooks/GameConfig.h"
#include "Database/DatabaseEnv.h"
#include "economy/LootMgr.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "pvp/battleground/BattleGround.h"
#include "pvp/outdoor/OutdoorPvP.h"
#include "Utilities/Util.h"
#include "data/hooks/DbScriptHooks.h"
#include "data/hooks/ScriptHooks.h"
#include <map>
#include <memory>
#include <utility>
#include "entities/player/PlayerRegistry.h"
#include "social/groups/Group.h"
#include "maps/GridMap.h"
#include "entities/player/quests/QuestStatusMgr.h"
#include "entities/player/ClientCallbacks.h"
#include "entities/player/world/PlayerTransfer.h"
#include "entities/unit/UnitCasting.h"

/**
 * @file GameObjectUse.cpp
 * @brief GameObject::Use, the use interaction for every game object type (doors, chests, traps, rituals, meeting
 * stones, fishing, capture flags and more).
 */

/**
 * @brief Handles use interaction for this game object.
 *
 * @param user The unit using the object.
 */
void GameObject::Use(Unit* user)
{
    // user must be provided
    MANGOS_ASSERT(user || PrintEntryError("GameObject::Use (without user)"));

    // by default spell caster is user
    Unit* spellCaster = user;
    uint32 spellId = 0;
    bool triggered = false;

    // test only for exist cooldown data (cooldown timer used for door/buttons reset that not have use cooldown)
    if (uint32 cooldown = GetGOInfo()->GetCooldown())
    {
        if (m_cooldownTime > WorldClock::NowUnix())
        {
            return;
        }

        m_cooldownTime = WorldClock::NowUnix() + cooldown;
    }

    Player* userPlayer = user->ToPlayer();
    bool scriptReturnValue = userPlayer && sScriptHooks.OnGameObjectUse(userPlayer, this);
    if (!scriptReturnValue)
    {
        GetMap()->ScriptsStart(DBS_ON_GOT_USE, GetEntry(), spellCaster, this);
    }

    switch (GetGoType())
    {
        case GAMEOBJECT_TYPE_DOOR:                          // 0
        {
            // doors never really despawn, only reset to default state/flags
            UseDoorOrButton();

            // activate script
            if (!scriptReturnValue)
            {
                GetMap()->ScriptsStart(DBS_ON_GO_USE, GetGUIDLow(), spellCaster, this);
            }
            return;
        }
        case GAMEOBJECT_TYPE_BUTTON:                        // 1
        {
            // buttons never really despawn, only reset to default state/flags
            UseDoorOrButton();

            TriggerLinkedGameObject(user);

            // activate script
            if (!scriptReturnValue)
            {
                GetMap()->ScriptsStart(DBS_ON_GO_USE, GetGUIDLow(), spellCaster, this);
            }

            return;
        }
        case GAMEOBJECT_TYPE_QUESTGIVER:                    // 2
        {
            Player* player = user->ToPlayer();
            if (!player)
            {
                return;
            }

            if (!sScriptHooks.OnGossipHello(player, this))
            {
                player->PrepareGossipMenu(this, GetGOInfo()->questgiver.gossipID);
                player->SendPreparedGossip(this);
            }

            return;
        }
        case GAMEOBJECT_TYPE_CHEST:                         // 3
        {
            if (user->GetTypeId() != TYPEID_PLAYER)
            {
                return;
            }

            TriggerLinkedGameObject(user);

            // TODO: possible must be moved to loot release (in different from linked triggering)
            if (GetGOInfo()->chest.eventId)
            {
                DEBUG_LOG("Chest ScriptStart id %u for %s (opened by %s)", GetGOInfo()->chest.eventId, GetGuidStr().c_str(), user->GetGuidStr().c_str());
                StartEvents_Event(GetMap(), GetGOInfo()->chest.eventId, user, this);
            }

            return;
        }
        case GAMEOBJECT_TYPE_GENERIC:                       // 5
        {
            if (scriptReturnValue)
            {
                return;
            }

            // No known way to exclude some - only different approach is to select despawnable GOs by Entry
            SetLootState(GO_JUST_DEACTIVATED);
            return;
        }
        case GAMEOBJECT_TYPE_TRAP:                          // 6
        {
            if (scriptReturnValue)
            {
                return;
            }

            Unit* owner = GetOwner();
            // what a fire gives reaches the friends around the one it warms, not those around whoever lit it
            Unit* caster = owner && !IsTrapForFriends() ? owner : user;

            GameObjectInfo const* goInfo = GetGOInfo();
            float radius = float(goInfo->trap.radius);
            bool IsBattleGroundTrap = !radius && goInfo->trap.cooldown == 3 && m_respawnTime == 0;

            // FIXME: when GO casting will be implemented trap must cast spell to target
            if ((spellId = goInfo->trap.spellId))
            {
                caster->CastSpell(user, spellId, true, NULL, NULL, GetObjectGuid());
            }
            // use template cooldown if provided
            m_cooldownTime = WorldClock::NowUnix() + (goInfo->trap.cooldown ? goInfo->trap.cooldown : uint32(4));

            // count charges
            if (goInfo->trap.charges > 0)
            {
                AddUse();
            }

            if (IsBattleGroundTrap && userPlayer)
            {
                // BattleGround gameobjects case
                if (BattleGround* bg = userPlayer->GetBattleGround())
                {
                    bg->HandleTriggerBuff(GetObjectGuid());
                }
            }

            // TODO: all traps can be activated, also those without spell.
            // Some may have have animation and/or are expected to despawn.

            // TODO: Improve this when more information is available, currently these traps are known that must send the anim (Onyxia/ Heigan Fissures/ Trap in DireMaul)
            if (GetDisplayId() == 4392 || GetDisplayId() == 4472 || GetDisplayId() == 4491 || GetDisplayId() == 6785 || GetDisplayId() == 3073 || GetDisplayId() == 7998)
            {
                SendGameObjectCustomAnim(GetObjectGuid());
            }

            if (!scriptReturnValue && user->GetTypeId() == TYPEID_UNIT)
            {
                sScriptHooks.OnGameObjectUse(user, this);
            }

            // TODO: Despawning of traps? (Also related to code in ::Update)
            return;
        }
        case GAMEOBJECT_TYPE_CHAIR:                         // 7 Sitting: Wooden bench, chairs
        {
            GameObjectInfo const* info = GetGOInfo();
            if (!info)
            {
                return;
            }

            Player* player = user->ToPlayer();
            if (!player)
            {
                return;
            }

            // a chair may have n slots. we have to calculate their positions and teleport the player to the nearest one

            // check if the db is sane
            if (info->chair.slots > 0)
            {
                float lowestDist = DEFAULT_VISIBILITY_DISTANCE;

                float x_lowest = Where().X();
                float y_lowest = Where().Y();

                // the object orientation + 1/2 pi
                // every slot will be on that straight line
                float orthogonalOrientation = Where().Facing() + M_PI_F * 0.5f;
                // find nearest slot
                for (uint32 i = 0; i < info->chair.slots; ++i)
                {
                    // the distance between this slot and the center of the go - imagine a 1D space
                    float relativeDistance = (info->size * i) - (info->size * (info->chair.slots - 1) / 2.0f);

                    float x_i = Where().X() + relativeDistance * cos(orthogonalOrientation);
                    float y_i = Where().Y() + relativeDistance * sin(orthogonalOrientation);

                    // calculate the distance between the player and this slot
                    float thisDistance = player->Where().DistanceTo(Geometry::Vector2(x_i, y_i));

                    /* debug code. It will spawn a npc on each slot to visualize them.
                    Creature* helper = player->SummonCreature(14496, x_i, y_i, Where().Z(), Where().Facing(), TEMPSPAWN_TIMED_OR_DEAD_DESPAWN, 10000);
                    std::ostringstream output;
                    output << i << ": thisDist: " << thisDistance;
                    helper->MonsterSay(output.str().c_str(), LANG_UNIVERSAL);
                    */

                    if (thisDistance <= lowestDist)
                    {
                        lowestDist = thisDistance;
                        x_lowest = x_i;
                        y_lowest = y_i;
                    }
                }
                player->TeleportTo(GetMapId(), x_lowest, y_lowest, Where().Z(), Where().Facing(), TELE_TO_NOT_LEAVE_TRANSPORT | TELE_TO_NOT_LEAVE_COMBAT | TELE_TO_NOT_UNSUMMON_PET);
            }
            else
            {
                // fallback, will always work
                player->TeleportTo(GetMapId(), Where().X(), Where().Y(), Where().Z(), Where().Facing(), TELE_TO_NOT_LEAVE_TRANSPORT | TELE_TO_NOT_LEAVE_COMBAT | TELE_TO_NOT_UNSUMMON_PET);
            }
            player->SetStandState(UNIT_STAND_STATE_SIT_LOW_CHAIR + info->chair.height);
            return;
        }
        case GAMEOBJECT_TYPE_SPELL_FOCUS:                   // 8
        {
            TriggerLinkedGameObject(user);

            // some may be activated in addition? Conditions for this? (ex: entry 181616)
            return;
        }
        case GAMEOBJECT_TYPE_GOOBER:                        // 10
        {
            // Handle OutdoorPvP use cases
            // Note: this may be also handled by DB spell scripts in the future, when the world state manager is implemented
            if (Player* player = user->ToPlayer())
            {
                if (OutdoorPvP* outdoorPvP = sOutdoorPvPMgr.GetScript(player->GetCachedZoneId()))
                {
                    outdoorPvP->HandleGameObjectUse(player, this);
                }
            }

            GameObjectInfo const* info = GetGOInfo();

            TriggerLinkedGameObject(user);

            SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_IN_USE);
            SetLootState(GO_ACTIVATED);

            // this appear to be ok, however others exist in addition to this that should have custom (ex: 190510, 188692, 187389)
            if (info->goober.customAnim)
            {
                SendGameObjectCustomAnim(GetObjectGuid());
            }
            else
            {
                SetGoState(GO_STATE_ACTIVE);
            }

            m_cooldownTime = WorldClock::NowUnix() + info->GetAutoCloseTime();

            if (Player* player = user->ToPlayer())
            {

                if (info->goober.pageId)                    // show page...
                {
                    sWorldObjectNotices.GameObjectPageShown(*player, GetObjectGuid());
                }
                else if (info->goober.gossipID)             // ...or gossip, if page does not exist
                {
                    if (!sScriptHooks.OnGossipHello(player, this))
                    {
                        player->PrepareGossipMenu(this, info->goober.gossipID);
                        player->SendPreparedGossip(this);
                    }
                }

                if (info->goober.eventId)
                {
                    DEBUG_FILTER_LOG(LOG_FILTER_AI_AND_MOVEGENSS, "Goober ScriptStart id %u for %s (Used by %s).", info->goober.eventId, GetGuidStr().c_str(), player->GetGuidStr().c_str());
                    StartEvents_Event(GetMap(), info->goober.eventId, player, this);
                }

                // possible quest objective for active quests
                if (info->goober.questId && sObjectMgr.GetQuestTemplate(info->goober.questId))
                {
                    // Quest require to be active for GO using
                    if (player->GetQuestStatusMgr().GetQuestStatus(info->goober.questId) != QUEST_STATUS_INCOMPLETE)
                    {
                        break;
                    }
                }

                player->RewardPlayerAndGroupAtCast(this);
            }

            // activate script
            if (!scriptReturnValue)
            {
                GetMap()->ScriptsStart(DBS_ON_GO_USE, GetGUIDLow(), spellCaster, this);
            }
            else
            {
                return;
            }

            // cast this spell later if provided; the database may name a dummy spell, which an existing one replaces
            spellId = GetGooberCastSpell(info->goober.spellId);

            break;
        }
        case GAMEOBJECT_TYPE_CAMERA:                        // 13
        {
            GameObjectInfo const* info = GetGOInfo();
            if (!info)
            {
                return;
            }

            Player* player = user->ToPlayer();
            if (!player)
            {
                return;
            }

            if (info->camera.cinematicId)
            {
                player->SendCinematicStart(info->camera.cinematicId);
            }

            if (info->camera.eventID)
            {
                StartEvents_Event(GetMap(), info->camera.eventID, player, this);
            }

            return;
        }
        case GAMEOBJECT_TYPE_FISHINGNODE:                   // 17 fishing bobber
        {
            Player* player = user->ToPlayer();
            if (!player)
            {
                return;
            }

            if (player->GetObjectGuid() != GetOwnerGuid())
            {
                return;
            }

            switch (getLootState())
            {
                case GO_READY:                              // ready for loot
                {
                    // 1) skill must be >= base_zone_skill
                    // 2) if skill == base_zone_skill => 5% chance
                    // 3) chance is linear dependence from (base_zone_skill-skill)

                    uint32 zone, subzone;
                    GetTerrain()->GetZoneAndAreaId(zone, subzone, Where().X(), Where().Y(), Where().Z());

                    int32 zone_skill = sObjectMgr.GetFishingBaseSkillLevel(subzone);
                    if (!zone_skill)
                    {
                        zone_skill = sObjectMgr.GetFishingBaseSkillLevel(zone);
                    }

                    // provide error, no fishable zone or area should be 0
                    if (!zone_skill)
                    {
                        sLog.outErrorDb("Fishable areaId %u are not properly defined in `skill_fishing_base_level`.", subzone);
                    }

                    int32 skill = player->GetSkillValue(SKILL_FISHING);
                    int32 chance = skill - zone_skill + 5;
                    int32 roll = irand(1, 100);

                    DEBUG_LOG("Fishing check (skill: %i zone min skill: %i chance %i roll: %i", skill, zone_skill, chance, roll);

                    // normal chance
                    bool success = skill >= zone_skill && chance >= roll;
                    GameObject* fishingHole = NULL;

                    // overwrite fail in case fishhole if allowed (after 3.3.0)
                    if (!success)
                    {
                        if (!sGameConfig.getConfig(CONFIG_BOOL_SKILL_FAIL_POSSIBLE_FISHINGPOOL))
                        {
                            // TODO: find reasonable value for fishing hole search
                            fishingHole = LookupFishingHoleAround(20.0f + CONTACT_DISTANCE);
                            if (fishingHole)
                            {
                                success = true;
                            }
                        }
                    }
                    // just search fishhole for success case
                    else
                        // TODO: find reasonable value for fishing hole search
                    {
                        fishingHole = LookupFishingHoleAround(20.0f + CONTACT_DISTANCE);
                    }

                    if (success || sGameConfig.getConfig(CONFIG_BOOL_SKILL_FAIL_GAIN_FISHING))
                    {
                        player->UpdateFishingSkill();
                    }

                    // fish catch or fail and junk allowed (after 3.1.0)
                    if (success || sGameConfig.getConfig(CONFIG_BOOL_SKILL_FAIL_LOOT_FISHING))
                    {
                        // prevent removing GO at spell cancel
                        player->Casting().RemoveGameObject(this, false);
                        SetOwnerGuid(player->GetObjectGuid());

                        if (fishingHole)                    // will set at success only
                        {
                            fishingHole->Use(player);
                            SetLootState(GO_JUST_DEACTIVATED);
                        }
                        else
                        {
                            player->SendLoot(GetObjectGuid(), success ? LOOT_FISHING : LOOT_FISHING_FAIL);
                        }
                    }
                    else
                    {
                        // fish escaped, can be deleted now
                        SetLootState(GO_JUST_DEACTIVATED);

                        sWorldObjectNotices.FishEscaped(*player);
                    }
                    break;
                }
                case GO_JUST_DEACTIVATED:                   // nothing to do, will be deleted at next update
                    break;
                default:
                {
                    SetLootState(GO_JUST_DEACTIVATED);

                    if (ClientCallbacks const* client = player->GetClientCallbacks())
                    {
                        ReportClientFact(client->fishNotHooked, FishNotHookedFact());
                    }
                    break;
                }
            }

            player->Casting().FinishSpell(CURRENT_CHANNELED_SPELL);
            return;
        }
        case GAMEOBJECT_TYPE_SUMMONING_RITUAL:              // 18
        {
            Player* player = user->ToPlayer();
            if (!player)
            {
                return;
            }

            Unit* owner = GetOwner();

            GameObjectInfo const* info = GetGOInfo();

            if (owner)
            {
                Player* ownerPlayer = owner->ToPlayer();
                if (!ownerPlayer)
                {
                    return;
                }

                // accept only use by player from same group as owner, excluding owner itself (unique use already added in spell effect)
                if (player == ownerPlayer || (info->summoningRitual.castersGrouped && !player->IsInSameRaidWith((ownerPlayer))))
                {
                    return;
                }

                // expect owner to already be channeling, so if not...
                if (!owner->Casting().GetCurrentSpell(CURRENT_CHANNELED_SPELL))
                {
                    return;
                }

                // in case summoning ritual caster is GO creator
                spellCaster = owner;
            }
            else
            {
                if (m_firstUser && player->GetObjectGuid() != m_firstUser && info->summoningRitual.castersGrouped)
                {
                    if (Group* group = player->GetGroup())
                    {
                        if (!group->IsMember(m_firstUser))
                        {
                            return;
                        }
                    }
                    else
                    {
                        return;
                    }
                }

                spellCaster = player;
            }

            // a ritual its owner cast counts a helper only while he channels at it
            bool const channelled = owner && !info->summoningRitual.animSpell;
            if (channelled)
            {
                DropStoppedRitualHelpers();
                if (!BeginRitualChannel(*player))
                {
                    return;
                }
            }

            AddUniqueUse(player);

            if (info->summoningRitual.animSpell)
            {
                player->CastSpell(player, info->summoningRitual.animSpell, true);

                // for this case, summoningRitual.spellId is always triggered
                triggered = true;
            }

            // full amount unique participants including original summoner, need more
            if (GetUniqueUseCount() < info->summoningRitual.reqParticipants)
            {
                return;
            }

            // owner is first user for non-wild GO objects, if it offline value already set to current user
            if (!GetOwnerGuid())
                if (Player* firstUser = GetMap()->GetPlayer(m_firstUser))
                {
                    spellCaster = firstUser;
                }

            spellId = info->summoningRitual.spellId;

            if (spellId == 62330)                           // GO store nonexistent spell, replace by expected
            {
                spellId = 61993;
            }

            // spell have reagent and mana cost but it not expected use its
            // it triggered spell in fact casted at currently channeled GO
            triggered = true;

            // finish owners spell
            if (owner)
            {
                owner->Casting().FinishSpell(CURRENT_CHANNELED_SPELL);
            }

            EndRitualChannels();

            // can be deleted now, if
            if (!info->summoningRitual.ritualPersistent)
            {
                SetLootState(GO_JUST_DEACTIVATED);
            }
            // reset ritual for this GO
            else
            {
                ClearAllUsesData();
            }

            // go to end function to spell casting
            break;
        }
        case GAMEOBJECT_TYPE_SPELLCASTER:                   // 22
        {
            SetUInt32Value(GAMEOBJECT_FLAGS, GO_FLAG_LOCKED);

            GameObjectInfo const* info = GetGOInfo();
            if (!info)
            {
                return;
            }

            if (info->spellcaster.partyOnly)
            {
                Unit* caster = GetOwner();
                Player* casterPlayer = caster ? caster->ToPlayer() : NULL;
                if (!casterPlayer)
                {
                    return;
                }

                if (!userPlayer || !userPlayer->IsInSameRaidWith(casterPlayer))
                {
                    return;
                }
            }

            spellId = info->spellcaster.spellId;

            AddUse();
            break;
        }
        case GAMEOBJECT_TYPE_MEETINGSTONE:                  // 23
        {
            GameObjectInfo const* info = GetGOInfo();

            Player* player = user->ToPlayer();
            if (!player)
            {
                return;
            }

            Player* targetPlayer = sPlayerRegistry.Find(player->GetSelectionGuid());

            // accept only use by player from same group for caster except caster itself
            if (!targetPlayer || targetPlayer == player || !targetPlayer->IsInSameGroupWith(player))
            {
                return;
            }

            // required lvl checks!
            uint8 level = player->getLevel();
            if (level < info->meetingstone.minLevel || level > info->meetingstone.maxLevel)
            {
                return;
            }

            level = targetPlayer->getLevel();
            if (level < info->meetingstone.minLevel || level > info->meetingstone.maxLevel)
            {
                return;
            }

            if (info->id == 194097)
            {
                spellId = 61994;                            // Ritual of Summoning
            }
            else
            {
                spellId = 59782;                            // Summoning Stone Effect
            }

            break;
        }
        case GAMEOBJECT_TYPE_FLAGSTAND:                     // 24
        {
            Player* player = user->ToPlayer();
            if (!player)
            {
                return;
            }

            if (player->CanUseBattleGroundObject())
            {
                // in battleground check
                BattleGround* bg = player->GetBattleGround();
                if (!bg)
                {
                    return;
                }
                // BG flag click
                // AB:
                // 15001
                // 15002
                // 15003
                // 15004
                // 15005
                bg->EventPlayerClickedOnFlag(player, this);
                return;                                     // we don't need to delete flag ... it is despawned!
            }
            break;
        }
        case GAMEOBJECT_TYPE_FISHINGHOLE:                   // 25
        {
            Player* player = user->ToPlayer();
            if (!player)
            {
                return;
            }

            player->SendLoot(GetObjectGuid(), LOOT_FISHINGHOLE);
            player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_FISH_IN_GAMEOBJECT, GetGOInfo()->id);
            return;
        }
        case GAMEOBJECT_TYPE_FLAGDROP:                      // 26
        {
            Player* player = user->ToPlayer();
            if (!player)
            {
                return;
            }

            if (player->CanUseBattleGroundObject())
            {
                // in battleground check
                BattleGround* bg = player->GetBattleGround();
                if (!bg)
                {
                    return;
                }
                // BG flag dropped
                // WS:
                // 179785 - Silverwing Flag
                // 179786 - Warsong Flag
                // EotS:
                // 184142 - Netherstorm Flag
                GameObjectInfo const* info = GetGOInfo();
                if (info)
                {
                    switch (info->id)
                    {
                        case 179785:                        // Silverwing Flag
                        case 179786:                        // Warsong Flag
                            // check if it's correct bg
                            if (bg->GetTypeID() == BATTLEGROUND_WS)
                            {
                                bg->EventPlayerClickedOnFlag(player, this);
                            }
                            break;
                        case 184142:                        // Netherstorm Flag
                            if (bg->GetTypeID() == BATTLEGROUND_EY)
                            {
                                bg->EventPlayerClickedOnFlag(player, this);
                            }
                            break;
                    }
                }
                // this cause to call return, all flags must be deleted here!!
                spellId = 0;
                Delete();
            }
            break;
        }
        case GAMEOBJECT_TYPE_BARBER_CHAIR:                  // 32
        {
            GameObjectInfo const* info = GetGOInfo();
            if (!info)
            {
                return;
            }

            Player* player = user->ToPlayer();
            if (!player)
            {
                return;
            }

            // fallback, will always work
            player->TeleportTo(GetMapId(), Where().X(), Where().Y(), Where().Z(), Where().Facing(), TELE_TO_NOT_LEAVE_TRANSPORT | TELE_TO_NOT_LEAVE_COMBAT | TELE_TO_NOT_UNSUMMON_PET);

            sWorldObjectNotices.BarberShopEnabled(*player);

            player->SetStandState(UNIT_STAND_STATE_SIT_LOW_CHAIR + info->barberChair.chairheight);
            return;
        }
        default:
            sLog.outError("GameObject::Use unhandled GameObject type %u (entry %u).", GetGoType(), GetEntry());
            return;
    }

    if (!spellId)
    {
        return;
    }

    SpellEntry const* spellInfo = sSpellStore.LookupEntry(spellId);
    if (!spellInfo)
    {
        sLog.outError("WORLD: unknown spell id %u at use action for gameobject (Entry: %u GoType: %u )", spellId, GetEntry(), GetGoType());
        return;
    }

    Spell* spell = new Spell(spellCaster, spellInfo, triggered, GetObjectGuid());

    // spell target is user of GO
    SpellCastTargets targets;
    targets.setUnitTarget(user);

    spell->SpellStart(&targets);
}

/**
 * @brief Makes a player channel at this ritual: its spell and this object in his channel fields.
 *
 * @return False when he already does, so that one helper counts once.
 */
bool GameObject::BeginRitualChannel(Player& helper)
{
    if (m_ritualHelpers.count(helper.GetObjectGuid()))
    {
        return false;
    }

    // what he was casting or channelling ends, as it does when a channel starts
    helper.Casting().InterruptNonMeleeSpells(false);
    helper.SetChannelObjectGuid(GetObjectGuid());
    helper.SetUInt32Value(UNIT_CHANNEL_SPELL, GetSpellId());
    m_ritualHelpers[helper.GetObjectGuid()] =
        Geometry::Vector3(helper.Where().X(), helper.Where().Y(), helper.Where().Z());
    return true;
}

/**
 * @brief Takes out of the ritual every helper who moved, fell, died, lost control, left the map or stopped channelling.
 */
void GameObject::DropStoppedRitualHelpers()
{
    for (std::map<ObjectGuid, Geometry::Vector3>::iterator itr = m_ritualHelpers.begin(); itr != m_ritualHelpers.end();)
    {
        Player* helper = GetMap()->GetPlayer(itr->first);
        Geometry::Vector3 const& stood = itr->second;
        bool const channels = helper && helper->IsAlive() && !helper->CannotReact() &&
                              !helper->ClientStatus().HasMovementFlag(MOVEFLAG_FALLING) &&
                              helper->Where().X() == stood.x && helper->Where().Y() == stood.y &&
                              helper->Where().Z() == stood.z && helper->GetChannelObjectGuid() == GetObjectGuid() &&
                              helper->GetUInt32Value(UNIT_CHANNEL_SPELL) == GetSpellId() &&
                              !helper->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (channels)
        {
            ++itr;
            continue;
        }

        if (helper)
        {
            EndRitualChannel(*helper);
        }
        m_UniqueUsers.erase(itr->first);
        itr = m_ritualHelpers.erase(itr);
    }
}

/**
 * @brief Clears a helper's channel fields when they still point at this ritual.
 */
void GameObject::EndRitualChannel(Player& helper)
{
    if (helper.GetChannelObjectGuid() == GetObjectGuid())
    {
        helper.SetChannelObjectGuid(ObjectGuid());
        helper.SetUInt32Value(UNIT_CHANNEL_SPELL, 0);
    }
}

/**
 * @brief Ends the channel of every helper: the ritual is complete or its object goes.
 */
void GameObject::EndRitualChannels()
{
    for (std::pair<ObjectGuid const, Geometry::Vector3> const& entry : m_ritualHelpers)
    {
        if (Player* helper = GetMap()->GetPlayer(entry.first))
        {
            EndRitualChannel(*helper);
        }
    }
    m_ritualHelpers.clear();
}
