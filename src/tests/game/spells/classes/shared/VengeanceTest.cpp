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

/// Tests of the shared folder, spells/classes/shared, and of Vengeance (spells/classes/shared/Vengeance.cpp): the list
/// of the folder's mechanic files against its files on disk; the rows each file registers (once, a line of the golden,
/// a key of the game's table, none two files'); the leaves of the rule (the first hit's 33%, the later hits' 5%, the
/// 12% step of an empty window, the cap, the whole point the effects show) on the numbers of the retail 4.3.4 capture
/// (2012-05-28: a hit of 12 gave 4 and a series of 4, 4, 4, 3, 3, 2, 2, 1, 1 followed it; a hit of 9 gave 3, then 3, 3,
/// 3, 2, 2, 2, 1, 1, 1); the update of the words (VengeanceTicked); and the keys of Vengeance's rows: the four tanks'
/// passives by id at the DamageTaken hook, the buff's tick and removal, Cat Form's apply; and the no-stack rule's
/// exception for the buff, which shares its icon with 144 other client spells. Scenarios 1950 to 1955 record the rule
/// in play.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/shared/Shared.h"
#include "spells/classes/shared/Vengeance.h"
#include "spells/data/SpellMgr.h"
#include "data/stores/ServerSpellStore.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/HookKeys.h"
#include "spells/hooks/PeriodicTickHook.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace
{
    /// The shown amounts of a buff whose value starts at `value` (hundredths of a point) and whose step is `step`,
    /// updated with an empty window until the value is at or below 0 (at most `ticks` updates): the amount after each
    /// update, and 0 for the update that ends it.
    std::vector<int32> ShownSeries(int64 value, size_t ticks)
    {
        Shared::VengeanceWords words = { value, Shared::VengeanceStep(value), 0 };
        std::vector<int32> shown;
        shown.push_back(Shared::VengeanceShown(words.value));
        for (size_t i = 0; i < ticks; ++i)
        {
            words = Shared::VengeanceTicked(words, 100000);
            shown.push_back(Shared::VengeanceShown(words.value));
            if (words.value <= 0)
            {
                break;
            }
        }
        return shown;
    }
}

TEST(Vengeance_TheFirstHitGivesThirtyThreePercentShownRoundedUp)
{
    // the retail 4.3.4 capture (2012-05-28): a hit of 12 gave 4 (396 hundredths), a hit of 9 gave 3 (297)
    CHECK_EQ(Shared::VengeanceFirst(12), int64(396));
    CHECK_EQ(Shared::VengeanceShown(396), int32(4));
    CHECK_EQ(Shared::VengeanceFirst(9), int64(297));
    CHECK_EQ(Shared::VengeanceShown(297), int32(3));

    // 33% of a hit of 6000 is 1980 whole points; a hit of 1 gives 0.33, shown as 1; no hit gives nothing
    CHECK_EQ(Shared::VengeanceFirst(6000), int64(198000));
    CHECK_EQ(Shared::VengeanceShown(198000), int32(1980));
    CHECK_EQ(Shared::VengeanceFirst(1), int64(33));
    CHECK_EQ(Shared::VengeanceShown(33), int32(1));
    CHECK_EQ(Shared::VengeanceFirst(0), int64(0));

    // the shown amount is the whole part rounded up: 100 is 1, 101 is 2, and nothing at or below 0 shows
    CHECK_EQ(Shared::VengeanceShown(100), int32(1));
    CHECK_EQ(Shared::VengeanceShown(101), int32(2));
    CHECK_EQ(Shared::VengeanceShown(1), int32(1));
    CHECK_EQ(Shared::VengeanceShown(0), int32(0));
    CHECK_EQ(Shared::VengeanceShown(-47), int32(0));

    // a hit of the largest size keeps its 64-bit value, and a value past a script word's range shows what a word holds
    CHECK_EQ(Shared::VengeanceFirst(0xFFFFFFFFu), int64(33) * int64(0xFFFFFFFFu));
    CHECK_EQ(Shared::VengeanceShown(int64(1) << 40), int32(0x7FFFFFFF));
}

TEST(Vengeance_ALaterHitAddsThePassivesPercentOfItself)
{
    // the passive's first effect holds 5: 5% of the hit, in hundredths of a point
    CHECK_EQ(Shared::VengeanceLater(2000, 5), int64(10000));
    CHECK_EQ(Shared::VengeanceLater(4000, 5), int64(20000));
    CHECK_EQ(Shared::VengeanceLater(30000, 5), int64(150000));
    CHECK_EQ(Shared::VengeanceLater(0, 5), int64(0));

    // a passive that gives no percent (a spell the client's data lacks) adds nothing, and a negative one too
    CHECK_EQ(Shared::VengeanceLater(2000, 0), int64(0));
    CHECK_EQ(Shared::VengeanceLater(2000, -5), int64(0));
}

