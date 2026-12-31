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

#include "entities/player/archaeology/PlayerArchaeology.h"
#include "session/handlers/spells/SpellHandlers.h"

#include "Platform/Define.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "data/dbc/DBCStores.h"
#include "WorldPacket.h"
#include "session/WorldSession.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Pet.h"
#include "entities/gameobject/GameObject.h"
#include "spells/data/SpellMgr.h"
#include "spells/ActionBarOverride.h"
#include "Log/Log.h"
#include "Opcodes.h"
#include "spells/pipeline/Spell.h"
#include "data/hooks/ScriptHooks.h"
#include "entities/creature/Totem.h"
#include "spells/auras/SpellAuras.h"
#include "persistence/characters/inventory/ItemRepository.h"
#include "entities/player/PlayerConditions.h"
#include "session/handlers/spells/CastTargetsReader.h"
#include "session/packets/spells/CooldownPackets.h"
#include "spells/data/SpellAuraDefines.h"
#include "entities/player/Player.h"
#include "social/groups/Group.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "maps/Map.h"
#include "spells/pipeline/TargetingRules.h"

#include <map>

namespace
{
    /// The unit this client moves: the one it has selected, or its player when nothing is selected.
    Unit* ClientMover(WorldSession& session)
    {
        Unit* selected = session.SelectedMover();
        return selected ? selected : session.GetPlayer();
    }
}

/**
 * @brief Handles use-item requests and casts the item's use spell.
 *
 * @param recvPacket The incoming use-item packet.
 */
