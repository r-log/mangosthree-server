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

/// Tests of Hand of Gul'dan's files: demonology/HandOfGuldan.cpp (the meteor's AI name and Aura of Foreboding's
/// leaves), demonology/CurseOfGuldan.cpp (the nine crit chance rows and the curse's bonus) and demonology/Cremation.cpp
/// (the dummy-effect row of 89603). The curse's crit chance is run through the registry on bare units: a demon whose
/// owner is a warlock player (a bare player, flagged in world and registered so that a guid lookup finds it) at a victim
/// that holds the curse. What the meteor does at its landing, and the refresh of Immolate, need a world: scenarios 1344
/// and 1345 record them.

#include "support/TestHarness.h"
#include "Auth/BigNumber.h"
#include "spells/classes/warlock/demonology/Cremation.h"
#include "spells/classes/warlock/demonology/CurseOfGuldan.h"
#include "spells/classes/warlock/demonology/HandOfGuldan.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "ai/CreatureAI.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "session/WorldSession.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace
{
    // The nine abilities of the warlock's demons the curse's crit reaches: Firebolt, Torment, Whiplash, Lash of Pain,
    // Pursuit, Legion Strike, Shadow Bite, Doom Bolt and Felstorm's tick.
    uint32 const ABILITIES[] = { 3110, 3716, 6360, 7814, 30153, 30213, 54049, 85692, 89753 };
    uint32 const LEGION_STRIKE = 30213;
    uint32 const FIREBOLT = 3110;
    uint32 const FROSTBOLT = 116;

    uint32 const CURSE_OF_GULDAN = 86000;
    uint32 const CREMATION_SCRIPT = 89603;
    uint32 const METEOR_CREATURE = 46157;

    // The spell row the curse's holder is made from: the curse's own first effect (an aura of 10 base points on a dummy
    // aura), under an id of the tests' own, which the client's data does not hold; the holder is filed under the curse's
    // id in the victim's holder map.
    uint32 const CURSE_ROW = 3086000;
    int32 const CURSE_POINTS = 10;

    // The guid parts of the units the tests stand a victim and a demon up as.
    uint32 const VICTIM_ENTRY = 50249;
    uint32 const VICTIM_COUNTER = 600051;
    uint32 const DEMON_ENTRY = 17252;
    uint32 const DEMON_COUNTER = 600052;
    uint32 const WARLOCK_LOW = 600053;
    uint32 const PRIEST_LOW = 600054;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature() : Creature(CREATURE_SUBTYPE_GENERIC)
            {
                _InitValues();
            }

            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
            }

            // The unit of `guid` made his owner.
            void BeOwnedBy(ObjectGuid guid)
            {
                SetGuidValue(UNIT_FIELD_SUMMONEDBY, guid);
            }

            // Puts `holder` in the holder map under `spellId`, as UnitAuras::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    // A player of the class `classId` and the low guid `guidLow`; once it arrives it is flagged in world and registered, so
    // that a guid lookup finds it, until it leaves.
    class BarePlayer : public Player
    {
        public:
            BarePlayer(WorldSession& session, uint32 guidLow, uint8 classId) : Player(&session), m_arrived(false)
            {
                Object::_Create(guidLow, 0, HIGHGUID_PLAYER);
                SetByteValue(UNIT_FIELD_BYTES_0, 1, classId);
            }

            ~BarePlayer()
            {
                Leave();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            void Arrive()
            {
                Object::AddToWorld();
                sPlayerRegistry.Add(this);
                m_arrived = true;
            }

            void Leave()
            {
                if (m_arrived)
                {
                    sPlayerRegistry.Remove(this);
                    Object::RemoveFromWorld();
                    m_arrived = false;
                }
            }

        private:
            bool m_arrived;
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    // A Spell.dbc row with only its id; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    // The curse's mock spell: one effect, a dummy aura of CURSE_POINTS, put in the spell store once for the rest of the run
    // under CURSE_ROW; no other test reads it.
    SpellEntry const* StoreCurse()
    {
        static ServerSpell spell;
        static bool stored = false;
        if (!stored)
        {
            stored = true;
            spell.Entry().ID = CURSE_ROW;
            spell.effect.SpellID = CURSE_ROW;
            spell.effect.EffectIndex = EFFECT_INDEX_0;
            spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
            spell.effect.EffectAura = SPELL_AURA_DUMMY;
            spell.effect.EffectBasePoints = CURSE_POINTS;
            spell.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
            sSpellStore.SetEntry(CURSE_ROW, &spell.Entry());
            AddSpellEffectEntry(&spell.effect);
        }
        return &spell.Entry();
    }

    // The holder of the curse on `victim`, filed under the curse's id: one dummy aura of CURSE_POINTS, made through the
    // constructor with the victim as its caster. It is deleted when the object goes, before the victim.
    class CurseHolder
    {
        public:
            explicit CurseHolder(BareCreature& victim)
            {
                SpellEntry const* spell = StoreCurse();
                m_holder = new SpellAuraHolder(spell, &victim, NULL, NULL, NULL);
                int32 basePoints = CURSE_POINTS;
                m_holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &basePoints, m_holder, &victim), EFFECT_INDEX_0);
                victim.HoldAura(CURSE_OF_GULDAN, *m_holder);
            }

            ~CurseHolder()
            {
                delete m_holder;
            }

            SpellAuraHolder& Holder() { return *m_holder; }

        private:
            SpellAuraHolder* m_holder;
    };

    // The crit chance the registry's row of `spellId` leaves for `caster`'s cast at `victim`, from `base` percent.
    float CritChanceOf(uint32 spellId, BareCreature& caster, BareCreature& victim, float base)
    {
        SpellRowStorage row;
        float chance = base;
        CritChanceContext ctx(caster, victim, SpellRow(row, spellId), SPELL_DIRECT_DAMAGE, chance);
        CHECK(SpellHandlerRegistry::Game().Dispatch<CritChanceHook>(spellId, ctx).IsContinue());
        return chance;
    }

    // Two floats a hair apart count as one.
    bool Near(float a, float b)
    {
        float const diff = a > b ? a - b : b - a;
        return diff < 0.00001f;
    }
}

