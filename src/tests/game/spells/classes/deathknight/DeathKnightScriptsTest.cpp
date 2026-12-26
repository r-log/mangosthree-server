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

/// Tests of the death knight's class folder, spells/classes/deathknight: the list of its mechanic files, which
/// src/game/CMakeLists.txt writes at configure time, against the folder's files; DeathKnight::RegisterFiles, run on two
/// files the test makes in a mechanic file's shape, on spell ids no client data holds; and the rows of every listed
/// file, each registered once, each a line of goldens/spell_handler_keys.txt and a key of the game's table, none two
/// files'. These tests name no file and no count of the folder: a mechanic file a PR adds is in them as it lands, and
/// its own test file (a PR adds DeathKnight<Mechanic>Test.cpp under the spec folder, which src/tests' CMakeLists.txt
/// finds by its name) tests its bodies. The folder holds Scent of Blood's file (blood/ScentOfBlood.cpp) so far. Also
/// DeathKnight.cpp's own leaves: which spell is an off-hand strike, the held rank of a list and that rank's amount, a
/// landed melee attack, a hit that takes his health below a line and the gate in a script word. With them the table of
/// the auras that stand beside every aura of their icon.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/DeathKnight.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/StackingTables.h"
#include "data/dbc/DBCStructure.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace
{
    // The spell ids the test's two files register at the proc hook; no client data holds them. Both files register
    // the shared one.
    uint32 const kFirstFileSpell = 94311;
    uint32 const kSecondFileSpell = 94312;
    uint32 const kSharedSpell = 94313;

    SpellHandlerOutcome<SpellAuraProcResult> FirstFileProc(OnProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }

    SpellHandlerOutcome<SpellAuraProcResult> SecondFileProc(OnProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_FAILED);
    }

    // A mechanic file's registration: two rows by RegisterScript.
    uint32 RegisterFirstFile(SpellHandlerRegistry& registry)
    {
        RegisterScript<OnProcHook>(registry, kFirstFileSpell, &FirstFileProc);
        RegisterScript<OnProcHook>(registry, kSharedSpell, &FirstFileProc);
        return 2;
    }

    // A mechanic file's registration: two rows by RegisterRanks.
    uint32 RegisterSecondFile(SpellHandlerRegistry& registry)
    {
        uint32 const ids[] = { kSecondFileSpell, kSharedSpell };
        return RegisterRanks<OnProcHook>(registry, ids, &SecondFileProc);
    }

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A Spell.dbc row with only its AttributesEx3 set.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 attributesExC)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->AttributesExC = attributesExC;
        return *row;
    }

    // Puts a holder of `spellId` with no effect in `unit`'s holder map, the way an aura he holds stands there.
    void HoldAura(Unit& unit, uint32 spellId, HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        unit.Auras().GetSpellAuraHolderMap().insert(
            std::make_pair(spellId, reinterpret_cast<SpellAuraHolder*>(storage.bytes)));
    }

    // A spell of the test's own (no client row) with two dummy auras, standing for a talent's rank.
    uint32 const kTestRank = 94979;
    ServerSpell s_testRank;
    SpellEffectEntry s_testRankEffects[2];

    void StoreTestRank()
    {
        static bool stored = false;
        s_testRank.Entry().ID = kTestRank;
        sSpellStore.SetEntry(kTestRank, &s_testRank.Entry());
        if (stored)
        {
            return;
        }
        stored = true;
        for (int i = 0; i < 2; ++i)
        {
            s_testRankEffects[i] = SpellEffectEntry();
            s_testRankEffects[i].SpellID = kTestRank;
            s_testRankEffects[i].EffectIndex = SpellEffectIndex(i);
            s_testRankEffects[i].Effect = SPELL_EFFECT_APPLY_AURA;
            s_testRankEffects[i].EffectAura = SPELL_AURA_DUMMY;
            s_testRankEffects[i].ImplicitTarget_0 = TARGET_SELF;
            AddSpellEffectEntry(&s_testRankEffects[i]);
        }
    }
}

TEST(DeathKnightScripts_AnOffHandStrikeIsASpellThatAsksForAnOffHandWeapon)
{
    SpellRowStorage offStorage;
    CHECK(DeathKnight::IsOffHandStrike(SpellRow(offStorage, SPELL_ATTR_EX3_REQ_OFFHAND)));
    SpellRowStorage mainStorage;
    CHECK(!DeathKnight::IsOffHandStrike(SpellRow(mainStorage, 0)));
    SpellRowStorage otherStorage;
    CHECK(!DeathKnight::IsOffHandStrike(SpellRow(otherStorage, ~uint32(SPELL_ATTR_EX3_REQ_OFFHAND))));
}