void SpellHandlers::HandleUseItem(WorldSession& session, WorldPacket& recvPacket)
{
    uint8 bagIndex, slot;
    uint8 cast_flags;                                       // flags (if 0x02 - some additional data are received)
    uint8 cast_count;                                       // next cast if exists (single or not)
    ObjectGuid itemGuid;
    uint32 glyphIndex;                                      // something to do with glyphs?
    uint32 spellid;                                         // casted spell id

    recvPacket >> bagIndex >> slot >> cast_count >> spellid >> itemGuid >> glyphIndex >> cast_flags;

    // TODO: add targets.read() check
    Player* pUser = session.GetPlayer();

    // ignore for remote control state
    if (!pUser->IsSelfMover())
    {
        recvPacket.rpos(recvPacket.wpos());                 // prevent spam at not read packet tail
        return;
    }

    // reject fake data
    if (glyphIndex >= MAX_GLYPH_SLOT_INDEX)
    {
        recvPacket.rpos(recvPacket.wpos());                 // prevent spam at not read packet tail
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, NULL, NULL);
        return;
    }

    Item* pItem = pUser->GetInventoryMgr().GetItemByPos(bagIndex, slot);
    if (!pItem)
    {
        recvPacket.rpos(recvPacket.wpos());                 // prevent spam at not read packet tail
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, NULL, NULL);
        return;
    }

    if (pItem->GetObjectGuid() != itemGuid)
    {
        recvPacket.rpos(recvPacket.wpos());                 // prevent spam at not read packet tail
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, NULL, NULL);
        return;
    }

    DETAIL_LOG("WORLD: CMSG_USE_ITEM packet, bagIndex: %u, slot: %u, cast_count: %u, spellid: %u, Item: %u, glyphIndex: %u, unk_flags: %u, data length = %zu", bagIndex, slot, cast_count, spellid, pItem->GetEntry(), glyphIndex, cast_flags, recvPacket.size());

    ItemPrototype const* proto = pItem->GetProto();
    if (!proto)
    {
        recvPacket.rpos(recvPacket.wpos());                 // prevent spam at not read packet tail
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, pItem, NULL);
        return;
    }

    // some item classes can be used only in equipped state
    if (proto->InventoryType != INVTYPE_NON_EQUIP && !pItem->IsEquipped())
    {
        recvPacket.rpos(recvPacket.wpos());                 // prevent spam at not read packet tail
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, pItem, NULL);
        return;
    }

    InventoryResult msg = pUser->CanUseItem(pItem);
    if (msg != EQUIP_ERR_OK)
    {
        recvPacket.rpos(recvPacket.wpos());                 // prevent spam at not read packet tail
        pUser->SendEquipError(msg, pItem, NULL);
        return;
    }

    // not allow use item from trade (cheat way only)
    if (pItem->IsInTrade())
    {
        recvPacket.rpos(recvPacket.wpos());                 // prevent spam at not read packet tail
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, pItem, NULL);
        return;
    }

    // only allow conjured consumable, bandage, poisons (all should have the 2^21 item flag set in DB)
    if (proto->Class == ITEM_CLASS_CONSUMABLE &&
            !(proto->Flags & ITEM_FLAG_USEABLE_IN_ARENA) &&
            pUser->InArena())
    {
        recvPacket.rpos(recvPacket.wpos());                 // prevent spam at not read packet tail
        pUser->SendEquipError(EQUIP_ERR_NOT_DURING_ARENA_MATCH, pItem, NULL);
        return;
    }

    if (pUser->IsInCombat())
    {
        for (int i = 0; i < MAX_ITEM_PROTO_SPELLS; ++i)
        {
            if (SpellEntry const* spellInfo = sSpellStore.LookupEntry(proto->Spells[i].SpellId))
            {
                if (IsNonCombatSpell(spellInfo))
                {
                    recvPacket.rpos(recvPacket.wpos());     // prevent spam at not read packet tail
                    pUser->SendEquipError(EQUIP_ERR_NOT_IN_COMBAT, pItem, NULL);
                    return;
                }
            }
        }

        // Prevent potion drink if another potion in processing (client have potions disabled in like case)
        if (pItem->IsPotion() && pUser->Casting().GetLastPotionId())
        {
            recvPacket.rpos(recvPacket.wpos());             // prevent spam at not read packet tail
            pUser->SendEquipError(EQUIP_ERR_OBJECT_IS_BUSY, pItem, NULL);
            return;
        }
    }

    // check also  BIND_WHEN_PICKED_UP and BIND_QUEST_ITEM for .additem or .additemset case by GM (not binded at adding to inventory)
    if (pItem->GetProto()->Bonding == BIND_WHEN_USE || pItem->GetProto()->Bonding == BIND_WHEN_PICKED_UP || pItem->GetProto()->Bonding == BIND_QUEST_ITEM)
    {
        if (!pItem->IsSoulBound())
        {
            pItem->SetState(ITEM_CHANGED, pUser);
            pItem->SetBinding(true);
        }
    }

    SpellCastTargets targets;

    ReadCastTargets(recvPacket, targets, pUser);

    targets.Update(pUser);

    ReadAdditionalCastData(recvPacket, cast_flags, targets);

    if (!pItem->IsTargetValidForItemUse(targets.getUnitTarget()))
    {
        // free gray item after use fail
        pUser->SendEquipError(EQUIP_ERR_NONE, pItem, NULL);

        // send spell error
        if (SpellEntry const* spellInfo = sSpellStore.LookupEntry(spellid))
        {
            SpellEffectEntry const* spellEffect = spellInfo->GetSpellEffect(EFFECT_INDEX_0);
            // for implicit area/coord target spells
            if (spellEffect && (IsPointEffectTarget(Targets(spellEffect->ImplicitTarget_0)) ||
                IsAreaEffectTarget(Targets(spellEffect->ImplicitTarget_0))))
                Spell::SendCastResult(session.GetPlayer(),spellInfo,cast_count,SPELL_FAILED_NO_VALID_TARGETS);
            // for explicit target spells
            else
            {
                Spell::SendCastResult(session.GetPlayer(), spellInfo, cast_count, SPELL_FAILED_BAD_TARGETS);
            }
        }
        return;
    }

    pItem->EndRefund();                                     // a used item may have given something

    // Note: If script stop casting it must send appropriate data to client to prevent stuck item in gray state.
    if (!sScriptHooks.OnItemUse(pUser, pItem, targets))
    {
        // no script or script not process request by self
        pUser->CastItemUseSpell(pItem, targets, cast_count, glyphIndex);
    }
}

#define OPEN_CHEST 11437
#define OPEN_SAFE 11535
#define OPEN_CAGE 11792
#define OPEN_BOOTY_CHEST 5107
#define OPEN_STRONGBOX 8517

/**
 * @brief Handles opening wrapped or lootable inventory items.
 *
 * @param recvPacket The incoming open-item packet.
 */