TEST(Vengeance_AnEmptyWindowTakesTwelvePercentOfTheValueAtItsLastGain)
{
    // the step, truncated: 12% of 396 is 47.52, of 297 is 35.64
    CHECK_EQ(Shared::VengeanceStep(396), int64(47));
    CHECK_EQ(Shared::VengeanceStep(297), int64(35));
    CHECK_EQ(Shared::VengeanceStep(228000), int64(27360));
    CHECK_EQ(Shared::VengeanceStep(100), int64(12));
    CHECK_EQ(Shared::VengeanceStep(0), int64(0));
    CHECK_EQ(Shared::VengeanceStep(-100), int64(0));

    // the capture's first series: a hit of 12, then the shown amounts at each update until the buff ends (18 seconds)
    std::vector<int32> const warrior = ShownSeries(396, 20);
    int32 const wantWarrior[] = { 4, 4, 4, 3, 3, 2, 2, 1, 1, 0 };
    CHECK_EQ(warrior.size(), sizeof(wantWarrior) / sizeof(wantWarrior[0]));
    for (size_t i = 0; i < std::min(warrior.size(), sizeof(wantWarrior) / sizeof(wantWarrior[0])); ++i)
    {
        CHECK_EQ(warrior[i], wantWarrior[i]);
    }

    // the capture's second series: a hit of 9
    std::vector<int32> const deathKnight = ShownSeries(297, 20);
    int32 const wantDeathKnight[] = { 3, 3, 3, 2, 2, 2, 1, 1, 1, 0 };
    CHECK_EQ(deathKnight.size(), sizeof(wantDeathKnight) / sizeof(wantDeathKnight[0]));
    for (size_t i = 0; i < std::min(deathKnight.size(), sizeof(wantDeathKnight) / sizeof(wantDeathKnight[0])); ++i)
    {
        CHECK_EQ(deathKnight[i], wantDeathKnight[i]);
    }
}

TEST(Vengeance_TheCapIsTheStaminaAndATenthOfTheBaseHealth)
{
    CHECK_EQ(Shared::VengeanceCap(150, 43285), int64(4478));
    CHECK_EQ(Shared::VengeanceCap(0, 0), int64(0));
    CHECK_EQ(Shared::VengeanceCap(0, 9), int64(0));
    CHECK_EQ(Shared::VengeanceCap(7, 10), int64(8));
    CHECK_EQ(Shared::VengeanceCap(0xFFFFFFFFu, 0xFFFFFFFFu), int64(0xFFFFFFFFu) + int64(429496729));
}

TEST(Vengeance_TheUpdateSetsTheValueFromTheWindowAndNeverAboveTheCap)
{
    // the cap is 4478 points, 447800 hundredths
    int64 const cap = 4478;

    // a window of 6000 after a first hit of 6000 and two later hits (2000 and 4000): the first value 198000, the later
    // hits 10000 and 20000 more: the update finds the value the later hits made (228000) above a third of the window
    // (198000), keeps it, takes 12% of it as the step and empties the window
    Shared::VengeanceWords words = { 198000 + 10000 + 20000, 23760, 6000 };
    words = Shared::VengeanceTicked(words, cap);
    CHECK_EQ(words.value, int64(228000));
    CHECK_EQ(words.step, int64(27360));
    CHECK_EQ(words.window, int64(0));

    // a big hit of 30000 in the next window: 5% more (150000) makes 378000, but 33% of the window is 990000, which the
    // cap holds to 447800
    words.value += Shared::VengeanceLater(30000, 5);
    words.window += 30000;
    words = Shared::VengeanceTicked(words, cap);
    CHECK_EQ(words.value, int64(447800));
    CHECK_EQ(words.step, int64(53736));
    CHECK_EQ(words.window, int64(0));
    CHECK_EQ(Shared::VengeanceShown(words.value), int32(4478));

    // a window whose third is under the value leaves the value as it was
    Shared::VengeanceWords lowWindow = { 100000, 12000, 100 };
    lowWindow = Shared::VengeanceTicked(lowWindow, cap);
    CHECK_EQ(lowWindow.value, int64(100000));
    CHECK_EQ(lowWindow.step, int64(12000));
    CHECK_EQ(lowWindow.window, int64(0));

    // a window with a third above the value raises the value to it: 33% of 9000 is 2970 points
    Shared::VengeanceWords raised = { 50000, 6000, 9000 };
    raised = Shared::VengeanceTicked(raised, cap);
    CHECK_EQ(raised.value, int64(297000));
    CHECK_EQ(raised.step, int64(35640));

    // an empty window takes the step off, whatever the cap; the buff ends at 0 or below
    Shared::VengeanceWords empty = { 47, 47, 0 };
    empty = Shared::VengeanceTicked(empty, cap);
    CHECK_EQ(empty.value, int64(0));
    CHECK_EQ(empty.step, int64(47));
    empty = Shared::VengeanceTicked(empty, cap);
    CHECK(empty.value <= 0);

    // a buff with no step (made by no hit of the rule) still ends: an empty window takes at least 1
    Shared::VengeanceWords stepless = { 3, 0, 0 };
    for (int i = 0; i < 3; ++i)
    {
        stepless = Shared::VengeanceTicked(stepless, cap);
    }
    CHECK(stepless.value <= 0);

    // a window past what a hit holds is held to it, and the cap still holds the value
    Shared::VengeanceWords huge = { 0, 0, int64(0x7FFFFFFF) * 4 };
    huge = Shared::VengeanceTicked(huge, cap);
    CHECK_EQ(huge.value, int64(447800));
}

