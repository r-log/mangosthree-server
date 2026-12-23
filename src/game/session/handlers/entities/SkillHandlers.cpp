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

#include "session/handlers/entities/SkillHandlers.h"

#include "Platform/Define.h"
#include "data/dbc/DBCStores.h"
#include "Opcodes.h"
#include "Log/Log.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/player/Player.h"
#include "entities/player/talents/PrimaryTalentTree.h"
#include "WorldPacket.h"
#include "session/WorldSession.h"
#include "entities/player/talents/TalentMgr.h"

/**
 * @brief Handle talent learning (CMSG_LEARN_TALENT)
 * @param recv_data World packet containing talent_id and requested_rank
 *
 * Player spends talent points to learn or upgrade a talent.
 * Packet data:
 * - talent_id: ID from Talent.dbc
 * - requested_rank: Rank to learn (0-based)
 *
 * Validation and point deduction handled by Player::LearnTalent().
 * If player has an active pet, owner talent auras are recast on it.
 */
void SkillHandlers::HandleLearnTalent(WorldSession& session, WorldPacket& recv_data)
{
    DEBUG_LOG("CMSG_LEARN_TALENT");

    uint32 talent_id, requested_rank;
    recv_data >> talent_id >> requested_rank;

    if (session.GetPlayer()->LearnTalent(talent_id, requested_rank))
    {
        session.GetPlayer()->SendTalentsInfoData(false);
    }
    else
        sLog.outError("SkillHandlers::HandleLearnTalent: learn talent %u rank %u failed for %s (account %u)", talent_id, requested_rank, session.GetPlayerName(), session.GetAccountId());

    // if player has a pet, update owner talent auras
    if (session.GetPlayer()->GetPet())
    {
        session.GetPlayer()->GetPet()->CastOwnerTalentAuras();
    }
}

/**
 * @brief Handle the choice of a primary talent tree (CMSG_SET_PRIMARY_TALENT_TREE)
 * @param recv_data World packet containing the tree's order index
 *
 * The client's SetPrimaryTalentTree sends one uint32, n - 1 for the tree n (1..3) it chose: the
 * tree's OrderIndex in TalentTab.dbc. The tree is applied by ChoosePrimaryTalentTree(), which
 * refuses an index out of range, a spec that already has a tree, no free talent point and a tree
 * of another class.
 */
void SkillHandlers::HandleSetPrimaryTalentTree(WorldSession& session, WorldPacket& recv_data)
{
    DEBUG_LOG("CMSG_SET_PRIMARY_TALENT_TREE");

    uint32 orderIndex;
    recv_data >> orderIndex;

    if (ChoosePrimaryTalentTree(*session.GetPlayer(), orderIndex))
    {
        session.GetPlayer()->SendTalentsInfoData(false);
    }
    else
        sLog.outError("SkillHandlers::HandleSetPrimaryTalentTree: tree %u refused for %s (account %u)", orderIndex, session.GetPlayerName(), session.GetAccountId());
}

void SkillHandlers::HandleLearnPreviewTalents(WorldSession& session, WorldPacket& recvPacket)
{
    DEBUG_LOG("CMSG_LEARN_TALENT_GROUP");

    int32 tabPage;
    uint32 talentsCount;
    recvPacket >> tabPage;    // talent tree

    // prevent cheating (selecting new tree with points already in another)
    if (tabPage >= 0)   // -1 if player already has specialization
    {
        if (TalentTabEntry const* talentTabEntry = sTalentTabStore.LookupEntry(session.GetPlayer()->GetTalentMgr().PrimaryTree(session.GetPlayer()->GetTalentMgr().ActiveSpec())))
        {
            if (talentTabEntry->OrderIndex != uint32(tabPage))
            {
                recvPacket.rfinish();
                sLog.outError("SkillHandlers::HandleLearnPreviewTalents: tabPage != talent tabPage for %s (account %u)", session.GetPlayerName(), session.GetAccountId());
                return;
            }
        }
    }

    // the tree chosen in the talent preview, before the talents that go with it
    if (tabPage >= 0 && !session.GetPlayer()->GetTalentMgr().PrimaryTree(session.GetPlayer()->GetTalentMgr().ActiveSpec()))
    {
        if (!ChoosePrimaryTalentTree(*session.GetPlayer(), uint32(tabPage)))
        {
            recvPacket.rfinish();
            sLog.outError("SkillHandlers::HandleLearnPreviewTalents: tree %d refused for %s (account %u)", tabPage, session.GetPlayerName(), session.GetAccountId());
            return;
        }
    }

    recvPacket >> talentsCount;

    uint32 talentId, talentRank;

    for (uint32 i = 0; i < talentsCount; ++i)
    {
        recvPacket >> talentId >> talentRank;

        if (!session.GetPlayer()->LearnTalent(talentId, talentRank))
        {
            recvPacket.rfinish();
            sLog.outError("SkillHandlers::HandleLearnPreviewTalents: learn talent %u rank %u tab %u failed for %s (account %u)", talentId, talentRank, tabPage, session.GetPlayerName(), session.GetAccountId());
            break;
        }
    }

    session.GetPlayer()->SendTalentsInfoData(false);

    // if player has a pet, update owner talent auras
    if (session.GetPlayer()->GetPet())
    {
        session.GetPlayer()->GetPet()->CastOwnerTalentAuras();
    }
}