void SpellHandlers::HandleOpenItem(WorldSession& session, WorldPacket& recvPacket)
{
    DETAIL_LOG("WORLD: CMSG_OPEN_ITEM packet, data length = %zu", recvPacket.size());

    uint8 bagIndex, slot;

    recvPacket >> bagIndex >> slot;

    DETAIL_LOG("bagIndex: %u, slot: %u", bagIndex, slot);

    Player* pUser = session.GetPlayer();

    // ignore for remote control state
    if (!pUser->IsSelfMover())
    {
        return;
    }

    Item* pItem = pUser->GetInventoryMgr().GetItemByPos(bagIndex, slot);
    if (!pItem)
    {
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, NULL, NULL);
        return;
    }

    ItemPrototype const* proto = pItem->GetProto();
    if (!proto)
    {
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, pItem, NULL);
        return;
    }

    // locked item
    uint32 lockId = proto->LockID;
    if (lockId && !pItem->HasFlag(ITEM_FIELD_FLAGS, ITEM_DYNFLAG_UNLOCKED))
    {
        LockEntry const* lockInfo = sLockStore.LookupEntry(lockId);

        if (!lockInfo)
        {
            pUser->SendEquipError(EQUIP_ERR_ITEM_LOCKED, pItem, NULL);
            sLog.outError("WORLD::OpenItem: item [guid = %u] has an unknown lockId: %u!", pItem->GetGUIDLow() , lockId);
            return;
        }

        // required picklocking
        if (lockInfo->Skill[1] || lockInfo->Skill[0])
        {
            pUser->SendEquipError(EQUIP_ERR_ITEM_LOCKED, pItem, NULL);
            return;
        }
    }

    pItem->EndRefund();                                     // an opened item gives what is in it

    if (pItem->HasFlag(ITEM_FIELD_FLAGS, ITEM_DYNFLAG_WRAPPED))// wrapped?
    {
        // Decoupling D7g (C1-C5): the gift row is read asynchronously and the item is
        // unwrapped in the continuation a tick later. Nothing durable is mutated in front of
        // the read, so there is nothing to reorder -- the whole of the unwrap (the entry,
        // the flags, the gift-creator field, the row delete, and the "no row, destroy it"
        // branch) is what moves.
        //
        // A per-login cache of the player's `character_gifts` rows was the alternative the
        // plan allowed. It was rejected on the measured volume: the live realm's
        // `character_gifts` holds 0 rows against 1130 characters and 9932 items, so that
        // cache would add a statement to the hottest path there is (every login) to save one
        // tick on an action almost nobody performs, and it would need invalidating at every
        // wrap as well as at every open.
        QueueOpenWrappedItemRead(session.GetAccountId(), session.GetSessionId(), pUser->GetObjectGuid(), pItem->GetObjectGuid());
    }
    else
    {
        pUser->SendLoot(pItem->GetObjectGuid(), LOOT_CORPSE);
    }
}

/**
 * @brief Stages the wrapped item's gift-row read.
 *
 * Split out of the handler so it can be driven on its own: everything it needs is in its
 * arguments, so a test can queue exactly what a real request queues without a Player.
 *
 * @param accountId The opening account.
 * @param sessionId The session the request arrived on.
 * @param playerGuid The player opening the gift.
 * @param itemGuid The wrapped item.
 */
void SpellHandlers::QueueOpenWrappedItemRead(uint32 accountId, proto::SessionId sessionId,
                                             ObjectGuid playerGuid, ObjectGuid itemGuid)
{
    ItemRepository::QueryGift(itemGuid.GetCounter(), [accountId, sessionId, playerGuid, itemGuid](std::optional<GiftRow> gift)
                              {
                                  HandleOpenWrappedItemCallback(gift, accountId, sessionId, playerGuid, itemGuid);
                              });
}

/**
 * @brief Unwraps the gift once its row is known.
 *
 * @param gift The item's gift row, if it has one.
 * @param accountId The opening account.
 * @param sessionId The session the request arrived on.
 * @param playerGuid The player opening the gift.
 * @param itemGuid The wrapped item.
 */
void SpellHandlers::HandleOpenWrappedItemCallback(std::optional<GiftRow> const& gift, uint32 accountId,
                                                  proto::SessionId sessionId, ObjectGuid playerGuid,
                                                  ObjectGuid itemGuid)
{
    WorldSession* session = NULL;
    Player* pUser = NULL;
    if (!WorldSession::FindRequesterPlayer(accountId, sessionId, playerGuid, session, pUser))
    {
        return;
    }

    // The item is re-found by guid, never carried across a tick as a pointer: in the
    // meantime it can have been mailed, traded, sold or destroyed, and the Item object
    // freed with it.
    Item* pItem = pUser->GetInventoryMgr().GetItemByGuid(itemGuid);
    if (!pItem)
    {
        return;
    }

    // ... and it may already have been unwrapped. Two CMSG_OPEN_ITEM packets for the same
    // item in one tick queue two reads, and the second answer arrives after the first
    // continuation has cleared the flag. Unwrapping twice would be harmless (the same entry
    // and the same flags), but the second one has no gift row left to describe, so it would
    // take the "no record, destroy it" branch and eat the item.
    if (!pItem->HasFlag(ITEM_FIELD_FLAGS, ITEM_DYNFLAG_WRAPPED))
    {
        return;
    }

    if (gift)
    {
        uint32 entry = gift->entry;
        uint32 flags = gift->flags;

        pItem->SetGuidValue(ITEM_FIELD_GIFTCREATOR, ObjectGuid());
        pItem->SetEntry(entry);
        pItem->SetUInt32Value(ITEM_FIELD_FLAGS, flags);
        pItem->SetState(ITEM_CHANGED, pUser);
    }
    else
    {
        sLog.outError("Wrapped item %u don't have record in character_gifts table and will deleted", pItem->GetGUIDLow());
        pUser->DestroyItem(pItem->GetBagSlot(), pItem->GetSlot(), true);
        return;
    }

    ItemRepository::DeleteGift(pItem->GetGUIDLow());
}