TEST(DeathKnightScripts_TheHeldRankIsTheFirstOfTheListThatTheUnitHolds)
{
    BareCreature unit;
    CHECK_EQ(DeathKnight::HeldRank(unit, { kFirstFileSpell, kSecondFileSpell }), uint32(0));
    CHECK_EQ(DeathKnight::HeldRankAmount(unit, { kFirstFileSpell, kSecondFileSpell }, EFFECT_INDEX_0), int32(0));

    HolderStorage second;
    HoldAura(unit, kSecondFileSpell, second);
    CHECK_EQ(DeathKnight::HeldRank(unit, { kFirstFileSpell, kSecondFileSpell }), kSecondFileSpell);
    CHECK_EQ(DeathKnight::HeldRank(unit, { kFirstFileSpell }), uint32(0));

    HolderStorage first;
    HoldAura(unit, kFirstFileSpell, first);
    CHECK_EQ(DeathKnight::HeldRank(unit, { kFirstFileSpell, kSecondFileSpell }), kFirstFileSpell);
    CHECK_EQ(DeathKnight::HeldRank(unit, { kSecondFileSpell, kFirstFileSpell }), kSecondFileSpell);
    // a held rank with no effect at that index reads 0
    CHECK_EQ(DeathKnight::HeldRankAmount(unit, { kFirstFileSpell }, EFFECT_INDEX_1), int32(0));
}

TEST(DeathKnightScripts_TheHeldRanksAmountIsThatOfTheEffectAsked)
{
    BareCreature unit;
    StoreTestRank();
    SpellAuraHolder* holder = new SpellAuraHolder(&s_testRank.Entry(), &unit, NULL, NULL, NULL);
    int32 first = 30;
    int32 second = 45;
    holder->AddAura(CreateAura(&s_testRank.Entry(), EFFECT_INDEX_0, &first, holder, &unit), EFFECT_INDEX_0);
    holder->AddAura(CreateAura(&s_testRank.Entry(), EFFECT_INDEX_1, &second, holder, &unit), EFFECT_INDEX_1);
    unit.Auras().GetSpellAuraHolderMap().insert(std::make_pair(kTestRank, holder));

    // the rank that is not held is passed over
    CHECK_EQ(DeathKnight::HeldRankAmount(unit, { kFirstFileSpell, kTestRank }, EFFECT_INDEX_0), int32(30));
    CHECK_EQ(DeathKnight::HeldRankAmount(unit, { kFirstFileSpell, kTestRank }, EFFECT_INDEX_1), int32(45));
    CHECK_EQ(DeathKnight::HeldRankAmount(unit, { kTestRank }, EFFECT_INDEX_2), int32(0));

    unit.Auras().GetSpellAuraHolderMap().erase(kTestRank);
    delete holder;
    s_testRank.Entry().ID = 0;
    sSpellStore.SetEntry(kTestRank, NULL);
}

TEST(DeathKnightScripts_RegisterFilesRunsEachFileInTheListsOrder)
{
    // Each file's rows reach the table and what the files answer is summed: four rows, three keys, so a caller that
    // finds fewer keys than rows sees the key both files registered. That key keeps the body of the file listed
    // first, so the list's order decides it.
    std::vector<DeathKnight::ScriptFile> const files =
    {
        { "First", &RegisterFirstFile },
        { "Second", &RegisterSecondFile },
    };
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterFiles(registry, files), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));
    CHECK(registry.Find<OnProcHook>(kFirstFileSpell) == &FirstFileProc);
    CHECK(registry.Find<OnProcHook>(kSecondFileSpell) == &SecondFileProc);
    CHECK(registry.Find<OnProcHook>(kSharedSpell) == &FirstFileProc);

    std::vector<DeathKnight::ScriptFile> const reversed = { files[1], files[0] };
    SpellHandlerRegistry other;
    CHECK_EQ(DeathKnight::RegisterFiles(other, reversed), uint32(4));
    CHECK_EQ(other.Count(), std::size_t(3));
    CHECK(other.Find<OnProcHook>(kSharedSpell) == &SecondFileProc);

    // No file registers nothing.
    SpellHandlerRegistry none;
    CHECK_EQ(DeathKnight::RegisterFiles(none, std::vector<DeathKnight::ScriptFile>()), uint32(0));
    CHECK_EQ(none.Count(), std::size_t(0));

    // The test's ids are no key of the game's table.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { kFirstFileSpell, kSecondFileSpell, kSharedSpell })
    {
        CHECK(game.Find<OnProcHook>(spellId) == NULL);
    }
}