/**
 * @brief Handle talent wipe confirmation (MSG_TALENT_WIPE_CONFIRM)
 * @param recv_data World packet containing trainer GUID
 *
 * Player confirms talent reset at a class trainer. Requirements:
 * - Target must be a trainer NPC
 * - NPC can train and reset talents for player's class
 * - Costs money (handled by resetTalents())
 *
 * Visual effect (spell 14867) is cast by the trainer on the player.
 * Pet talent auras are recast if player has an active pet.
 *
 * @note Player cannot be feign death during the interaction
 */
void SkillHandlers::HandleTalentWipeConfirm(WorldSession& session, WorldPacket& recv_data)
{
    DETAIL_LOG("MSG_TALENT_WIPE_CONFIRM");
    ObjectGuid guid;
    recv_data >> guid;

    Creature* unit = session.GetPlayer()->GetNPCIfCanInteractWith(guid, UNIT_NPC_FLAG_TRAINER);
    if (!unit)
    {
        DEBUG_LOG("WORLD: HandleTalentWipeConfirm - %s not found or you can't interact with him.", guid.GetString().c_str());
        return;
    }

    if (!unit->CanTrainAndResetTalentsOf(session.GetPlayer()))
    {
        return;
    }

    if (!(session.GetPlayer()->resetTalents()))
    {
        WorldPacket data(MSG_TALENT_WIPE_CONFIRM, 8 + 4);   // No talents to reset
        data << uint64(0);
        data << uint32(0);
        session.SendPacket(&data);
        return;
    }

    session.GetPlayer()->SendTalentsInfoData(false);
    unit->CastSpell(session.GetPlayer(), 14867, true);                  // spell: "Untalent Visual Effect"
    if (session.GetPlayer()->GetPet())
    {
        session.GetPlayer()->GetPet()->CastOwnerTalentAuras();
    }
}

/**
 * @brief Handle skill unlearning (CMSG_UNLEARN_SKILL)
 * @param recv_data World packet containing skill_id
 *
 * Player abandons a profession or secondary skill.
 * Sets skill level and maximum to 0, effectively removing it.
 *
 * @warning This action is permanent and removes all skill progress
 * @note Does not refund any costs or recipe purchases
 */
void SkillHandlers::HandleUnlearnSkill(WorldSession& session, WorldPacket& recv_data)
{
    uint32 skill_id;
    recv_data >> skill_id;
    session.GetPlayer()->SetSkill(skill_id, 0, 0);
}

uint32 SpecializationSpellOfIndex(uint32 index)
{
    constexpr uint32 specializationSpells[] = { 20219, 20222, 28677, 28675, 28672 };
    return index < countof(specializationSpells) ? specializationSpells[index] : 0;
}

/**
 * @brief Handle a profession specialization unlearned from the spellbook (CMSG_UNLEARN_SPECIALIZATION)
 * @param recv_data World packet containing the specialization's index in the client's table
 *
 * Removes the specialization spell the index names when the player knows it; the profession skill
 * and its recipes stay, and nothing is charged.
 */
void SkillHandlers::HandleUnlearnSpecialization(WorldSession& session, WorldPacket& recv_data)
{
    uint32 index;
    recv_data >> index;

    uint32 spellId = SpecializationSpellOfIndex(index);
    Player* player = session.GetPlayer();
    if (!spellId || !player->HasSpell(spellId))
    {
        return;
    }

    player->removeSpell(spellId);
}