/**
 * @brief Handles direct use of a nearby game object.
 *
 * @param recv_data The incoming gameobject-use packet.
 */
void SpellHandlers::HandleGameObjectUse(WorldSession& session, WorldPacket& recv_data)
{
    ObjectGuid guid;

    recv_data >> guid;

    DEBUG_LOG("WORLD: Received opcode CMSG_GAMEOBJ_USE guid: %s", guid.GetString().c_str());

    // ignore for remote control state
    if (!session.GetPlayer()->IsSelfMover())
    {
        return;
    }

    GameObject* obj = session.GetPlayer()->GetMap()->GetGameObject(guid);
    if (!obj)
    {
        return;
    }

    if (!InReach(*obj, *session.GetPlayer(), obj->GetInteractionDistance()))
    {
        return;
    }

    // Additional check preventing exploits (ie loot despawned chests)
    if (!obj->isSpawned())
    {
        sLog.outError("HandleGameObjectUseOpcode: CMSG_GAMEOBJ_USE for despawned GameObject (Entry %u), didn't expect this to happen.", obj->GetEntry());
        return;
    }

    // Never expect this opcode for some type GO's
    if (obj->GetGoType() == GAMEOBJECT_TYPE_GENERIC)
    {
        sLog.outError("HandleGameObjectUseOpcode: CMSG_GAMEOBJ_USE for not allowed GameObject type %u (Entry %u), didn't expect this to happen.", obj->GetGoType(), obj->GetEntry());
        return;
    }

    // Never expect this opcode for non intractable GO's
    if (obj->HasFlag(GAMEOBJECT_FLAGS, GO_FLAG_NO_INTERACT))
    {
        sLog.outError("HandleGameObjectUseOpcode: CMSG_GAMEOBJ_USE for GameObject (Entry %u) with non intractable flag (Flags %u), didn't expect this to happen.", obj->GetEntry(), obj->GetUInt32Value(GAMEOBJECT_FLAGS));
        return;
    }

    obj->Use(session.GetPlayer());
}

void SpellHandlers::HandleGameObjectReportUse(WorldSession& session, WorldPacket& recvPacket)
{
    ObjectGuid guid;
    recvPacket >> guid;

    DEBUG_LOG("WORLD: Received opcode CMSG_GAMEOBJ_REPORT_USE guid: %s", guid.GetString().c_str());

    // ignore for remote control state
    if (!session.GetPlayer()->IsSelfMover())
    {
        return;
    }

    GameObject* go = session.GetPlayer()->GetMap()->GetGameObject(guid);
    if (!go)
    {
        return;
    }

    if (!InReach(*go, *session.GetPlayer(), INTERACTION_DISTANCE))
    {
        return;
    }

    session.GetPlayer()->GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_USE_GAMEOBJECT, go->GetEntry());
}

/**
 * @brief Handles a player or controlled-unit spell cast request.
 *
 * @param recvPacket The incoming cast-spell packet.
 */