TEST(Vengeance_TheRowsAreTheFourPassivesTheBuffsTickAndRemovalAndCatForm)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shared::RegisterVengeance(registry), uint32(7));
    CHECK_EQ(registry.Count(), std::size_t(7));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DamageTakenHook::Key), std::size_t(4));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));

    // the four passives, each by its own id (the death knight's carries the warrior's class set: no family is read)
    uint32 const passives[] = { 93098, 84839, 93099, 84840 };
    CHECK_EQ(passives[0], Shared::VENGEANCE_WARRIOR);
    CHECK_EQ(passives[1], Shared::VENGEANCE_PALADIN);
    CHECK_EQ(passives[2], Shared::VENGEANCE_DEATH_KNIGHT);
    CHECK_EQ(passives[3], Shared::VENGEANCE_DRUID);
    for (uint32 passive : passives)
    {
        CHECK(registry.Find<DamageTakenHook>(passive) != NULL);
        CHECK(registry.Find<DamageTakenHook>(passive) == registry.Find<DamageTakenHook>(93098));
    }

    // the buff's tick and removal, and Cat Form's apply
    CHECK_EQ(Shared::VENGEANCE_BUFF, uint32(76691));
    CHECK_EQ(Shared::TRANQUILIZED, uint32(84958));
    CHECK_EQ(Shared::CAT_FORM, uint32(768));
    CHECK(registry.Find<PeriodicTickHook>(76691) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(76691) != NULL);
    CHECK(registry.Find<AuraApplyHook>(768) != NULL);

    // every key is a script hook's (no legacy site's table has a row of Vengeance's), and the keys are exactly these
    std::set<std::pair<uint32, uint32> > keys;
    for (std::pair<uint32, uint32> const& key : registry.Keys())
    {
        CHECK(key.first >= uint32(SPELL_SCRIPT_HOOK_CHECK_CAST));
        keys.insert(key);
    }
    std::set<std::pair<uint32, uint32> > const want =
    {
        { DamageTakenHook::Key, 93098 }, { DamageTakenHook::Key, 84839 }, { DamageTakenHook::Key, 93099 },
        { DamageTakenHook::Key, 84840 }, { PeriodicTickHook::Key, 76691 }, { AuraRemoveHook::Key, 76691 },
        { AuraApplyHook::Key, 768 },
    };
    CHECK(keys == want);

    // the buff's three effects: the tick is the third's
    CHECK_EQ(int(Shared::VENGEANCE_TICK_EFFECT), int(EFFECT_INDEX_2));
    CHECK(Shared::VENGEANCE_VALUE_WORD != Shared::VENGEANCE_STEP_WORD);
    CHECK(Shared::VENGEANCE_STEP_WORD != Shared::VENGEANCE_WINDOW_WORD);
    CHECK(Shared::VENGEANCE_VALUE_WORD != Shared::VENGEANCE_WINDOW_WORD);
}