TEST(WarlockHandOfGuldan_TheCursesBonusIsItsAmountForADemonOfAWarlockAtAVictimThatHoldsIt)
{
    CHECK_EQ(Warlock::CurseOfGuldanBonus(true, true, 10), int32(10));
    CHECK_EQ(Warlock::CurseOfGuldanBonus(false, true, 10), int32(0));
    CHECK_EQ(Warlock::CurseOfGuldanBonus(true, false, 10), int32(0));
    CHECK_EQ(Warlock::CurseOfGuldanBonus(false, false, 10), int32(0));
    CHECK_EQ(Warlock::CurseOfGuldanBonus(true, true, 0), int32(0));
}

TEST(WarlockHandOfGuldan_AuraOfForebodingsSpellsAreTheRootAndTheStunOfItsRank)
{
    uint32 root = 1;
    uint32 stun = 1;

    // Rank 1 (89604): 2 s, rank 2 (89605): 3 s; nothing for no rank and for a rank the talent does not have.
    Warlock::ForebodingSpells(1, root, stun);
    CHECK_EQ(root, uint32(93974));
    CHECK_EQ(stun, uint32(93975));
    Warlock::ForebodingSpells(2, root, stun);
    CHECK_EQ(root, uint32(93987));
    CHECK_EQ(stun, uint32(93986));
    Warlock::ForebodingSpells(0, root, stun);
    CHECK_EQ(root, uint32(0));
    CHECK_EQ(stun, uint32(0));
    root = 1;
    stun = 1;
    Warlock::ForebodingSpells(3, root, stun);
    CHECK_EQ(root, uint32(0));
    CHECK_EQ(stun, uint32(0));
}

TEST(WarlockHandOfGuldan_AuraOfForebodingsRankIsTheHighestHeld)
{
    CHECK_EQ(Warlock::ForebodingRank(false, false), uint32(0));
    CHECK_EQ(Warlock::ForebodingRank(true, false), uint32(1));
    CHECK_EQ(Warlock::ForebodingRank(false, true), uint32(2));
    CHECK_EQ(Warlock::ForebodingRank(true, true), uint32(2));
}

TEST(WarlockHandOfGuldan_CremationRefreshesWhenTheVictimHoldsTheCastersImmolate)
{
    CHECK(Warlock::CremationRefreshes(true));
    CHECK(!Warlock::CremationRefreshes(false));
}

TEST(WarlockHandOfGuldan_TheFilesHoldTheirRowsInTheGame)
{
    // Curse of Gul'dan: nine crit chance rows; Cremation: one dummy-effect row; the meteor's file: none, the AI by name.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterCurseOfGuldan(registry), uint32(9));
    CHECK_EQ(Warlock::RegisterCremation(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterHandOfGuldan(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(10));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CritChanceHook::Key), std::size_t(9));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : ABILITIES)
    {
        CHECK(registry.Find<CritChanceHook>(spellId) != NULL);
        CHECK(game.Find<CritChanceHook>(spellId) == registry.Find<CritChanceHook>(spellId));
    }
    CHECK(registry.Find<DummyEffectHook>(CREMATION_SCRIPT) != NULL);
    CHECK(game.Find<DummyEffectHook>(CREMATION_SCRIPT) == registry.Find<DummyEffectHook>(CREMATION_SCRIPT));

    // Hand of Gul'dan itself, the curse, the meteor's summon and the casts of the talents hold none of these rows, and no
    // other spell holds a crit chance row of these files (Frostbolt's is the Mage's).
    CHECK(game.Find<CritChanceHook>(71521) == NULL);
    CHECK(game.Find<CritChanceHook>(CURSE_OF_GULDAN) == NULL);
    CHECK(game.Find<CritChanceHook>(86041) == NULL);
    CHECK(registry.Find<CritChanceHook>(FROSTBOLT) == NULL);
    CHECK(game.Find<DummyEffectHook>(71521) == NULL);
    CHECK(game.Find<DummyEffectHook>(85103) == NULL);
    CHECK(game.Find<DummyEffectHook>(85104) == NULL);
}