void SpellHandlers::HandleCastSpell(WorldSession& session, WorldPacket& recvPacket)
{
    uint32 spellId, glyphIndex;
    uint8  cast_count, cast_flags;
    recvPacket >> cast_count;
    recvPacket >> spellId >> glyphIndex;
    recvPacket >> cast_flags;                           // flags (if 0x02 - some additional data are received)

    // ignore for remote control state (for player case)
    Unit* mover = ClientMover(session);
    if (mover != session.GetPlayer() && mover->GetTypeId() == TYPEID_PLAYER)
    {
        recvPacket.rpos(recvPacket.wpos());                 // prevent spam at ignore packet
        return;
    }

    DEBUG_LOG("WORLD: got cast spell packet, spellId - %u, cast_count: %u, cast_flags %u, data length = %zu",
              spellId, cast_count, cast_flags, recvPacket.size());

    SpellEntry const* spellInfo = sSpellStore.LookupEntry(spellId);
    if (!spellInfo)
    {
        sLog.outError("WORLD: unknown spell id %u", spellId);
        recvPacket.rpos(recvPacket.wpos());                 // prevent spam at ignore packet
        return;
    }

    Aura* triggeredByAura = mover->Auras().GetTriggeredByClientAura(spellId);

    if (Player* moverPlayer = mover->ToPlayer())
    {
        // Raid world markers are never learned -- the client offers them to the
        // raid leader/assistants and casts them straight from the UI, so they
        // would always trip the spellbook check below.
        bool raidMarker = false;
        if (IsSpellHaveEffect(spellInfo, SPELL_EFFECT_SUMMON_RAID_MARKER))
        {
            // in a raid only the leader and assistants may place them; in a
            // party any member may
            Group* group = moverPlayer->GetGroup();
            raidMarker = group && (!group->isRaidGroup() ||
                                   group->IsLeader(mover->GetObjectGuid()) ||
                                   group->IsAssistant(mover->GetObjectGuid()));
        }

        // not have spell in spellbook or spell passive and not casted by client

        if (!raidMarker &&
            ((!moverPlayer->HasActiveSpell(spellId) && !triggeredByAura &&
              !PlayerArchaeology::IsCurrentProjectSpell(*moverPlayer, spellId)) || // solved, never learned
             IsPassiveSpell(spellInfo)))
        {
            sLog.outError("World: %s casts spell %u which he shouldn't have", mover->GetGuidStr().c_str(), spellId);
            // cheater? kick? ban?
            recvPacket.rpos(recvPacket.wpos());             // prevent spam at ignore packet
            return;
        }
    }
    else
    {
        // not have spell in spellbook or spell passive and not casted by client
        if (!mover->HasSpell(spellId) || IsPassiveSpell(spellInfo))
        {
            // cheater? kick? ban?
            recvPacket.rpos(recvPacket.wpos());             // prevent spam at ignore packet
            return;
        }
    }

    UnitAuras::AuraList swaps = mover->Auras().GetAurasByType(SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS);
    UnitAuras::AuraList const& swaps2 = mover->Auras().GetAurasByType(SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS_2);
    if (!swaps2.empty())
    {
        swaps.insert(swaps.end(), swaps2.begin(), swaps2.end());
    }
    for (Aura* dummy : mover->Auras().GetAurasByType(SPELL_AURA_DUMMY))
    {
        if (Spells::DummyAuraSwapsSpell(dummy->GetId()))
        {
            swaps.push_back(dummy);
        }
    }

    bool freeAndInstant = false;
    SpellEntry const* unmatched = nullptr;          // the spell he sent, when his client cannot match the one cast
    for (UnitAuras::AuraList::const_iterator itr = swaps.begin(); itr != swaps.end(); ++itr)
    {
        if ((*itr)->isAffectedOnSpell(spellInfo))
        {
            if (SpellEntry const* newInfo = sSpellStore.LookupEntry((*itr)->GetModifier()->m_amount))
            {
                if (Spells::DummyAuraSwapsSpell((*itr)->GetId()))
                {
                    unmatched = spellInfo;
                }
                spellInfo = newInfo;
                spellId = newInfo->ID;
                freeAndInstant = Spells::OverrideCastsFreeAndInstant((*itr)->GetId());
            }
            break;
        }
    }

    // client provided targets
    SpellCastTargets targets;

    ReadCastTargets(recvPacket, targets, mover);

    ReadAdditionalCastData(recvPacket, cast_flags, targets);

    // auto-selection buff level base at target level (in spellInfo); a copied spell stays the exact duplicate
    if (Unit* target = freeAndInstant ? nullptr : targets.getUnitTarget())
    {
        // if rank not found then function return NULL but in explicit cast case original spell can be casted and later failed with appropriate error message
        if (SpellEntry const* actualSpellInfo = sSpellMgr.SelectAuraRankForLevel(spellInfo, target->getLevel()))
        {
            spellInfo = actualSpellInfo;
        }
    }

    Spell* spell = new Spell(mover, spellInfo, triggeredByAura ? true : false, mover->GetObjectGuid(), triggeredByAura ? triggeredByAura->GetSpellProto() : NULL);
    spell->m_cast_count = cast_count;                       // set count of casts
    spell->m_glyphIndex = glyphIndex;
    spell->m_freeAndInstant = freeAndInstant;
    // A dummy aura's swap is unknown to the client, which waits for the spell it sent: that cast is answered here,
    // before the start and go of the other spell, whose go carries the global cooldown.
    if (unmatched && mover == session.GetPlayer())
    {
        Spell::SendCastResult(session.GetPlayer(), unmatched, cast_count, SPELL_FAILED_DONT_REPORT);
    }
    spell->SpellStart(&targets, triggeredByAura);
}

/**
 * @brief Handles cancelling an actively cast non-melee spell.
 *
 * @param recvPacket The incoming cancel-cast packet.
 */