TEST(Vengeance_TheGamesTableHoldsEachRowOnce)
{
    // each of the four passives holds a DamageTaken row in the game's table, the buff its tick and removal, Cat Form
    // its apply; each is a line of the golden
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 passive : { 93098u, 84839u, 93099u, 84840u })
    {
        CHECK(game.Find<DamageTakenHook>(passive) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageTakenHook::Key), passive)));
    }
    CHECK(game.Find<PeriodicTickHook>(76691) != NULL);
    CHECK(game.Find<AuraRemoveHook>(76691) != NULL);
    CHECK(game.Find<AuraApplyHook>(768) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), uint32(76691))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), uint32(76691))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(768))));

    // the buff itself and Tranquilized hold no row of the damage-taken hook: the hook never fires for the victim's own
    // Vengeance
    CHECK(game.Find<DamageTakenHook>(76691) == NULL);
    CHECK(game.Find<DamageTakenHook>(84958) == NULL);

    // the folder's files register their rows once, each a key of the game's table, none two files' (the folder's rows:
    // ResistanceBuffs 10, Vengeance 7, LustLockout 8)
    std::vector<std::pair<uint32, uint32> > const all = game.Keys();
    uint32 answered = 0;
    std::size_t keys = 0;
    std::set<std::pair<uint32, uint32> > seen;
    for (Shared::ScriptFile const& file : Shared::ScriptFiles())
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
    }
    CHECK_EQ(answered, uint32(25));
    SpellHandlerRegistry registry;
    CHECK_EQ(RegisterSharedScripts(registry), answered);
    CHECK_EQ(registry.Count(), keys);
}

TEST(Vengeance_TheListIsEveryMechanicFileOfTheSharedFolderByFileName)
{
    // Every .cpp under spells/classes/shared but Shared.cpp, by file name. A file the list lacks (CMake not run since
    // the file was added) would never be registered.
    std::filesystem::path const folder = std::filesystem::path(MANGOS_TEST_DATA_DIR) / ".." / ".." / "game" /
                                         "spells" / "classes" / "shared";
    REQUIRE(std::filesystem::is_directory(folder));
    std::vector<std::string> onDisk;
    for (std::filesystem::directory_entry const& entry : std::filesystem::recursive_directory_iterator(folder))
    {
        std::filesystem::path const& file = entry.path();
        if (entry.is_regular_file() && file.extension().string() == ".cpp" && file.filename().string() != "Shared.cpp")
        {
            onDisk.push_back(file.stem().string());
        }
    }
    std::sort(onDisk.begin(), onDisk.end());

    std::vector<std::string> listed;
    for (Shared::ScriptFile const& file : Shared::ScriptFiles())
    {
        listed.push_back(file.name);
        CHECK(file.registerRows != NULL);
    }
    CHECK_EQ(listed.size(), onDisk.size());
    for (std::size_t i = 0; i < std::min(listed.size(), onDisk.size()); ++i)
    {
        CHECK_STR(listed[i], onDisk[i]);
    }
    CHECK(std::find(listed.begin(), listed.end(), std::string("Vengeance")) != listed.end());
}

namespace
{
    // The no-stack test's rows: Vengeance's buff and two Bellowing Roar fears (22686, 36922), each of icon 71 as the
    // client's data has them, with no effects and no class options. The test puts back what the spell store held.
    uint32 const BUFF_IDS[] = { 76691, 22686, 36922 };
    uint32 const BUFF_ICON = 71;
    ServerSpell s_buffRows[sizeof(BUFF_IDS) / sizeof(BUFF_IDS[0])];
}

TEST(Vengeance_TheBuffStacksWithAnAuraOfItsIconWhichTheGenericRuleWouldRefuse)
{
    // Two auras of one icon with no spell modifier effect do not stack (the generic same-icon rule), so a unit that
    // takes a fear of icon 71 under Vengeance (76691) would lose one of the two. The buff is exempt, both ways round;
    // the rule itself stands between two other auras of the icon.
    SpellEntry const* held[sizeof(BUFF_IDS) / sizeof(BUFF_IDS[0])];
    for (std::size_t i = 0; i < sizeof(BUFF_IDS) / sizeof(BUFF_IDS[0]); ++i)
    {
        held[i] = sSpellStore.LookupEntry(BUFF_IDS[i]);
        SpellEntry& row = s_buffRows[i].Entry();
        row.ID = BUFF_IDS[i];
        row.SpellIconID = BUFF_ICON;
        sSpellStore.SetEntry(BUFF_IDS[i], &row);
    }

    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(22686, 36922));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(36922, 22686));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(76691, 22686));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(22686, 76691));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(76691, 36922));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(36922, 76691));

    for (std::size_t i = 0; i < sizeof(BUFF_IDS) / sizeof(BUFF_IDS[0]); ++i)
    {
        sSpellStore.SetEntry(BUFF_IDS[i], const_cast<SpellEntry*>(held[i]));
    }
}