TEST(DeathKnightScripts_TheListIsEveryMechanicFileOfTheFolderByFileName)
{
    // Every .cpp under spells/classes/deathknight but DeathKnight.cpp, by file name. A file the list lacks (CMake not
    // run since the file was added, or a name that is no C++ name) would never be registered.
    std::filesystem::path const folder = std::filesystem::path(MANGOS_TEST_DATA_DIR) / ".." / ".." / "game" /
                                         "spells" / "classes" / "deathknight";
    REQUIRE(std::filesystem::is_directory(folder));
    std::vector<std::string> onDisk;
    for (std::filesystem::directory_entry const& entry : std::filesystem::recursive_directory_iterator(folder))
    {
        std::filesystem::path const& file = entry.path();
        if (entry.is_regular_file() && file.extension().string() == ".cpp" &&
            file.filename().string() != "DeathKnight.cpp")
        {
            onDisk.push_back(file.stem().string());
        }
    }
    std::sort(onDisk.begin(), onDisk.end());

    std::vector<std::string> listed;
    for (DeathKnight::ScriptFile const& file : DeathKnight::ScriptFiles())
    {
        listed.push_back(file.name);
        CHECK(file.registerRows != NULL);
    }
    CHECK_EQ(listed.size(), onDisk.size());
    for (std::size_t i = 0; i < std::min(listed.size(), onDisk.size()); ++i)
    {
        CHECK_STR(listed[i], onDisk[i]);
    }
}

TEST(DeathKnightScripts_EachFileRegistersItsRowsOnceAndTheGameHoldsThem)
{
    // Each listed file on a table of its own: it answers its keys and its defaults, every key it registers is a line
    // of the golden and a key of the game's table, and no key is two files'. RegisterDeathKnightScripts registers them
    // all, the sums of theirs, and so do the class scripts the game's table runs.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    std::vector<std::pair<uint32, uint32> > const all = game.Keys();
    uint32 answered = 0;
    std::size_t keys = 0;
    std::size_t defaults = 0;
    std::set<std::pair<uint32, uint32> > seen;
    for (DeathKnight::ScriptFile const& file : DeathKnight::ScriptFiles())
    {
        SpellHandlerRegistry own;
        uint32 const rows = file.registerRows(own);
        CHECK_EQ(std::size_t(rows), own.Count() + own.CountDefaults());
        for (std::pair<uint32, uint32> const& key : own.Keys())
        {
            CHECK(seen.insert(key).second);
            CHECK(SpellHandlerGolden::Holds(key));
            CHECK(std::binary_search(all.begin(), all.end(), key));
        }
        answered += rows;
        keys += own.Count();
        defaults += own.CountDefaults();
    }

    SpellHandlerRegistry registry;
    CHECK_EQ(RegisterDeathKnightScripts(registry), answered);
    CHECK_EQ(registry.Count(), keys);
    CHECK_EQ(registry.CountDefaults(), defaults);
    std::vector<std::pair<uint32, uint32> > const mine = registry.Keys();
    std::vector<std::pair<uint32, uint32> > const theirs = SpellHandlerGolden::ClassScripts().Keys();
    CHECK(std::includes(theirs.begin(), theirs.end(), mine.begin(), mine.end()));
}

TEST(DeathKnight_LandedMeleeAttack_TakesLandedSwingsAndStrikesOnly)
{
    uint32 const white = PROC_FLAG_SUCCESSFUL_MELEE_HIT;
    uint32 const strike = PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT;

    CHECK(DeathKnight::LandedMeleeAttack(white, PROC_EX_NORMAL_HIT, false, 100, 0));
    CHECK(DeathKnight::LandedMeleeAttack(white, PROC_EX_CRITICAL_HIT | PROC_EX_ABSORB, false, 0, 100));
    CHECK(DeathKnight::LandedMeleeAttack(white, PROC_EX_BLOCK | PROC_EX_NORMAL_HIT, false, 60, 0));   // partly blocked
    CHECK(!DeathKnight::LandedMeleeAttack(white, PROC_EX_BLOCK | PROC_EX_FULL_BLOCK, false, 0, 0));
    CHECK(!DeathKnight::LandedMeleeAttack(white, PROC_EX_MISS, false, 0, 0));
    CHECK(!DeathKnight::LandedMeleeAttack(white, PROC_EX_DODGE, false, 0, 0));
    CHECK(!DeathKnight::LandedMeleeAttack(white, PROC_EX_PARRY, false, 0, 0));
    CHECK(!DeathKnight::LandedMeleeAttack(white, PROC_EX_IMMUNE, false, 0, 0));
    CHECK(DeathKnight::LandedMeleeAttack(strike, PROC_EX_NORMAL_HIT | PROC_EX_ABSORB, true, 0, 100));
    CHECK(!DeathKnight::LandedMeleeAttack(strike, PROC_EX_CAST_END, true, 0, 0));
    CHECK(DeathKnight::LandedMeleeAttack(strike, PROC_EX_NORMAL_HIT, true, 100, 0));
    CHECK(!DeathKnight::LandedMeleeAttack(strike, PROC_EX_NORMAL_HIT, true, 0, 0));                  // a taunt
    CHECK(!DeathKnight::LandedMeleeAttack(PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, true, 100, 0));
}