void SpellHandlers::HandleCancelCast(WorldSession& session, WorldPacket& recvPacket)
{
    uint32 spellId;

    recvPacket.read_skip<uint8>();                          // counter, increments with every CANCEL packet, don't use for now
    recvPacket >> spellId;

    // ignore for remote control state (for player case)
    Unit* mover = ClientMover(session);
    if (mover != session.GetPlayer() && mover->GetTypeId() == TYPEID_PLAYER)
    {
        return;
    }

    // FIXME: hack, ignore unexpected client cancel Deadly Throw cast
    if (spellId == 26679)
    {
        return;
    }

    if (mover->Casting().IsNonMeleeSpellCasted(false))
    {
        mover->Casting().InterruptNonMeleeSpells(false, spellId);
    }
}

/**
 * @brief Handles player aura cancellation requests.
 *
 * @param recvPacket The incoming cancel-aura packet.
 */
void SpellHandlers::HandleCancelAura(WorldSession& session, WorldPacket& recvPacket)
{
    uint32 spellId;
    recvPacket >> spellId;

    SpellEntry const* spellInfo = sSpellStore.LookupEntry(spellId);
    if (!spellInfo)
    {
        return;
    }

    if (spellInfo->HasAttribute(SPELL_ATTR_CANT_CANCEL))
    {
        return;
    }

    if (IsPassiveSpell(spellInfo))
    {
        return;
    }

    if (!IsPositiveSpell(spellId))
    {
        // ignore for remote control state
        if (!session.GetPlayer()->IsSelfMover())
        {
            // except own aura spells
            bool allow = false;
            for (int k = 0; k < MAX_EFFECT_INDEX; ++k)
            {
                SpellEffectEntry const* spellEffect = spellInfo->GetSpellEffect(SpellEffectIndex(k));
                if (spellEffect && (spellEffect->EffectAura == SPELL_AURA_MOD_POSSESS ||
                    spellEffect->EffectAura == SPELL_AURA_MOD_POSSESS_PET))
                {
                    allow = true;
                    break;
                }
            }

            // this also include case when aura not found
            if (!allow)
            {
                return;
            }
        }
        else
        {
            return;
        }
    }

    // channeled spell case (it currently casted then)
    if (IsChanneledSpell(spellInfo))
    {
        if (Spell* curSpell = session.GetPlayer()->Casting().GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            if (curSpell->m_spellInfo->ID == spellId)
            {
                session.GetPlayer()->Casting().InterruptSpell(CURRENT_CHANNELED_SPELL);
            }
        return;
    }

    SpellAuraHolder* holder = session.GetPlayer()->Auras().GetSpellAuraHolder(spellId);

    // not own area auras can't be cancelled (note: maybe need to check for aura on holder and not general on spell)
    if (holder && holder->GetCasterGuid() != session.GetPlayer()->GetObjectGuid() && HasAreaAuraEffect(holder->GetSpellProto()))
    {
        return;
    }

    // non channeled case
    session.GetPlayer()->Auras().RemoveAurasDueToSpellByCancel(spellId);
}

/**
 * @brief Handles cancellation of an aura on a controlled pet or charm.
 *
 * @param recvPacket The incoming pet cancel-aura packet.
 */
void SpellHandlers::HandlePetCancelAura(WorldSession& session, WorldPacket& recvPacket)
{
    ObjectGuid guid;
    uint32 spellId;

    recvPacket >> guid;
    recvPacket >> spellId;

    // ignore for remote control state
    if (!session.GetPlayer()->IsSelfMover())
    {
        return;
    }

    SpellEntry const* spellInfo = sSpellStore.LookupEntry(spellId);
    if (!spellInfo)
    {
        sLog.outError("WORLD: unknown PET spell id %u", spellId);
        return;
    }

    Creature* pet = session.GetPlayer()->GetMap()->GetAnyTypeCreature(guid);

    if (!pet)
    {
        sLog.outError("HandlePetCancelAuraOpcode - %s not exist.", guid.GetString().c_str());
        return;
    }

    if (guid != session.GetPlayer()->GetPetGuid() && guid != session.GetPlayer()->GetCharmGuid())
    {
        sLog.outError("HandlePetCancelAura. %s isn't pet of %s", guid.GetString().c_str(), session.GetPlayer()->GetGuidStr().c_str());
        return;
    }

    if (!pet->IsAlive())
    {
        pet->SendPetActionFeedback(FEEDBACK_PET_DEAD);
        return;
    }

    pet->Auras().RemoveAurasDueToSpell(spellId);

    pet->AddCreatureSpellCooldown(spellId);
}

/**
 * @brief Handles the legacy cancel-growth-aura opcode.
 *
 * @param recvPacket The unused incoming packet.
 */
void SpellHandlers::HandleCancelGrowthAura(WorldSession& /*session*/, WorldPacket& /*recvPacket*/)
{
    // nothing do
}

/**
 * @brief Cancels the current auto-repeat spell.
 *
 * @param recvPacket The unused incoming packet.
 */
void SpellHandlers::HandleCancelAutoRepeatSpell(WorldSession& session, WorldPacket& /*recvPacket*/)
{
    // cancel and prepare for deleting
    // do not send SMSG_CANCEL_AUTO_REPEAT! client will send this Opcode again (loop)
    ClientMover(session)->Casting().InterruptSpell(CURRENT_AUTOREPEAT_SPELL, true, false);
}

/**
 * @brief Handles cancellation of the current channeled spell.
 *
 * @param recv_data The incoming cancel-channel packet.
 */
void SpellHandlers::HandleCancelChanneling(WorldSession& session, WorldPacket& recv_data)
{
    recv_data.read_skip<uint32>();                          // spellid, not used

    // ignore for remote control state (for player case)
    Unit* mover = ClientMover(session);
    if (mover != session.GetPlayer() && mover->GetTypeId() == TYPEID_PLAYER)
    {
        return;
    }

    mover->Casting().InterruptSpell(CURRENT_CHANNELED_SPELL);
}

/**
 * @brief Handles manual destruction of a player totem.
 *
 * @param recvPacket The incoming totem-destroyed packet.
 */
void SpellHandlers::HandleTotemDestroyed(WorldSession& session, WorldPacket& recvPacket)
{
    uint8 slotId;

    recvPacket >> slotId >> Unused<uint64>();

    // ignore for remote control state
    if (!session.GetPlayer()->IsSelfMover())
    {
        return;
    }

    if (int(slotId) >= MAX_TOTEM_SLOT)
    {
        return;
    }

    if (Totem* totem = session.GetPlayer()->GetTotem(TotemSlot(slotId)))
    {
        totem->UnSummon();
    }
}

/**
 * @brief Handles use of the player's self-resurrection spell.
 *
 * @param recv_data The unused incoming packet.
 */
void SpellHandlers::HandleSelfRes(WorldSession& session, WorldPacket& /*recv_data*/)
{
    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "WORLD: CMSG_SELF_RES");                  // empty opcode

    if (session.GetPlayer()->Auras().HasAuraType(SPELL_AURA_PREVENT_RESURRECTION))
    {
        return;
    }

    if (session.GetPlayer()->GetUInt32Value(PLAYER_SELF_RES_SPELL))
    {
        SpellEntry const* spellInfo = sSpellStore.LookupEntry(session.GetPlayer()->GetUInt32Value(PLAYER_SELF_RES_SPELL));
        if (spellInfo)
        {
            // a Soulstone's self-resurrection is a combat resurrection; Reincarnation's is not
            if (spellInfo->ID == GetSoulstoneResurrectionSpell(20707))
            {
                Map& map = *session.GetPlayer()->GetMap();
                if (Spells::BattleResurrectionsSpent(map))
                {
                    return;
                }
                Spells::CountBattleResurrection(map);
            }
            session.GetPlayer()->CastSpell(session.GetPlayer(), spellInfo, false);
        }

        session.GetPlayer()->SetUInt32Value(PLAYER_SELF_RES_SPELL, 0);
    }
}

