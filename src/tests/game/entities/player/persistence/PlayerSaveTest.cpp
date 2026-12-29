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

/// A damage over time keeps its amount from before the bonuses through a save and a load, of a player and of a pet.

#include "support/TestHarness.h"
#include "support/FakeDatabase.h"
#include "Database/DatabaseEnv.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Pet.h"
#include "entities/player/Player.h"
#include "entities/unit/CharmInfo.h"
#include "entities/player/pets/PlayerPetCache.h"
#include "entities/unit/UnitAuras.h"
#include "persistence/characters/CharacterRepository.h"
#include "session/WorldSession.h"
#include "session/packets/PlayerPacketSinks.h"
#include "spells/auras/SpellAuras.h"

#include <string>
#include <vector>

namespace
{
    uint32 const kLoadedDotSpell = 94871;
    uint32 const kPetNumber = 42;

    /// The fakes on the global character database, asynchronous writes on.
    struct Db
    {
        FakeConnection query;
        FakeConnection async;
        SqlResultQueue results;
        AttachedFakes attached;

        Db() : query(CharacterDatabase), async(CharacterDatabase),
            attached(CharacterDatabase, &query, &async, &results, /*asyncWrites*/ true)
        {
        }

        /// The one write that inserts into `table`, or nothing.
        std::string Insert(std::string const& table)
        {
            CharacterDatabase.ExecuteQueuedForTest();
            for (std::string const& line : async.executed)
            {
                if (line.find("INSERT INTO `" + table + "`") == 0)
                {
                    return line;
                }
            }
            return std::string();
        }
    };

    bool EndsWith(std::string const& text, std::string const& suffix)
    {
        return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
    }

    /// A pet with its update fields and charm info, and no world, map, template, owner or AI.
    class BarePet : public Pet
    {
        public:
            BarePet()
            {
                _InitValues();
                Object::_Create(7, kPetNumber, HIGHGUID_PET);
                InitCharmInfo(this)->SetPetNumber(kPetNumber, false);
            }

            ~BarePet()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    /// A player with its update fields and its session's callbacks, on a session with no socket, in no world.
    class BarePlayer : public Player
    {
        public:
            using Player::_LoadAuras;
            using Player::_SaveAuras;

            explicit BarePlayer(WorldSession& session) : Player(&session)
            {
                InstallPlayerPacketSinks(*this);
                Object::_Create(1, 0, HIGHGUID_PLAYER);
            }

            ~BarePlayer()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    /// 15 s of damage every 3 s.
    SpellEntry const* StoreLoadedDot()
    {
        static ServerSpell spell;
        static SpellDurationEntry duration;
        if (spell.Entry().ID != kLoadedDotSpell)
        {
            duration.ID = kLoadedDotSpell;
            duration.Duration[0] = 15000;
            duration.Duration[1] = 0;
            duration.Duration[2] = 15000;
            sSpellDurationStore.SetEntry(kLoadedDotSpell, &duration);
            spell.Entry().ID = kLoadedDotSpell;
            spell.Entry().DurationIndex = kLoadedDotSpell;
            spell.effect.SpellID = kLoadedDotSpell;
            spell.effect.EffectIndex = EFFECT_INDEX_0;
            spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
            spell.effect.EffectAura = SPELL_AURA_PERIODIC_DAMAGE;
            spell.effect.EffectAuraPeriod = 3000;
            spell.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
            sSpellStore.SetEntry(kLoadedDotSpell, &spell.Entry());
            AddSpellEffectEntry(&spell.effect);
        }
        return &spell.Entry();
    }

    /// Puts the damage over time on `unit` as it stands mid-fight: a tick of 500 that was 400 before the bonuses.
    void HoldDot(Unit& unit)
    {
        SpellEntry const* spell = StoreLoadedDot();
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &unit, NULL, NULL, NULL);
        int32 basePoints = 500;
        Aura* dot = CreateAura(spell, EFFECT_INDEX_0, &basePoints, holder, &unit);
        holder->AddAura(dot, EFFECT_INDEX_0);
        holder->SetAuraMaxDuration(15000);
        holder->SetAuraDuration(12000);
        dot->SetLoadedState(500, 3000, 400);
        unit.Auras().AddHolder(kLoadedDotSpell, holder);
    }

    Aura* HeldDot(Unit& unit)
    {
        UnitAuras::SpellAuraHolderBounds const bounds = unit.Auras().GetSpellAuraHolderBounds(kLoadedDotSpell);
        return bounds.first == bounds.second ? NULL : bounds.first->second->GetAuraByEffectIndex(EFFECT_INDEX_0);
    }
}

// The pet's own damage over time: its caster is found at the load, so only the loading pet keeps the bonuses from
// being taken a second time.
TEST(LoadedDot_APetsAmountBeforeTheBonusesGoesThroughASaveAndALoad)
{
    Db db;
    PlayerPetCache cache;
    {
        BarePet pet;
        HoldDot(pet);
        pet._SaveAuras(cache);
    }
    CHECK(EndsWith(db.Insert("pet_aura"), "'1', '400', '-1', '-1')"));

    BarePet pet;
    pet._LoadAuras(0, cache);
    CHECK(!pet.IsLoading());
    Aura* dot = HeldDot(pet);
    REQUIRE(dot != NULL);
    CHECK_EQ(dot->GetModifier()->m_amount, int32(500));
    CHECK_EQ(dot->GetTickAmountBeforeDone(), int32(400));
}

TEST(LoadedDot_APlayersAmountBeforeTheBonusesGoesThroughASaveAndALoad)
{
    Db db;
    WorldSession session(1, "loaded dot", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    {
        BarePlayer player(session);
        HoldDot(player);
        player._SaveAuras();
    }
    CHECK(EndsWith(db.Insert("character_aura"), "'1', '400', '-1', '-1')"));

    LoginAuraRow row;
    row.spell = StoreLoadedDot()->ID;
    row.stackCount = 1;
    row.basePoints[0] = 500;
    row.periodicTime[0] = 3000;
    row.maxDuration = 15000;
    row.remainTime = 12000;
    row.effIndexMask = 1;
    row.amountBeforeBonus[0] = 400;

    BarePlayer player(session);
    player._LoadAuras(std::vector<LoginAuraRow>(1, row), 0);
    Aura* dot = HeldDot(player);
    REQUIRE(dot != NULL);
    CHECK_EQ(dot->GetTickAmountBeforeDone(), int32(400));
}