TEST(DeathKnight_FallsBelow_IsTrueOnlyForTheHitThatCrossesTheLine)
{
    CHECK(DeathKnight::FallsBelow(30000, 100000, 1, 30));
    CHECK(!DeathKnight::FallsBelow(29999, 100000, 1, 30));
    CHECK(!DeathKnight::FallsBelow(30000, 100000, 30000, 30));              // dead
    CHECK(!DeathKnight::FallsBelow(100000, 100000, 70000, 30));             // exactly 30%
    CHECK(DeathKnight::FallsBelow(100000, 100000, 70001, 30));
}

TEST(DeathKnight_OpensGate_OpensAgainAfterTheGapAndAcrossTheClocksWrap)
{
    int32 word = 0;
    CHECK(DeathKnight::OpensGate(word, 1000, 2000));
    CHECK(!DeathKnight::OpensGate(word, 2999, 2000));
    CHECK(DeathKnight::OpensGate(word, 3000, 2000));

    word = 0;
    CHECK(DeathKnight::OpensGate(word, 0xFFFFFF00u, 2000));
    CHECK(!DeathKnight::OpensGate(word, 0x00000100u, 2000));
    CHECK(DeathKnight::OpensGate(word, 0x000006D1u, 2000));

    word = 0;
    CHECK(DeathKnight::OpensGate(word, 0, 2000));
    CHECK_EQ(word, 1);                                                      // 0 would read as never
}

TEST(DeathKnight_StandsBesideIconMates_NamesTheEightAuras)
{
    for (uint32 spell : { 49016u, 55233u, 55277u, 61882u, 73920u, 76691u, 98957u, 105588u })
    {
        CHECK(Spells::StandsBesideIconMates(spell));
    }
    // Hemorrhage, which shares Vampiric Blood's icon, is none of them
    CHECK(!Spells::StandsBesideIconMates(16511));
    CHECK(!Spells::StandsBesideIconMates(89775));
}

namespace
{
    // The no-stack test's rows: the eight auras that stand beside their icon's others and two Hemorrhage spells (16511,
    // 89775), all of Vampiric Blood's icon, with no effects and no class options. The test puts back what the spell
    // store held.
    uint32 const ICON_MATE_IDS[] = { 49016, 55233, 55277, 61882, 73920, 76691, 98957, 105588, 16511, 89775 };
    uint32 const ICON_MATE_ICON = 153;
    ServerSpell s_iconMateRows[sizeof(ICON_MATE_IDS) / sizeof(ICON_MATE_IDS[0])];
}

TEST(DeathKnight_StandsBesideIconMates_IsAskedByTheNoStackRuleInBothOrders)
{
    SpellEntry const* held[sizeof(ICON_MATE_IDS) / sizeof(ICON_MATE_IDS[0])];
    for (std::size_t i = 0; i < sizeof(ICON_MATE_IDS) / sizeof(ICON_MATE_IDS[0]); ++i)
    {
        held[i] = sSpellStore.LookupEntry(ICON_MATE_IDS[i]);
        SpellEntry& row = s_iconMateRows[i].Entry();
        row.ID = ICON_MATE_IDS[i];
        row.SpellIconID = ICON_MATE_ICON;
        sSpellStore.SetEntry(ICON_MATE_IDS[i], &row);
    }

    // the generic same-icon rule stands between two others of the icon, and between one of the eight and itself
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(16511, 89775));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(89775, 16511));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(55233, 55233));
    for (uint32 spell : { 49016u, 55233u, 55277u, 61882u, 73920u, 76691u, 98957u, 105588u })
    {
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(spell, 16511));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(16511, spell));
    }

    for (std::size_t i = 0; i < sizeof(ICON_MATE_IDS) / sizeof(ICON_MATE_IDS[0]); ++i)
    {
        sSpellStore.SetEntry(ICON_MATE_IDS[i], const_cast<SpellEntry*>(held[i]));
    }
}