void SpellHandlers::HandleSpellClick(WorldSession& session, WorldPacket& recv_data)
{
    ObjectGuid guid;
    recv_data >> guid;

    // client prevent click and set different icon at combat state; however combat state is allowed for dungeons
    if (session.GetPlayer()->IsInCombat() && !session.GetPlayer()->GetMap()->IsDungeon())
    {
        return;
    }

    Creature* unit = session.GetPlayer()->GetMap()->GetAnyTypeCreature(guid);
    if (!unit || unit->IsInCombat())                        // client prevent click and set different icon at combat state
    {
        return;
    }

    SpellClickInfoMapBounds clickPair = sObjectMgr.GetSpellClickInfoMapBounds(unit->GetEntry());
    for (SpellClickInfoMap::const_iterator itr = clickPair.first; itr != clickPair.second; ++itr)
    {
        if (IsFitToRequirements(itr->second, session.GetPlayer(), unit))
        {
            if (sScriptHooks.OnNpcSpellClick(session.GetPlayer(), unit, itr->second.spellId))
            {
                return;
            }

            Unit* caster = (itr->second.castFlags & 0x1) ? (Unit*)session.GetPlayer() : (Unit*)unit;
            Unit* target = (itr->second.castFlags & 0x2) ? (Unit*)session.GetPlayer() : (Unit*)unit;

            if (itr->second.spellId)
            {
                caster->CastSpell(target, itr->second.spellId, true);
            }
            else
            {
                sLog.outError("SpellHandlers::HandleSpellClick: npc_spell_click with entry %u has 0 in spell_id. Not handled custom case?", unit->GetEntry());
            }
        }
    }
}

