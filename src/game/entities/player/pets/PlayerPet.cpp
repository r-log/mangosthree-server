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

#include "entities/player/Player.h"
#include "data/records/Language.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "entities/player/spells/PlayerSpellNotices.h"
#include "entities/object/UpdateMask.h"
#include "data/world/QuestDef.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Pet.h"
#include "maps/Map.h"
#include "Utilities/Util.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DB2Stores.h"
#include "entities/creature/Vehicle.h"
#include "data/world/DisableMgr.h"
#include "PetMgr.h"
#include "entities/player/pets/PlayerPetCache.h"
#include "entities/unit/SummonedPets.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/unit/CharmInfo.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellAuraDefines.h"

#include <cmath>
#include <vector>

/// Whether he may tame exotic beasts: a game master, or a hunter with the aura of Beast Mastery.
bool Player::CanTameExoticPets() const
{
    return isGameMaster() || Auras().HasAuraType(SPELL_AURA_ALLOW_TAME_PET_TYPE);
}

/**
 * @brief Sends the controlled pet's spell bar and cooldown state to the client.
 *
 * With no pet, the bar sent is that of the first guardian the player commands (Feral Spirit's wolves: Pet::IsCommanded);
 * when he commands none, the bar is removed only for `clearWhenNone` (a commanded guardian's Unsummon), so a bar never
 * outlives its guardians and a new pet's learns before Player::SetPet send nothing. While he holds a charm or a vehicle
 * seat the client's bar is that unit's (its end sends its removal): nothing is sent over it.
 *
 * @param clearWhenNone Whether the bar is removed when he has no pet and commands no guardian.
 */
void Player::PetSpellInitialize(bool clearWhenNone)
{
    Pet* pet = GetPet();

    if (!pet)
    {
        if (!GetCharmGuid().IsEmpty())
        {
            return;
        }

        Map* map = GetMap();
        Pet* commanded = NULL;
        CallForAllControlledUnits([map, &commanded](Unit* guardian)
        {
            Pet* wolf = map ? map->GetPet(guardian->GetObjectGuid()) : NULL;
            if (!commanded && wolf && wolf->IsCommanded() && wolf->IsAlive())
            {
                commanded = wolf;
            }
        }, CONTROLLED_GUARDIANS);

        if (!commanded)
        {
            if (clearWhenNone)
            {
                RemovePetActionBar();
            }
            return;
        }
        pet = commanded;
    }

    DEBUG_LOG("Pet Spells Groups");

    sPlayerSpellNotices.PetSpellsShown(*this, *pet);
}

/**
 * @brief Sends the charmed unit's available actions and spells to the client.
 */
void Player::CharmSpellInitialize()
{
    Unit* charm = GetCharm();

    if (!charm)
    {
        return;
    }

    CharmInfo* charmInfo = charm->GetCharmInfo();
    if (!charmInfo)
    {
        sLog.outError("Player::CharmSpellInitialize(): the player's charm (GUID: %u TypeId: %u) has no charminfo!", charm->GetGUIDLow(), charm->GetTypeId());
        return;
    }

    uint8 addlist = 0;

    if (charm->GetTypeId() != TYPEID_PLAYER)
    {
        if (charm->GetCreatureType() == CREATURE_TYPE_DEMON && getClass() == CLASS_WARLOCK)
        {
            for (uint32 i = 0; i < CREATURE_MAX_SPELLS; ++i)
            {
                if (charmInfo->GetCharmSpell(i)->GetAction())
                {
                    ++addlist;
                }
            }
        }
    }

    sPlayerSpellNotices.CharmSpellsShown(*this, charm->GetObjectGuid(), charm->GetTypeId() == TYPEID_PLAYER, *charmInfo, addlist);
}

// ---------------------------------------------------------------------------------------------
// Decoupling D4k: the character's side of its pet-ownership state (pets/PetMgr).
//
// PetMgr holds the stable-slot count, the temporary-unsummon number and the pet rows, and the
// rules over them, and never sees the character or the pet. The functions below are the part of
// the old PetMgr bodies that reached the live pet: finding it (GetPet() can clear a dangling pet
// guid, so it is called once, where the old body called it), reading its facts, unsummoning it,
// and loading the pet a temporary unsummon put away. Each input is read with the old expression
// just before the one call into the manager; each pet-side action is a callback the manager calls
// where the old body acted. UnsummonPetIfAny touches no manager state: it is the old body,
// verbatim. RemovePet and RemovePetActionBar are Unit's.

namespace
{
    /// The owner's live pet as PetMgr sees it; with no pet out every field keeps its default.
    PetMgr::LivePet LivePetFacts(Pet* pet)
    {
        PetMgr::LivePet facts;
        if (pet)
        {
            facts.present = true;
            facts.controlled = pet->isControlled();
            facts.temporarySummoned = pet->isTemporarySummoned();
            facts.petNumber = pet->GetCharmInfo()->GetPetNumber();
        }
        return facts;
    }
}

void Player::UnsummonPetTemporaryIfAny()
{
    Pet* pet = GetPet();
    PetMgr::UnsummonSink const unsummon = [this, pet](PetSaveMode mode)
    {
        pet->Unsummon(mode, this);
    };

    m_petMgr->UnsummonTemporaryIfAny(LivePetFacts(pet), unsummon);
}

void Player::UnsummonPetIfAny()
{
    Pet* pet = GetPet();
    if (!pet)
    {
        return;
    }

    pet->Unsummon(PET_SAVE_NOT_IN_SLOT, this);
}

void Player::ResummonPetTemporaryUnSummonedIfAny()
{
    PetMgr::ResummonInputs inputs;
    inputs.needTemporaryUnsummon = IsPetNeedBeTemporaryUnsummoned();
    inputs.petGuidSet = bool(GetPetGuid());
    inputs.load = [this](uint32 petNumber)
    {
        Pet* NewPet = new Pet;
        if (!NewPet->LoadPetFromDB(this, 0, petNumber, true))
        {
            delete NewPet;
        }
    };

    m_petMgr->ResummonTemporaryUnsummonedIfAny(inputs);
}

/**
 * @brief Sends a pet taming failure reason to the client.
 *
 * @param reason The taming failure reason code.
 */
void Player::SendPetTameFailure(PetTameFailureReason reason)
{
    sPlayerSpellNotices.PetTameFailed(*this, reason);
}

PlayerPetCache& Player::GetPetCache()
{
    return m_petMgr->GetPetCache();
}

PlayerPetCache const& Player::GetPetCache() const
{
    return m_petMgr->GetPetCache();
}

void SummonedPets::Forget(Unit& owner, uint32 entry)
{
    Player* player = sPlayerRegistry.Find(owner.GetObjectGuid(), false);
    if (!player)
    {
        return;
    }

    Pet* out = player->IsInWorld() ? player->GetPet() : NULL;
    if (out && out->GetEntry() == entry)
    {
        out->Unsummon(PET_SAVE_AS_DELETED, player);
    }

    std::vector<uint32> saved;
    for (PlayerPetCache::RowMap::value_type const& row : player->GetPetCache().Rows())
    {
        if (row.second.entry == entry)
        {
            saved.push_back(row.first);
        }
    }
    // a pet number still noted for a resummon finds no row and is dropped by that resummon
    for (uint32 number : saved)
    {
        Pet::DeleteFromDB(number);
        player->GetPetCache().ErasePet(number);
    }
}