TEST(WarlockHandOfGuldan_TheMeteorsAIIsRegisteredByNameAndFitsOnlyItsCreature)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterHandOfGuldan(registry), uint32(0));
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    CHECK(ais.HasItem("HandOfGuldanAI"));

    // A second registration adds nothing.
    std::size_t const known = ais.GetRegisteredItems().size();
    SpellHandlerRegistry again;
    CHECK_EQ(Warlock::RegisterHandOfGuldan(again), uint32(0));
    CHECK_EQ(ais.GetRegisteredItems().size(), known);

    // The meteor (46157) is its creature; no other creature is: the Felguard, the Infernal, a Camel.
    CHECK_EQ(Warlock::MeteorAIPermit(METEOR_CREATURE), int(PERMIT_BASE_SPECIAL));
    CHECK_EQ(Warlock::MeteorAIPermit(DEMON_ENTRY), int(PERMIT_BASE_NO));
    CHECK_EQ(Warlock::MeteorAIPermit(89), int(PERMIT_BASE_NO));
    CHECK_EQ(Warlock::MeteorAIPermit(VICTIM_ENTRY), int(PERMIT_BASE_NO));
    CHECK_EQ(Warlock::MeteorAIPermit(0), int(PERMIT_BASE_NO));
}

TEST(WarlockHandOfGuldan_AWarlocksDemonsCritChanceRisesByTheCursesAmountAtAVictimThatHoldsIt)
{
    WorldSession warlockSession(1, "guldan", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    WorldSession priestSession(2, "guldan", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    BarePlayer warlock(warlockSession, WARLOCK_LOW, CLASS_WARLOCK);
    BarePlayer priest(priestSession, PRIEST_LOW, CLASS_PRIEST);
    warlock.Arrive();
    priest.Arrive();

    BareCreature victim;
    victim.Be(VICTIM_ENTRY, VICTIM_COUNTER);
    BareCreature demon;
    demon.Be(DEMON_ENTRY, DEMON_COUNTER);
    demon.BeOwnedBy(warlock.GetObjectGuid());

    // The victim holds none: each of the nine abilities leaves the chance as it was.
    for (uint32 spellId : ABILITIES)
    {
        CHECK(Near(CritChanceOf(spellId, demon, victim, 7.5f), 7.5f));
    }

    // It holds the curse (one dummy aura of 10): each of them, the melee-class Legion Strike and Felstorm's tick and the
    // magic-class Firebolt among them, raises the chance by 10; a spell the files hold no row of is not raised.
    CurseHolder curse(victim);
    REQUIRE(AuraHandle(curse.Holder()).Amount(EFFECT_INDEX_0) == CURSE_POINTS);
    for (uint32 spellId : ABILITIES)
    {
        CHECK(Near(CritChanceOf(spellId, demon, victim, 7.5f), 17.5f));
    }
    CHECK(Near(CritChanceOf(LEGION_STRIKE, demon, victim, 0.0f), 10.0f));
    CHECK(Near(CritChanceOf(FIREBOLT, demon, victim, 0.0f), 10.0f));
    CHECK(Near(CritChanceOf(FROSTBOLT, demon, victim, 7.5f), 7.5f));

    // The curse of any caster counts: the holder here was made with the victim as its caster, not the warlock.
    // A demon of a priest, a unit with no owner and a unit whose owner is not found take none.
    BareCreature priestsPet;
    priestsPet.Be(DEMON_ENTRY, DEMON_COUNTER + 1);
    priestsPet.BeOwnedBy(priest.GetObjectGuid());
    CHECK(Near(CritChanceOf(LEGION_STRIKE, priestsPet, victim, 7.5f), 7.5f));
    BareCreature wild;
    wild.Be(DEMON_ENTRY, DEMON_COUNTER + 2);
    CHECK(Near(CritChanceOf(LEGION_STRIKE, wild, victim, 7.5f), 7.5f));
    BareCreature lost;
    lost.Be(DEMON_ENTRY, DEMON_COUNTER + 3);
    lost.BeOwnedBy(ObjectGuid(HIGHGUID_UNIT, VICTIM_ENTRY, VICTIM_COUNTER + 1));
    CHECK(Near(CritChanceOf(LEGION_STRIKE, lost, victim, 7.5f), 7.5f));
}