void SpellHandlers::HandleGetMirrorImageData(WorldSession& session, WorldPacket& recv_data)
{
    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "WORLD: CMSG_GET_MIRRORIMAGE_DATA");

    ObjectGuid guid;
    uint32 displayId;
    recv_data >> guid >> displayId;

    Creature* pCreature = session.GetPlayer()->GetMap()->GetAnyTypeCreature(guid);

    if (!pCreature)
    {
        return;
    }

    UnitAuras::AuraList const& images = pCreature->Auras().GetAurasByType(SPELL_AURA_MIRROR_IMAGE);

    if (images.empty())
    {
        return;
    }

    Unit* pCaster = images.front()->GetCaster();

    WorldPacket data(SMSG_MIRRORIMAGE_DATA, 68);

    data << guid;
    data << (uint32)pCreature->GetDisplayId();

    data << (uint8)pCreature->getRace();
    data << (uint8)pCreature->getGender();
    data << (uint8)pCreature->getClass();

    Player* pPlayer = pCaster ? pCaster->ToPlayer() : NULL;
    if (pPlayer)
    {
        // skin, face, hair, haircolor
        data << (uint8)pPlayer->GetByteValue(PLAYER_BYTES, 0);
        data << (uint8)pPlayer->GetByteValue(PLAYER_BYTES, 1);
        data << (uint8)pPlayer->GetByteValue(PLAYER_BYTES, 2);
        data << (uint8)pPlayer->GetByteValue(PLAYER_BYTES, 3);

        // facial hair
        data << (uint8)pPlayer->GetByteValue(PLAYER_BYTES_2, 0);

        // guild guid
        data << pPlayer->GetGuildGuid();

        if (pPlayer->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_HIDE_HELM))
        {
            data << (uint32)0;
        }
        else
        {
            data << (uint32)pPlayer->GetInventoryMgr().GetItemDisplayIdInSlot(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD);
        }

        data << (uint32)pPlayer->GetInventoryMgr().GetItemDisplayIdInSlot(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_SHOULDERS);
        data << (uint32)pPlayer->GetInventoryMgr().GetItemDisplayIdInSlot(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_BODY);
        data << (uint32)pPlayer->GetInventoryMgr().GetItemDisplayIdInSlot(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST);
        data << (uint32)pPlayer->GetInventoryMgr().GetItemDisplayIdInSlot(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_WAIST);
        data << (uint32)pPlayer->GetInventoryMgr().GetItemDisplayIdInSlot(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_LEGS);
        data << (uint32)pPlayer->GetInventoryMgr().GetItemDisplayIdInSlot(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FEET);
        data << (uint32)pPlayer->GetInventoryMgr().GetItemDisplayIdInSlot(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_WRISTS);
        data << (uint32)pPlayer->GetInventoryMgr().GetItemDisplayIdInSlot(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HANDS);

        if (pPlayer->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_HIDE_CLOAK))
        {
            data << (uint32)0;
        }
        else
        {
            data << (uint32)pPlayer->GetInventoryMgr().GetItemDisplayIdInSlot(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_BACK);
        }

        data << (uint32)pPlayer->GetInventoryMgr().GetItemDisplayIdInSlot(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TABARD);
    }
    else
    {
        // pCaster may have been NULL (usually not expected, but may happen at disconnect, etc)
        // OR
        // pCaster is not player, data is taken from CreatureDisplayInfoExtraEntry by model already
        data << (uint8)0;
        data << (uint8)0;
        data << (uint8)0;
        data << (uint8)0;

        data << (uint8)0;

        data << ObjectGuid();

        for (int i = 0; i < 11; ++i)
        {
            data << (uint32)0;
        }
    }

    session.SendPacket(&data);
}

void SpellHandlers::HandleRequestCategoryCooldowns(WorldSession& session, WorldPacket& /*recv_data*/)
{
    // per spell category the milliseconds the player's auras take off its cooldown (their amounts are negative)
    std::map<uint32, int32> reductions;
    for (Aura const* aura : session.GetPlayer()->Auras().GetAurasByType(SPELL_AURA_MOD_SPELL_CATEGORY_COOLDOWN))
    {
        reductions[aura->GetModifier()->m_miscvalue] -= aura->GetModifier()->m_amount;
    }

    WorldPacket data;
    BuildCategoryCooldownPacket(data, reductions);
    session.SendPacket(&data);
}
