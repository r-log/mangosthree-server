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

/// A character's spell cooldowns, added, queried, removed, reported, loaded and saved with no
/// character and fixed clocks.
///
/// The reads are parameters (`now`, SpellCooldownMgr::CastInputs, the guid) and the writes are
/// callbacks, so every case builds one from nothing, and a Wire records, in call order, what the
/// callbacks received: each item prototype lookup, each spell-mod call (spell id and the value it
/// was handed), each one-spell clear, each cooldown event and each clear of every cooldown. The
/// packets the session builds from the two facts are pinned in CooldownPacketsTest.cpp.
///
/// The spell data the manager reads itself -- the spell store (a loaded row's spell must exist,
/// the arena reset reads recovery times), the spell cooldown and category rows behind
/// SpellEntry::GetRecoveryTime/GetCategoryRecoveryTime/GetCategory, and the spell category sets
/// -- is seeded, the way TalentMgrTest seeds its stores: DBCStorage::SetEntry for the DBC stores
/// and an insert into the category-set map. SetEntry never removes an entry, so the ids below
/// (93001-93999 for spells, 935xx/936xx for the rows, 9301 for the category) are used by no other
/// test in this binary, and every case seeds the same entries through SeedStores(). The spells
/// handed to the manager directly are SpellEntry rows built as the DBC loader builds them: zeroed
/// raw storage with the fields set.
///
/// The save runs through the GLOBAL CharacterDatabase with D7a's fakes attached and asynchronous
/// writes on: the statements are queued, and what the delay thread would have sent to MySQL is the
/// exact SQL asserted after ExecuteQueuedForTest().
///
/// Every expected value is derived by hand in the comments, which count seconds where a time is whole
/// ones; the store keeps milliseconds and the table seconds. MONTH is 30 days (2592000 s), so the
/// infinity mark is now + 2592000 s and the save skips an end after now + 1296000 s.

#include "support/TestHarness.h"
#include "support/FakeDatabase.h"
#include "Database/DatabaseEnv.h"
#include "Database/TickGuard.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ItemPrototype.h"
#include "Utilities/ObjectGuid.h"
#include "spells/SpellCooldownMgr.h"
#include "persistence/characters/spells/SpellCooldownRepository.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace
{
    const uint32 kGuid = 42;
    const int64 kNow = int64(1700000000000);    // milliseconds since the epoch

    // The owner's guid in the facts.
    const uint64 kOwnerRaw = UI64LIT(0x0100FF0000A5003C);

    // Spells. 93999 is deliberately never seeded into the spell store.
    const uint32 kSpellPlain = 93001;       // recovery 8000 ms, no category
    const uint32 kSpellCat = 93002;         // category 9301, recovery 10000 ms, category recovery 30000 ms
    const uint32 kSpellCatB = 93003;        // category 9301 member, no cooldown row
    const uint32 kSpellCatC = 93004;        // category 9301 member, no cooldown row
    const uint32 kSpellNone = 93005;        // no rows at all: recovery 0, category recovery 0, category 0
    const uint32 kSpellRanged76 = 93006;    // category 76, no cooldown row
    const uint32 kSpellAutoRepeat = 93007;  // no rows; the owner says whether it auto-repeats
    const uint32 kSpellCatOnly = 93008;     // category 9301 (not a member of its set), category recovery 5000 ms only
    const uint32 kSpellCatNoCatRec = 93009; // category 9301 (not a member of its set), recovery 6000 ms only
    const uint32 kSpellArena15 = 93010;     // recovery exactly 15 minutes (900000 ms)
    const uint32 kSpellArenaLong = 93011;   // recovery 900001 ms
    const uint32 kSpellArenaCatLong = 93012;// category recovery 900001 ms, recovery 1000 ms
    const uint32 kSpellDay = 93013;         // day category 9302, category recovery 1000: one day
    const uint32 kSpellWeek = 93014;        // day category 9302, category recovery 7000: seven days
    const uint32 kSpellUnknown = 93999;

    const uint32 kCategory = 9301;
    const uint32 kCategoryMissing = 9399;   // never in the category-set map
    const uint32 kCategoryDays = 9302;      // counts days (SpellCategory.dbc flag 8)

    // SpellCooldowns.dbc rows: { CategoryRecoveryTime, RecoveryTime, StartRecoveryTime }.
    SpellCooldownsEntry s_cdPlain = { 0, 8000, 0 };
    SpellCooldownsEntry s_cdCat = { 30000, 10000, 0 };
    SpellCooldownsEntry s_cdCatOnly = { 5000, 0, 0 };
    SpellCooldownsEntry s_cdCatNoCatRec = { 0, 6000, 0 };
    SpellCooldownsEntry s_cdArena15 = { 0, 900000, 0 };
    SpellCooldownsEntry s_cdArenaLong = { 0, 900001, 0 };
    SpellCooldownsEntry s_cdArenaCatLong = { 900001, 1000, 0 };

    SpellCooldownsEntry s_cdDay = { 1000, 0, 0 };
    SpellCooldownsEntry s_cdWeek = { 7000, 0, 0 };

    // SpellCategory.dbc row: { Id, Flags }.
    SpellCategoryEntry s_dayCategory = { kCategoryDays, SPELL_CATEGORY_FLAG_COOLDOWN_IN_DAYS };

    // SpellCategories.dbc rows: { Category, DefenseType, DispelType, Mechanic, PreventionType,
    // StartRecoveryCategory }.
    SpellCategoriesEntry s_catSet = { kCategory, 0, 0, 0, 0, 0 };
    SpellCategoriesEntry s_cat76 = { 76, 0, 0, 0, 0, 0 };
    SpellCategoriesEntry s_catDays = { kCategoryDays, 0, 0, 0, 0, 0 };

    // Spell.dbc rows as the loader makes them (SpellEntry has no default constructor: it declares
    // a private copy constructor).
    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    SpellRowStorage s_rows[16] = {};

    SpellEntry* Row(size_t slot, uint32 id, uint32 categoriesId, uint32 cooldownsId)
    {
        SpellEntry* row = reinterpret_cast<SpellEntry*>(s_rows[slot].bytes);
        row->ID = id;
        row->CategoriesID = categoriesId;
        row->CooldownsID = cooldownsId;
        return row;
    }

    SpellEntry* s_plain = NULL;
    SpellEntry* s_cat = NULL;
    SpellEntry* s_catB = NULL;
    SpellEntry* s_catC = NULL;
    SpellEntry* s_none = NULL;
    SpellEntry* s_ranged76 = NULL;
    SpellEntry* s_autoRepeat = NULL;
    SpellEntry* s_catOnly = NULL;
    SpellEntry* s_catNoCatRec = NULL;
    SpellEntry* s_arena15 = NULL;
    SpellEntry* s_arenaLong = NULL;
    SpellEntry* s_arenaCatLong = NULL;
    SpellEntry* s_autoShot = NULL;          // SPELL_ID_AUTOSHOT (75): built, never seeded
    SpellEntry* s_day = NULL;
    SpellEntry* s_week = NULL;

    void SeedStores()
    {
        static bool seeded = false;
        if (seeded)
        {
            return;
        }
        seeded = true;

        sSpellCooldownsStore.SetEntry(93601, &s_cdPlain);
        sSpellCooldownsStore.SetEntry(93602, &s_cdCat);
        sSpellCooldownsStore.SetEntry(93608, &s_cdCatOnly);
        sSpellCooldownsStore.SetEntry(93609, &s_cdCatNoCatRec);
        sSpellCooldownsStore.SetEntry(93610, &s_cdArena15);
        sSpellCooldownsStore.SetEntry(93611, &s_cdArenaLong);
        sSpellCooldownsStore.SetEntry(93612, &s_cdArenaCatLong);

        sSpellCategoriesStore.SetEntry(93501, &s_catSet);
        sSpellCategoriesStore.SetEntry(93502, &s_cat76);
        sSpellCategoriesStore.SetEntry(93503, &s_catDays);
        sSpellCategoryEntryStore.SetEntry(kCategoryDays, &s_dayCategory);
        sSpellCooldownsStore.SetEntry(93613, &s_cdDay);
        sSpellCooldownsStore.SetEntry(93614, &s_cdWeek);

        s_plain = Row(0, kSpellPlain, 0, 93601);
        s_cat = Row(1, kSpellCat, 93501, 93602);
        s_catB = Row(2, kSpellCatB, 93501, 0);
        s_catC = Row(3, kSpellCatC, 93501, 0);
        s_none = Row(4, kSpellNone, 0, 0);
        s_ranged76 = Row(5, kSpellRanged76, 93502, 0);
        s_autoRepeat = Row(6, kSpellAutoRepeat, 0, 0);
        s_catOnly = Row(7, kSpellCatOnly, 93501, 93608);
        s_arena15 = Row(8, kSpellArena15, 0, 93610);
        s_arenaLong = Row(9, kSpellArenaLong, 0, 93611);
        s_arenaCatLong = Row(10, kSpellArenaCatLong, 0, 93612);
        s_autoShot = Row(11, SPELL_ID_AUTOSHOT, 0, 0);
        s_catNoCatRec = Row(12, kSpellCatNoCatRec, 93501, 93609);
        s_day = Row(13, kSpellDay, 93503, 93613);
        s_week = Row(14, kSpellWeek, 93503, 93614);

        SpellEntry* seededRows[] = { s_plain, s_cat, s_catB, s_catC, s_none, s_ranged76, s_autoRepeat,
                                     s_catOnly, s_catNoCatRec, s_arena15, s_arenaLong, s_arenaCatLong,
                                     s_day, s_week };
        for (SpellEntry* row : seededRows)
        {
            sSpellStore.SetEntry(row->ID, row);
        }

        // The category's set, as LoadDBCStores builds it from Spell.dbc: every spell whose
        // category is 9301 -- except kSpellCatOnly and kSpellCatNoCatRec, left out on purpose so
        // a category cooldown of theirs would reach all three members.
        sSpellCategoryStore[kCategory].insert(kSpellCat);
        sSpellCategoryStore[kCategory].insert(kSpellCatB);
        sSpellCategoryStore[kCategory].insert(kSpellCatC);
        sSpellCategoryStore[kCategoryDays].insert(kSpellDay);
        sSpellCategoryStore[kCategoryDays].insert(kSpellWeek);
    }

    std::string GuidText(ObjectGuid guid)
    {
        char text[17];
        std::snprintf(text, sizeof(text), "%016llx", (unsigned long long)guid.GetRawValue());
        return text;
    }

    /// Item prototypes the lookup answers from; anything else answers NULL.
    struct Items
    {
        std::vector<std::pair<uint32, ItemPrototype const*> > known;

        ItemPrototype const* Find(uint32 itemId) const
        {
            for (size_t i = 0; i < known.size(); ++i)
            {
                if (known[i].first == itemId)
                {
                    return known[i].second;
                }
            }
            return NULL;
        }
    };

    /// What the callbacks received, in call order: "item <id>" per prototype lookup,
    /// "mod <spell> <value in>" per spell-mod call, "clear <spell>" per one-spell clear,
    /// "event <spell> <owner>" per cooldown event, "cleared <owner> [<spell>...] held <n>" per
    /// clear of every cooldown, where n is the size of `held`'s map when the callback ran.
    struct Wire
    {
        std::vector<std::string> events;
        Items items;
        int32 modDelta = 0;         // added to the value by each spell-mod call
        bool modHalves = false;     // or: the value halves
        bool modZero = false;       // or: the value becomes 0
        int32 modSet = 0;           // or, when non-zero: the value becomes this

        SpellCooldownMgr::CastInputs Inputs(bool autoRepeatRanged = false, uint32 rangedAttackTime = 0)
        {
            SpellCooldownMgr::CastInputs inputs;
            inputs.itemPrototype = [this](uint32 itemId) -> ItemPrototype const*
            {
                events.push_back("item " + std::to_string(itemId));
                return items.Find(itemId);
            };
            inputs.autoRepeatRanged = autoRepeatRanged;
            inputs.rangedAttackTime = rangedAttackTime;
            inputs.applyCooldownMod = [this](uint32 spellId, int32& cooldown)
            {
                events.push_back("mod " + std::to_string(spellId) + " " + std::to_string(cooldown));
                if (modZero)
                {
                    cooldown = 0;
                }
                else if (modHalves)
                {
                    cooldown = cooldown / 2;
                }
                else if (modSet != 0)
                {
                    cooldown = modSet;
                }
                else
                {
                    cooldown += modDelta;
                }
            };
            return inputs;
        }

        SpellCooldownMgr::ClearSink Clear()
        {
            return [this](uint32 spellId)
            {
                events.push_back("clear " + std::to_string(spellId));
            };
        }

        CooldownEventSink Event()
        {
            return [this](CooldownEventFact const& fact)
            {
                events.push_back("event " + std::to_string(fact.spellId) + " " + GuidText(fact.owner));
            };
        }

        CooldownsClearedSink Cleared(SpellCooldownMgr const& held)
        {
            return [this, &held](CooldownsClearedFact const& fact)
            {
                std::string text = "cleared " + GuidText(fact.owner) + " [";
                for (size_t i = 0; i < fact.spellIds.size(); ++i)
                {
                    text += (i ? " " : "") + std::to_string(fact.spellIds[i]);
                }
                events.push_back(text + "] held " + std::to_string(held.GetSpellCooldownMap().size()));
            };
        }
    };

    /// The cooldown's end, or -1 when the spell has none.
    int64 End(SpellCooldownMgr const& mgr, uint32 spellId)
    {
        SpellCooldowns::const_iterator itr = mgr.GetSpellCooldownMap().find(spellId);
        return itr == mgr.GetSpellCooldownMap().end() ? int64(-1) : itr->second.endMs;
    }

    uint32 ItemOf(SpellCooldownMgr const& mgr, uint32 spellId)
    {
        SpellCooldowns::const_iterator itr = mgr.GetSpellCooldownMap().find(spellId);
        return itr == mgr.GetSpellCooldownMap().end() ? uint32(0xFFFFFFFF) : uint32(itr->second.itemid);
    }

    void CheckEvents(std::vector<std::string> const& got, std::vector<std::string> const& want, int line)
    {
        bool same = got.size() == want.size();
        for (size_t i = 0; same && i < got.size(); ++i)
        {
            same = got[i] == want[i];
        }
        if (!same)
        {
            std::string text = "events differ (case line " + std::to_string(line) + "): got [";
            for (size_t i = 0; i < got.size(); ++i)
            {
                text += (i ? ", " : "") + got[i];
            }
            text += "] want [";
            for (size_t i = 0; i < want.size(); ++i)
            {
                text += (i ? ", " : "") + want[i];
            }
            testing::ReportFailure(__FILE__, line, text + "]");
        }
    }

    /// One `character_spell_cooldown` row: spell, item, time (the table's seconds, of an end in milliseconds).
    FakeRow CooldownRow(uint32 spellId, uint32 itemId, int64 endMs)
    {
        FakeRow row;
        row.push_back(std::to_string(spellId));
        row.push_back(std::to_string(itemId));
        row.push_back(std::to_string(endMs / 1000));
        return row;
    }

    std::string InsertSql(uint32 spellId, uint32 itemId, int64 endMs)
    {
        return "INSERT INTO `character_spell_cooldown` (`guid`,`spell`,`item`,`time`) VALUES( '42', '"
               + std::to_string(spellId) + "', '" + std::to_string(itemId) + "', '" + std::to_string(endMs / 1000) + "')";
    }
}

TEST(SpellCooldownMgr_HasAndDelayAtBeforeAndAfterTheEnd)
{
    SpellCooldownMgr mgr;
    CHECK(mgr.GetSpellCooldownMap().empty());

    mgr.AddSpellCooldown(kSpellPlain, 0, kNow + 10000);

    // Has: the end strictly after the clock. Delay: end - clock while that holds, else 0.
    CHECK(mgr.HasSpellCooldown(kSpellPlain, kNow - 100000));       // well before
    CHECK(mgr.HasSpellCooldown(kSpellPlain, kNow));
    CHECK(mgr.HasSpellCooldown(kSpellPlain, kNow + 9000));         // one second before the end
    CHECK(!mgr.HasSpellCooldown(kSpellPlain, kNow + 10000));       // at the end: over
    CHECK(!mgr.HasSpellCooldown(kSpellPlain, kNow + 11000));       // after
    CHECK(!mgr.HasSpellCooldown(kSpellCat, kNow));              // no entry
    CHECK_EQ(int64(mgr.GetSpellCooldownDelayMs(kSpellPlain, kNow - 100000)), int64(110000));
    CHECK_EQ(int64(mgr.GetSpellCooldownDelayMs(kSpellPlain, kNow)), int64(10000));
    CHECK_EQ(int64(mgr.GetSpellCooldownDelayMs(kSpellPlain, kNow + 9000)), int64(1000));
    CHECK_EQ(int64(mgr.GetSpellCooldownDelayMs(kSpellPlain, kNow + 10000)), int64(0));
    CHECK_EQ(int64(mgr.GetSpellCooldownDelayMs(kSpellPlain, kNow + 11000)), int64(0));
    CHECK_EQ(int64(mgr.GetSpellCooldownDelayMs(kSpellCat, kNow)), int64(0));

    // An expired entry stays in the map until the save sweeps it: the queries only compare.
    CHECK_EQ(End(mgr, kSpellPlain), int64(kNow + 10000));

    // A second add replaces the entry, end and item.
    mgr.AddSpellCooldown(kSpellPlain, 5, kNow + 3000);
    CHECK_EQ(End(mgr, kSpellPlain), int64(kNow + 3000));
    CHECK_EQ(ItemOf(mgr, kSpellPlain), 5u);
    CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(1));

    // KEPT: the item id is held as uint16, so 70000 is kept as 70000 - 65536 = 4464.
    mgr.AddSpellCooldown(kSpellCat, 70000, kNow + 3000);
    CHECK_EQ(ItemOf(mgr, kSpellCat), 4464u);
}

// A cooldown runs to its millisecond, is saved as the next whole second and loads no shorter than it was.
TEST(SpellCooldownMgr_APartOfASecondCountsAndIsSavedRoundedUp)
{
    SeedStores();
    SpellCooldownMgr mgr;
    mgr.AddSpellCooldown(kSpellPlain, 0, kNow + 5500);
    CHECK(mgr.HasSpellCooldown(kSpellPlain, kNow + 5400));
    CHECK(mgr.HasSpellCooldown(kSpellPlain, kNow + 5499));
    CHECK(!mgr.HasSpellCooldown(kSpellPlain, kNow + 5500));
    CHECK_EQ(mgr.GetSpellCooldownDelayMs(kSpellPlain, kNow + 5400), int64(100));

    TickGuard::ResetViolations();
    FakeConnection query(CharacterDatabase);
    FakeConnection async(CharacterDatabase);
    SqlResultQueue results;
    AttachedFakes attached(CharacterDatabase, &query, &async, &results, /*asyncWrites*/ true);
    {
        TickGuard::Scope scope;
        mgr.SaveToDB(kGuid, kNow);
    }
    CharacterDatabase.ExecuteQueuedForTest();
    REQUIRE(async.executed.size() == size_t(2));
    CHECK_STR(async.executed[1], InsertSql(kSpellPlain, 0, kNow + 6000));   // 5.5 s up to 6 s

    SpellCooldownMgr loaded;
    FakeQueryResult result(FakeRows{ CooldownRow(kSpellPlain, 0, kNow + 6000) });
    REQUIRE(result.NextRow());
    loaded.LoadRow(SpellCooldownRepository::ReadRow(result.Fetch()), kNow + 100, kGuid);
    CHECK_EQ(End(loaded, kSpellPlain), kNow + 6000);
}

// A day cooldown ends at a daily reset: the first after now ends the first day, whatever reset is given.
TEST(SpellCooldownMgr_ADayCooldownEndsAtADailyReset)
{
    int64 const day = int64(DAY) * IN_MILLISECONDS;
    int64 const reset = kNow + 5 * int64(HOUR) * IN_MILLISECONDS;
    CHECK_EQ(SpellCooldownMgr::DayCooldownEndMs(kNow, reset, 1000), reset);
    CHECK_EQ(SpellCooldownMgr::DayCooldownEndMs(kNow, reset, 3000), reset + 2 * day);
    CHECK_EQ(SpellCooldownMgr::DayCooldownEndMs(kNow, reset, 7000), reset + 6 * day);
    // a reset that has passed, or falls now, stands for the one a day after it
    CHECK_EQ(SpellCooldownMgr::DayCooldownEndMs(kNow, kNow - 1000, 1000), kNow - 1000 + day);
    CHECK_EQ(SpellCooldownMgr::DayCooldownEndMs(kNow, kNow, 1000), kNow + day);
}

// A cast in a day category holds every spell of it to the reset; no aura or spell mod touches the days, the arena
// reset keeps it and it is loaded as saved.
TEST(SpellCooldownMgr_ADayCategoryCooldownIsDaysNotMilliseconds)
{
    SeedStores();
    int64 const reset = kNow + 5 * int64(HOUR) * IN_MILLISECONDS;
    int64 const week = reset + 6 * int64(DAY) * IN_MILLISECONDS;

    SpellCooldownMgr mgr;
    Wire wire;
    wire.modZero = true;
    SpellCooldownMgr::CastInputs inputs = wire.Inputs();
    inputs.nextDailyResetMs = reset;
    inputs.categoryReduction = [](uint32) { return int32(100000); };
    mgr.AddSpellAndCategoryCooldowns(s_week, 0, kNow, inputs);

    CHECK(wire.events.empty());
    CHECK_EQ(End(mgr, kSpellWeek), week);
    CHECK_EQ(End(mgr, kSpellDay), week);

    mgr.RemoveArenaSpellCooldowns(wire.Clear());
    CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(2));

    TickGuard::ResetViolations();
    FakeConnection query(CharacterDatabase);
    FakeConnection async(CharacterDatabase);
    SqlResultQueue results;
    AttachedFakes attached(CharacterDatabase, &query, &async, &results, /*asyncWrites*/ true);
    {
        TickGuard::Scope scope;
        mgr.SaveToDB(kGuid, kNow);
    }
    CharacterDatabase.ExecuteQueuedForTest();
    REQUIRE(async.executed.size() == size_t(3));                            // seven days are saved
    CHECK_STR(async.executed[1], InsertSql(kSpellDay, 0, week));

    SpellCooldownMgr loaded;
    FakeQueryResult result(FakeRows{ CooldownRow(kSpellDay, 0, week) });
    REQUIRE(result.NextRow());
    loaded.LoadRow(SpellCooldownRepository::ReadRow(result.Fetch()), kNow + 1000, kGuid);
    CHECK(loaded.HasSpellCooldown(kSpellDay, week - 1));
    CHECK(!loaded.HasSpellCooldown(kSpellDay, week));
}

TEST(SpellCooldownMgr_PutKeepsTheWholeEntryAndReplacesOne)
{
    SpellCooldownMgr mgr;
    SpellCooldown noted;
    noted.endMs = kNow + 6400;
    noted.itemid = 7;

    // Put on a spell with none: the entry as given.
    mgr.PutSpellCooldown(kSpellPlain, noted);
    CHECK_EQ(End(mgr, kSpellPlain), int64(kNow + 6400));
    CHECK_EQ(ItemOf(mgr, kSpellPlain), 7u);

    // Put over a later add: the noted entry wins, and no other spell gains one.
    mgr.AddSpellCooldown(kSpellPlain, 0, kNow + 30000);
    mgr.PutSpellCooldown(kSpellPlain, noted);
    CHECK_EQ(End(mgr, kSpellPlain), int64(kNow + 6400));
    CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(1));
}

// The DBC path: no item (or an item whose prototype is missing), so the category and both
// recovery times come from the spell's rows. kSpellCat: category 9301, recovery 10000 ms,
// category recovery 30000 ms; the spell mods leave the values alone here.
TEST(SpellCooldownMgr_SpellAndCategoryCooldownsFromTheDbc)
{
    SeedStores();

    {
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_cat, 0, kNow, wire.Inputs());
        // Item 0: no lookup. Mods on recovery then category recovery, each once, with the DBC
        // values. recTime = now + 10000/1000 = now + 10; catrecTime = now + 30000/1000 = now + 30.
        CheckEvents(wire.events, { "mod 93002 10000", "mod 93002 30000" }, __LINE__);
        CHECK_EQ(End(mgr, kSpellCat), int64(kNow + 10000));
        // The category set {93002, 93003, 93004} minus the spell itself: both at catrecTime.
        CHECK_EQ(End(mgr, kSpellCatB), int64(kNow + 30000));
        CHECK_EQ(End(mgr, kSpellCatC), int64(kNow + 30000));
        CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(3));
        CHECK_EQ(ItemOf(mgr, kSpellCat), 0u);
        CHECK_EQ(ItemOf(mgr, kSpellCatB), 0u);
    }
    {
        // Item 777 whose prototype the lookup does not know: looked up once, then the DBC
        // values; every entry carries the item.
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_cat, 777, kNow, wire.Inputs());
        CheckEvents(wire.events, { "item 777", "mod 93002 10000", "mod 93002 30000" }, __LINE__);
        CHECK_EQ(End(mgr, kSpellCat), int64(kNow + 10000));
        CHECK_EQ(End(mgr, kSpellCatC), int64(kNow + 30000));
        CHECK_EQ(ItemOf(mgr, kSpellCat), 777u);
        CHECK_EQ(ItemOf(mgr, kSpellCatB), 777u);
        CHECK_EQ(ItemOf(mgr, kSpellCatC), 777u);
    }
    {
        // No category (kSpellPlain, category 0, recovery 8000): the spell alone, one mod call.
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_plain, 0, kNow, wire.Inputs());
        CheckEvents(wire.events, { "mod 93001 8000" }, __LINE__);
        CHECK_EQ(End(mgr, kSpellPlain), int64(kNow + 8000));
        CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(1));
    }
    {
        // Category recovery only (kSpellCatOnly: category 9301, category recovery 5000, recovery
        // 0): one mod call; recTime = rec ? ... : catrecTime, so the spell and the three
        // members all end at now + 5 (the spell is not in the set, so nothing is skipped).
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_catOnly, 0, kNow, wire.Inputs());
        CheckEvents(wire.events, { "mod 93008 5000" }, __LINE__);
        CHECK_EQ(End(mgr, kSpellCatOnly), int64(kNow + 5000));
        CHECK_EQ(End(mgr, kSpellCat), int64(kNow + 5000));
        CHECK_EQ(End(mgr, kSpellCatB), int64(kNow + 5000));
        CHECK_EQ(End(mgr, kSpellCatC), int64(kNow + 5000));
        CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(4));
    }
    {
        // A category but no category recovery (kSpellCatNoCatRec: category 9301, recovery 6000):
        // `cat && catrec > 0` is false, so the spell alone at now + 6 -- the members get nothing
        // (catrecTime is 0 here).
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_catNoCatRec, 0, kNow, wire.Inputs());
        CheckEvents(wire.events, { "mod 93009 6000" }, __LINE__);
        CHECK_EQ(End(mgr, kSpellCatNoCatRec), int64(kNow + 6000));
        CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(1));
    }
    {
        // Nothing at all (kSpellNone): recovery 0 and category recovery 0, no mod call, and
        // "no cooldown after applying spell mods" returns with the map untouched.
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_none, 0, kNow, wire.Inputs());
        CHECK(wire.events.empty());
        CHECK(mgr.GetSpellCooldownMap().empty());
    }
    {
        // A category that has no set in the store: the spell only.
        SpellCategoriesEntry missingCategory = { kCategoryMissing, 0, 0, 0, 0, 0 };
        sSpellCategoriesStore.SetEntry(93503, &missingCategory);
        SpellRowStorage storage = {};
        SpellEntry* spell = reinterpret_cast<SpellEntry*>(storage.bytes);
        spell->ID = 93020;
        spell->CategoriesID = 93503;
        spell->CooldownsID = 93602;         // recovery 10000, category recovery 30000
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(spell, 0, kNow, wire.Inputs());
        sSpellCategoriesStore.SetEntry(93503, NULL);
        CHECK_EQ(End(mgr, 93020), int64(kNow + 10000));
        CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(1));
    }
}

// The item path: an item's spell slot overrides the DBC when either of its times is set.
TEST(SpellCooldownMgr_ItemPrototypeOverridesTheDbc)
{
    SeedStores();

    ItemPrototype proto = ItemPrototype();
    // Slot 0 names another spell; slot 2 names kSpellCat with its own times and category.
    proto.Spells[0].SpellId = kSpellPlain;
    proto.Spells[0].SpellCooldown = 1000;
    proto.Spells[0].SpellCategoryCooldown = 1000;
    proto.Spells[2].SpellId = kSpellCat;
    proto.Spells[2].SpellCategory = kCategory;
    proto.Spells[2].SpellCooldown = 4000;
    proto.Spells[2].SpellCategoryCooldown = 20000;

    {
        SpellCooldownMgr mgr;
        Wire wire;
        wire.items.known.push_back(std::make_pair(800u, &proto));
        mgr.AddSpellAndCategoryCooldowns(s_cat, 800, kNow, wire.Inputs());
        // Slot 2 matches: cat 9301, rec 4000, catrec 20000; the DBC is not read.
        // recTime = now + 4, catrecTime = now + 20.
        CheckEvents(wire.events, { "item 800", "mod 93002 4000", "mod 93002 20000" }, __LINE__);
        CHECK_EQ(End(mgr, kSpellCat), int64(kNow + 4000));
        CHECK_EQ(End(mgr, kSpellCatB), int64(kNow + 20000));
        CHECK_EQ(End(mgr, kSpellCatC), int64(kNow + 20000));
        CHECK_EQ(ItemOf(mgr, kSpellCatB), 800u);
    }
    {
        // The slot says -1 and -1: no cooldown found there, so the DBC values (10000/30000).
        ItemPrototype unset = proto;
        unset.Spells[2].SpellCooldown = -1;
        unset.Spells[2].SpellCategoryCooldown = -1;
        unset.Spells[2].SpellCategory = 0;
        SpellCooldownMgr mgr;
        Wire wire;
        wire.items.known.push_back(std::make_pair(801u, &unset));
        mgr.AddSpellAndCategoryCooldowns(s_cat, 801, kNow, wire.Inputs());
        CheckEvents(wire.events, { "item 801", "mod 93002 10000", "mod 93002 30000" }, __LINE__);
        CHECK_EQ(End(mgr, kSpellCat), int64(kNow + 10000));
        CHECK_EQ(End(mgr, kSpellCatB), int64(kNow + 30000));
    }
    {
        // The slot says 0 and -1: 0 is "found" (not < 0), so the DBC is skipped; the slot's
        // category 0, no mod call (neither value > 0), -1 becomes 0, and nothing is added.
        ItemPrototype zero = proto;
        zero.Spells[2].SpellCooldown = 0;
        zero.Spells[2].SpellCategoryCooldown = -1;
        zero.Spells[2].SpellCategory = 0;
        SpellCooldownMgr mgr;
        Wire wire;
        wire.items.known.push_back(std::make_pair(802u, &zero));
        mgr.AddSpellAndCategoryCooldowns(s_cat, 802, kNow, wire.Inputs());
        CheckEvents(wire.events, { "item 802" }, __LINE__);
        CHECK(mgr.GetSpellCooldownMap().empty());
    }
    {
        // The item's slots do not name the spell: the DBC values.
        SpellCooldownMgr mgr;
        Wire wire;
        wire.items.known.push_back(std::make_pair(800u, &proto));
        mgr.AddSpellAndCategoryCooldowns(s_catOnly, 800, kNow, wire.Inputs());
        CheckEvents(wire.events, { "item 800", "mod 93008 5000" }, __LINE__);
        CHECK_EQ(End(mgr, kSpellCatOnly), int64(kNow + 5000));
    }
}

// infinityCooldown: the end is now + MONTH (2592000) for whichever time is set, the spell mods
// and the ranged path are not consulted, and nothing is added when neither time is set.
TEST(SpellCooldownMgr_InfinityCooldown)
{
    SeedStores();
    CHECK_EQ(SpellCooldownMgr::infinityCooldownDelay, 2592000u);
    CHECK_EQ(SpellCooldownMgr::infinityCooldownDelayCheck, 1296000u);
    const int64 infinity = kNow + 2592000000;

    {
        // Both set: recTime = catrecTime = now + MONTH.
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_cat, 0, kNow, wire.Inputs(), true);
        CHECK(wire.events.empty());
        CHECK_EQ(End(mgr, kSpellCat), infinity);
        CHECK_EQ(End(mgr, kSpellCatB), infinity);
        CHECK_EQ(End(mgr, kSpellCatC), infinity);
    }
    {
        // Recovery only: the spell at now + MONTH; category recovery 0 gives catrecTime 0 and
        // no category.
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_plain, 0, kNow, wire.Inputs(), true);
        CHECK_EQ(End(mgr, kSpellPlain), infinity);
        CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(1));
    }
    {
        // Category recovery only: recTime falls back to catrecTime = now + MONTH.
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_catOnly, 0, kNow, wire.Inputs(), true);
        CHECK_EQ(End(mgr, kSpellCatOnly), infinity);
        CHECK_EQ(End(mgr, kSpellCat), infinity);
        CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(4));
    }
    {
        // Neither: both 0, nothing added. The ranged path is not taken either (it is in the
        // other branch), even for category 76 with an auto-repeat fact and an attack time.
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_none, 0, kNow, wire.Inputs(true, 3000), true);
        mgr.AddSpellAndCategoryCooldowns(s_ranged76, 0, kNow, wire.Inputs(true, 3000), true);
        CHECK(wire.events.empty());
        CHECK(mgr.GetSpellCooldownMap().empty());
    }
}

// "Shoot spells used equipped item cooldown values": with no recovery and no category recovery,
// category 76 or an auto-repeat ranged spell other than Auto Shot (75) takes the ranged attack
// time as its recovery, and the spell mods apply to it.
TEST(SpellCooldownMgr_RangedAttackTimePath)
{
    SeedStores();

    {
        // Category 76: rec = 2500 -> one mod call with 2500 -> recTime = now + 2500/1000 = now + 2.
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_ranged76, 0, kNow, wire.Inputs(false, 2500));
        CheckEvents(wire.events, { "mod 93006 2500" }, __LINE__);
        CHECK_EQ(End(mgr, kSpellRanged76), int64(kNow + 2000));
        CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(1));      // category 76, catrec 0: no category loop
    }
    {
        // Auto-repeat ranged, not Auto Shot: the same.
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_autoRepeat, 0, kNow, wire.Inputs(true, 2500));
        CheckEvents(wire.events, { "mod 93007 2500" }, __LINE__);
        CHECK_EQ(End(mgr, kSpellAutoRepeat), int64(kNow + 2000));
    }
    {
        // Not auto-repeat, not category 76: no cooldown at all, whatever the attack time.
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_autoRepeat, 0, kNow, wire.Inputs(false, 2500));
        CHECK(wire.events.empty());
        CHECK(mgr.GetSpellCooldownMap().empty());
    }
    {
        // Auto Shot itself is excluded: no cooldown.
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_autoShot, 0, kNow, wire.Inputs(true, 2500));
        CHECK(wire.events.empty());
        CHECK(mgr.GetSpellCooldownMap().empty());
    }
    {
        // A spell with its own recovery ignores the attack time (rec 8000 is not <= 0).
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_plain, 0, kNow, wire.Inputs(true, 2500));
        CheckEvents(wire.events, { "mod 93001 8000" }, __LINE__);
        CHECK_EQ(End(mgr, kSpellPlain), int64(kNow + 8000));
    }
    {
        // An auto-repeat ranged spell whose row names a category that has a set, and no recovery
        // times: the attack time is the spell's own recovery, not a category recovery, so the
        // members of 9301 get nothing. Category 9301 (row 93501; 93013 is not in the set), recovery
        // and category recovery 0 (no cooldown row), auto-repeat and not Auto Shot, so rec = 2500:
        // one mod call with 2500, recTime = now + 2500/1000 = now + 2, catrecTime = 0, and
        // `cat && catrec > 0` is false -- the spell alone.
        SpellRowStorage storage = {};
        SpellEntry* spell = reinterpret_cast<SpellEntry*>(storage.bytes);
        spell->ID = 93013;
        spell->CategoriesID = 93501;        // category 9301; 93013 is not in its set
        spell->CooldownsID = 0;
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(spell, 0, kNow, wire.Inputs(true, 2500));
        CheckEvents(wire.events, { "mod 93013 2500" }, __LINE__);
        CHECK_EQ(End(mgr, 93013), int64(kNow + 2000));
        CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(1));
    }
    {
        // The ranged filler keeps whole seconds: an attack time under one truncates to now + 0 -- rec is non-zero, so
        // recTime = now, which is > 0 and is stored: a cooldown that is already over.
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.AddSpellAndCategoryCooldowns(s_ranged76, 0, kNow, wire.Inputs(false, 999));
        CHECK_EQ(End(mgr, kSpellRanged76), int64(kNow));
        CHECK(!mgr.HasSpellCooldown(kSpellRanged76, kNow));
    }
}

// The spell-mod callback is in/out on the value, called for the recovery (when > 0) and then
// for the category recovery (when > 0), each with the spell's id.
TEST(SpellCooldownMgr_SpellModCallbackInOutAndCount)
{
    SeedStores();

    {
        // Halving: 10000 -> 5000 (now + 5), 30000 -> 15000 (now + 15).
        SpellCooldownMgr mgr;
        Wire wire;
        wire.modHalves = true;
        mgr.AddSpellAndCategoryCooldowns(s_cat, 0, kNow, wire.Inputs());
        CheckEvents(wire.events, { "mod 93002 10000", "mod 93002 30000" }, __LINE__);
        CHECK_EQ(End(mgr, kSpellCat), int64(kNow + 5000));
        CHECK_EQ(End(mgr, kSpellCatB), int64(kNow + 15000));
    }
    {
        // Raising: 10000 + 2345 = 12345 -> now + 12345 ms; 30000 + 2345 = 32345.
        SpellCooldownMgr mgr;
        Wire wire;
        wire.modDelta = 2345;
        mgr.AddSpellAndCategoryCooldowns(s_cat, 0, kNow, wire.Inputs());
        CHECK_EQ(End(mgr, kSpellCat), int64(kNow + 12345));
        CHECK_EQ(End(mgr, kSpellCatC), int64(kNow + 32345));
    }
    {
        // To zero: both 0 after the mods -> "no cooldown after applying spell mods", nothing
        // added, and both calls were still made.
        SpellCooldownMgr mgr;
        Wire wire;
        wire.modZero = true;
        mgr.AddSpellAndCategoryCooldowns(s_cat, 0, kNow, wire.Inputs());
        CheckEvents(wire.events, { "mod 93002 10000", "mod 93002 30000" }, __LINE__);
        CHECK(mgr.GetSpellCooldownMap().empty());
    }
    {
        // Below zero: -12000 + 10000 = -2000 and -12000 + 30000 = 18000. The negative recovery
        // becomes 0, so recTime = catrecTime = now + 18 for the spell and the members.
        SpellCooldownMgr mgr;
        Wire wire;
        wire.modDelta = -12000;
        mgr.AddSpellAndCategoryCooldowns(s_cat, 0, kNow, wire.Inputs());
        CHECK_EQ(End(mgr, kSpellCat), int64(kNow + 18000));
        CHECK_EQ(End(mgr, kSpellCatB), int64(kNow + 18000));
    }
    {
        // The category recovery pushed below zero: -40000 + 30000 = -10000 -> 0 after the
        // replace; the recovery -40000 + 10000 = -30000 -> 0 as well: nothing added.
        SpellCooldownMgr mgr;
        Wire wire;
        wire.modDelta = -40000;
        mgr.AddSpellAndCategoryCooldowns(s_cat, 0, kNow, wire.Inputs());
        CHECK_EQ(wire.events.size(), size_t(2));
        CHECK(mgr.GetSpellCooldownMap().empty());
    }
    {
        // A recovery raised from the ranged path is modded like any other: 2500 -> 7000 (now + 7).
        SpellCooldownMgr mgr;
        Wire wire;
        wire.modSet = 7000;
        mgr.AddSpellAndCategoryCooldowns(s_ranged76, 0, kNow, wire.Inputs(false, 2500));
        CheckEvents(wire.events, { "mod 93006 2500" }, __LINE__);
        CHECK_EQ(End(mgr, kSpellRanged76), int64(kNow + 7000));
    }
}

// The cooldown event: the spell id and the owner, reported after the cooldowns are added -- and
// reported even when there is none ("possible 0").
TEST(SpellCooldownMgr_SendCooldownEventAddsThenReportsTheEvent)
{
    SeedStores();
    const ObjectGuid owner(kOwnerRaw);

    {
        SpellCooldownMgr mgr;
        Wire wire;
        bool storedAtTheEvent = false;
        CooldownEventSink record = wire.Event();
        mgr.SendCooldownEvent(s_cat, 0, kNow, wire.Inputs(), owner, [&](CooldownEventFact const& fact)
        {
            storedAtTheEvent = End(mgr, kSpellCat) == int64(kNow + 10000) && End(mgr, kSpellCatB) == int64(kNow + 30000);
            record(fact);
        });
        CheckEvents(wire.events, { "mod 93002 10000", "mod 93002 30000", "event 93002 0100ff0000a5003c" }, __LINE__);
        CHECK(storedAtTheEvent);
        CHECK_EQ(End(mgr, kSpellCat), int64(kNow + 10000));
        CHECK_EQ(End(mgr, kSpellCatB), int64(kNow + 30000));
    }
    {
        // No cooldown: the event is still reported.
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.SendCooldownEvent(s_none, 0, kNow, wire.Inputs(), owner, wire.Event());
        CheckEvents(wire.events, { "event 93005 0100ff0000a5003c" }, __LINE__);
        CHECK(mgr.GetSpellCooldownMap().empty());
    }
    {
        // The item reaches the add (not the event).
        SpellCooldownMgr mgr;
        Wire wire;
        mgr.SendCooldownEvent(s_plain, 555, kNow, wire.Inputs(), owner, wire.Event());
        CheckEvents(wire.events, { "item 555", "mod 93001 8000", "event 93001 0100ff0000a5003c" }, __LINE__);
        CHECK_EQ(ItemOf(mgr, kSpellPlain), 555u);
    }
}

TEST(SpellCooldownMgr_RemoveOneAndACategory)
{
    SeedStores();

    SpellCooldownMgr mgr;
    Wire wire;
    mgr.AddSpellCooldown(kSpellPlain, 0, kNow + 10000);
    mgr.AddSpellCooldown(kSpellUnknown, 0, kNow + 10000);

    // Without update: erased, no clear.
    mgr.RemoveSpellCooldown(kSpellPlain, false, wire.Clear());
    CHECK_EQ(End(mgr, kSpellPlain), int64(-1));
    CHECK(wire.events.empty());

    // With update: erased, one clear for the spell.
    mgr.RemoveSpellCooldown(kSpellUnknown, true, wire.Clear());
    CHECK(mgr.GetSpellCooldownMap().empty());
    CheckEvents(wire.events, { "clear 93999" }, __LINE__);

    // KEPT: with update the clear goes even when the spell had no cooldown.
    wire.events.clear();
    mgr.RemoveSpellCooldown(12345, true, wire.Clear());
    CheckEvents(wire.events, { "clear 12345" }, __LINE__);

    // A category: every entry whose spell is in the category's set, in map (spell id) order.
    // kSpellCatOnly is in category 9301 by its row but not in the set, so it stays.
    wire.events.clear();
    mgr.AddSpellCooldown(kSpellCatC, 0, kNow + 30000);
    mgr.AddSpellCooldown(kSpellCat, 0, kNow + 10000);
    mgr.AddSpellCooldown(kSpellCatB, 0, kNow + 30000);
    mgr.AddSpellCooldown(kSpellCatOnly, 0, kNow + 5000);
    mgr.AddSpellCooldown(kSpellPlain, 0, kNow + 8000);
    mgr.RemoveSpellCategoryCooldown(kCategory, false, wire.Clear());
    CHECK(wire.events.empty());
    CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(2));
    CHECK_EQ(End(mgr, kSpellCatOnly), int64(kNow + 5000));
    CHECK_EQ(End(mgr, kSpellPlain), int64(kNow + 8000));

    mgr.AddSpellCooldown(kSpellCatC, 0, kNow + 30000);
    mgr.AddSpellCooldown(kSpellCat, 0, kNow + 10000);
    mgr.AddSpellCooldown(kSpellCatB, 0, kNow + 30000);
    mgr.RemoveSpellCategoryCooldown(kCategory, true, wire.Clear());
    CheckEvents(wire.events, { "clear 93002", "clear 93003", "clear 93004" }, __LINE__);
    CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(2));

    // Only the members that have a cooldown are cleared.
    wire.events.clear();
    mgr.AddSpellCooldown(kSpellCatB, 0, kNow + 30000);
    mgr.RemoveSpellCategoryCooldown(kCategory, true, wire.Clear());
    CheckEvents(wire.events, { "clear 93003" }, __LINE__);

    // A category with no set: nothing, even with update.
    wire.events.clear();
    mgr.RemoveSpellCategoryCooldown(kCategoryMissing, true, wire.Clear());
    CHECK(wire.events.empty());
    CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(2));
}

// The arena reset removes, and clears on the client, every cooldown whose spell exists and has
// both recovery times at most 15 minutes (900000 ms); the rest stay.
TEST(SpellCooldownMgr_RemoveArenaSpellCooldownsFifteenMinuteRule)
{
    SeedStores();

    SpellCooldownMgr mgr;
    Wire wire;
    mgr.AddSpellCooldown(kSpellPlain, 0, kNow + 8000);             // 8000 / 0: removed
    mgr.AddSpellCooldown(kSpellNone, 0, kNow + 8000);              // 0 / 0: removed
    mgr.AddSpellCooldown(kSpellArena15, 0, kNow + 900000);         // exactly 900000: removed (<=)
    mgr.AddSpellCooldown(kSpellArenaLong, 0, kNow + 900000);       // 900001: stays
    mgr.AddSpellCooldown(kSpellArenaCatLong, 0, kNow + 900000);    // category 900001: stays
    mgr.AddSpellCooldown(kSpellUnknown, 0, kNow + 900000);         // no spell row: stays

    mgr.RemoveArenaSpellCooldowns(wire.Clear());

    CheckEvents(wire.events, { "clear 93001", "clear 93005", "clear 93010" }, __LINE__);
    CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(3));
    CHECK_EQ(End(mgr, kSpellArenaLong), int64(kNow + 900000));
    CHECK_EQ(End(mgr, kSpellArenaCatLong), int64(kNow + 900000));
    CHECK_EQ(End(mgr, kSpellUnknown), int64(kNow + 900000));
}

// The clear of every cooldown: one report with the owner and every spell id in map (spell id)
// order, made while the map still holds them, and the map is empty after it.
TEST(SpellCooldownMgr_RemoveAllReportsOneClearWithEverySpell)
{
    SeedStores();
    const ObjectGuid owner(kOwnerRaw);

    SpellCooldownMgr mgr;
    Wire wire;

    // Empty: no report.
    mgr.RemoveAllSpellCooldown(owner, wire.Cleared(mgr));
    CHECK(wire.events.empty());

    mgr.AddSpellCooldown(kSpellUnknown, 0, kNow + 1000);
    mgr.AddSpellCooldown(kSpellPlain, 0, kNow + 1000);
    mgr.AddSpellCooldown(kSpellCatB, 7, kNow - 5000);              // expired entries are listed too
    mgr.RemoveAllSpellCooldown(owner, wire.Cleared(mgr));
    CheckEvents(wire.events, { "cleared 0100ff0000a5003c [93001 93003 93999] held 3" }, __LINE__);
    CHECK(mgr.GetSpellCooldownMap().empty());

    wire.events.clear();
    mgr.AddSpellCooldown(kSpellPlain, 0, kNow + 1000);
    mgr.RemoveAllSpellCooldown(ObjectGuid(uint64(0x2A)), wire.Cleared(mgr));
    CheckEvents(wire.events, { "cleared 000000000000002a [93001] held 1" }, __LINE__);
    CHECK(mgr.GetSpellCooldownMap().empty());
}

namespace
{
    /// The empty-callback cases end the process on their assertion, so they run only when
    /// MANGOS_TESTS_ABORT_CASE names them (CheckAbortCase.cmake); any other run returns at once.
    bool AbortCaseSelected(char const* name)
    {
        char const* selected = std::getenv("MANGOS_TESTS_ABORT_CASE");
        if (!selected || std::strcmp(selected, name) != 0)
        {
            return false;
        }
#ifdef _MSC_VER
        _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
        return true;
    }
}

TEST(SpellCooldownMgr_EmptyEventCallbackAsserts)
{
    if (!AbortCaseSelected("SpellCooldownMgr_EmptyEventCallbackAsserts"))
    {
        return;
    }
    SeedStores();
    SpellCooldownMgr mgr;
    Wire wire;
    mgr.SendCooldownEvent(s_none, 0, kNow, wire.Inputs(), ObjectGuid(kOwnerRaw), CooldownEventSink());
    testing::ReportFailure(__FILE__, __LINE__, "the empty cooldown event callback passed the assertion");
}

TEST(SpellCooldownMgr_EmptyClearedCallbackAsserts)
{
    if (!AbortCaseSelected("SpellCooldownMgr_EmptyClearedCallbackAsserts"))
    {
        return;
    }
    SeedStores();
    SpellCooldownMgr mgr;
    mgr.AddSpellCooldown(kSpellPlain, 0, kNow + 1000);
    mgr.RemoveAllSpellCooldown(ObjectGuid(kOwnerRaw), CooldownsClearedSink());
    testing::ReportFailure(__FILE__, __LINE__, "the empty clear callback passed the assertion");
}

// The login's rows, one at a time: an unknown spell is skipped (and logged), an end at or before
// the clock is skipped, the rest are added -- over whatever was set before the load.
TEST(SpellCooldownMgr_LoadRowSkipsUnknownSpellsAndExpiredRows)
{
    SeedStores();

    SpellCooldownMgr mgr;
    // "Some cooldowns can be already set at aura loading": one the rows replace, one they skip.
    mgr.AddSpellCooldown(kSpellPlain, 9, kNow + 5000);
    mgr.AddSpellCooldown(kSpellCat, 3, kNow + 50000);

    FakeQueryResult result(FakeRows
    {
        CooldownRow(kSpellPlain, 0, kNow + 100000),                // added, replaces the aura's one
        CooldownRow(kSpellUnknown, 5, kNow + 100000),              // no spell row: skipped
        CooldownRow(kSpellCat, 700, kNow),                      // at the clock: expired, skipped
        CooldownRow(kSpellCatB, 0, kNow - 1000),                   // before the clock: skipped
        CooldownRow(kSpellCatC, 70000, kNow + 1000),               // added; the item kept as uint16: 4464
        CooldownRow(kSpellNone, 12, kNow + 2592000000),            // an infinity mark loads like any end
    });
    REQUIRE(result.NextRow());
    do
    {
        mgr.LoadRow(SpellCooldownRepository::ReadRow(result.Fetch()), kNow, kGuid);
    }
    while (result.NextRow());

    CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(4));
    CHECK_EQ(End(mgr, kSpellPlain), int64(kNow + 100000));
    CHECK_EQ(ItemOf(mgr, kSpellPlain), 0u);
    CHECK_EQ(End(mgr, kSpellCat), int64(kNow + 50000));            // untouched by its expired row
    CHECK_EQ(ItemOf(mgr, kSpellCat), 3u);
    CHECK_EQ(End(mgr, kSpellCatB), int64(-1));
    CHECK_EQ(End(mgr, kSpellCatC), int64(kNow + 1000));
    CHECK_EQ(ItemOf(mgr, kSpellCatC), 4464u);
    CHECK_EQ(End(mgr, kSpellNone), int64(kNow + 2592000000));
    CHECK_EQ(End(mgr, kSpellUnknown), int64(-1));

    // The clock is the parameter: the same row one second later is expired.
    SpellCooldownMgr later;
    FakeQueryResult one(FakeRows{ CooldownRow(kSpellPlain, 0, kNow + 100000) });
    REQUIRE(one.NextRow());
    later.LoadRow(SpellCooldownRepository::ReadRow(one.Fetch()), kNow + 100000, kGuid);
    CHECK(later.GetSpellCooldownMap().empty());
}

// The save: DELETE the character's rows, then per entry in map order: an end at or before the
// clock is erased, an end up to now + MONTH/2 (1296000) is INSERTed, a later one (an infinity
// mark) is kept and not saved.
TEST(SpellCooldownMgr_SaveWritesTheActiveCooldownsAndForgetsTheExpired)
{
    SeedStores();

    SpellCooldownMgr mgr;
    mgr.AddSpellCooldown(kSpellPlain, 0, kNow + 30000);            // saved
    mgr.AddSpellCooldown(kSpellCat, 0, kNow);                   // at the clock: erased
    mgr.AddSpellCooldown(kSpellCatB, 0, kNow - 10000);             // before: erased
    mgr.AddSpellCooldown(kSpellCatC, 0, kNow + 1296000000);        // exactly the check: saved
    mgr.AddSpellCooldown(kSpellNone, 0, kNow + 1296001000);        // one past: kept, not saved
    mgr.AddSpellCooldown(kSpellArena15, 0, kNow + 2592000000);     // an infinity mark: kept, not saved
    mgr.AddSpellCooldown(kSpellUnknown, 777, kNow + 1000);         // saved, with its item

    const std::vector<std::string> expected =
    {
        "DELETE FROM `character_spell_cooldown` WHERE `guid` = '42'",
        InsertSql(kSpellPlain, 0, kNow + 30000),                   // 1700000030
        InsertSql(kSpellCatC, 0, kNow + 1296000000),               // 1701296000
        InsertSql(kSpellUnknown, 777, kNow + 1000),                // 1700000001
    };
    CHECK_STR(expected[1], "INSERT INTO `character_spell_cooldown` (`guid`,`spell`,`item`,`time`) VALUES( '42', '93001', '0', '1700000030')");

    TickGuard::ResetViolations();
    FakeConnection query(CharacterDatabase);
    FakeConnection async(CharacterDatabase);
    SqlResultQueue results;
    AttachedFakes attached(CharacterDatabase, &query, &async, &results, /*asyncWrites*/ true);

    {
        TickGuard::Scope scope;
        mgr.SaveToDB(kGuid, kNow);
        CHECK_EQ(TickGuard::Violations(), 0u);
        CHECK_EQ(async.executed.size(), size_t(0));
        CHECK_EQ(query.executed.size(), size_t(0));
    }

    CharacterDatabase.ExecuteQueuedForTest();
    REQUIRE(async.executed.size() == expected.size());
    for (size_t i = 0; i < expected.size(); ++i)
    {
        CHECK_STR(async.executed[i], expected[i]);
    }
    CHECK_EQ(query.executed.size(), size_t(0));

    // The two expired entries are gone; the rest, saved or not, stay.
    CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(5));
    CHECK_EQ(End(mgr, kSpellCat), int64(-1));
    CHECK_EQ(End(mgr, kSpellCatB), int64(-1));
    CHECK_EQ(End(mgr, kSpellNone), int64(kNow + 1296001000));
    CHECK_EQ(End(mgr, kSpellArena15), int64(kNow + 2592000000));

    // The save has no "changed" state: a second one DELETEs and INSERTs again, against its own
    // clock. At now + 30 (the check now + 1296030): 93001 (now + 30) and 93999 (now + 1) are
    // erased, 93004 (now + 1296000) and 93005 (now + 1296001) are INSERTed, 93010 (now + 2592000)
    // stays unsaved.
    mgr.SaveToDB(kGuid, kNow + 30000);
    CharacterDatabase.ExecuteQueuedForTest();
    REQUIRE(async.executed.size() == size_t(7));
    CHECK_STR(async.executed[4], expected[0]);
    CHECK_STR(async.executed[5], expected[2]);
    CHECK_STR(async.executed[6], InsertSql(kSpellNone, 0, kNow + 1296001000));
    CHECK_EQ(mgr.GetSpellCooldownMap().size(), size_t(3));
    CHECK_EQ(End(mgr, kSpellPlain), int64(-1));
    CHECK_EQ(End(mgr, kSpellUnknown), int64(-1));
    CHECK_EQ(End(mgr, kSpellArena15), int64(kNow + 2592000000));
    CHECK_EQ(TickGuard::Violations(), 0u);
}

// The repository on its own: a login row read into its three values (the end through the 64-bit
// getter, as the load always read it); the owner's DELETE of every saved cooldown and one INSERT,
// queued, no blocking call.
TEST(SpellCooldownRepository_ReadRowAndStatements)
{
    FakeQueryResult result(FakeRows{ CooldownRow(93001, 777, kNow + 30000) });
    REQUIRE(result.NextRow());
    SpellCooldownRow row = SpellCooldownRepository::ReadRow(result.Fetch());
    CHECK_EQ(row.spell, 93001u);
    CHECK_EQ(row.item, 777u);
    CHECK_EQ(int64(row.end), kNow / 1000 + 30);

    TickGuard::ResetViolations();
    FakeConnection query(CharacterDatabase);
    FakeConnection async(CharacterDatabase);
    SqlResultQueue results;
    AttachedFakes attached(CharacterDatabase, &query, &async, &results, /*asyncWrites*/ true);

    {
        TickGuard::Scope scope;
        SpellCooldownRepository::DeleteAll(kGuid);
        SpellCooldownRepository::Insert(kGuid, 93001, 777, uint64(kNow / 1000 + 30));
        CHECK_EQ(TickGuard::Violations(), 0u);
    }
    CharacterDatabase.ExecuteQueuedForTest();
    REQUIRE(async.executed.size() == size_t(2));
    CHECK_STR(async.executed[0], "DELETE FROM `character_spell_cooldown` WHERE `guid` = '42'");
    CHECK_STR(async.executed[1], InsertSql(93001, 777, kNow + 30000));
    CHECK_EQ(query.executed.size(), size_t(0));
}

// The proc cooldown store: a row's hidden cooldown in milliseconds of the world timer, apart from the spell store.
// 3500 ms is refused at +3400 and free at +3600; the entry holds its start and length, so a clock past the 32-bit wrap
// reads the same; and a spell with no proc entry is free.
TEST(SpellCooldownMgr_ProcCooldownRunsItsMillisecondsAndWrapsSafely)
{
    SpellCooldownMgr mgr;
    CHECK(!mgr.HasProcCooldown(kSpellPlain, 1000));

    mgr.AddProcCooldown(kSpellPlain, 1000, 3500);
    CHECK(mgr.HasProcCooldown(kSpellPlain, 1000));
    CHECK(mgr.HasProcCooldown(kSpellPlain, 1000 + 3400));
    CHECK(mgr.HasProcCooldown(kSpellPlain, 1000 + 3499));
    CHECK(!mgr.HasProcCooldown(kSpellPlain, 1000 + 3500));
    CHECK(!mgr.HasProcCooldown(kSpellPlain, 1000 + 3600));
    CHECK(!mgr.HasProcCooldown(kSpellCat, 1000));
    // The spell store is untouched.
    CHECK(mgr.GetSpellCooldownMap().empty());
    CHECK(!mgr.HasSpellCooldown(kSpellPlain, kNow));

    // The timer wraps in the middle of the cooldown: started 1000 ms before the top of the 32-bit range.
    uint32 const top = 0xFFFFFFFFu - 1000u;
    mgr.AddProcCooldown(kSpellCat, top, 3500);
    CHECK(mgr.HasProcCooldown(kSpellCat, top + 500u));
    CHECK(mgr.HasProcCooldown(kSpellCat, top + 3400u));            // wrapped past 0
    CHECK(!mgr.HasProcCooldown(kSpellCat, top + 3600u));

    // A second add replaces the first.
    mgr.AddProcCooldown(kSpellPlain, 9000, 100);
    CHECK(!mgr.HasProcCooldown(kSpellPlain, 9200));
}

// Every clear of the spell store clears the proc store too: one spell, a category, the arena's, every cooldown.
TEST(SpellCooldownMgr_EveryClearOfTheSpellStoreClearsTheProcStore)
{
    SeedStores();
    const ObjectGuid owner(kOwnerRaw);
    SpellCooldownMgr mgr;
    Wire wire;

    // One spell (the harness's clear by call is this): even with no spell-store entry.
    mgr.AddProcCooldown(kSpellPlain, 5000, 3500);
    CHECK(mgr.HasProcCooldown(kSpellPlain, 5100));
    mgr.RemoveSpellCooldown(kSpellPlain, false, wire.Clear());
    CHECK(!mgr.HasProcCooldown(kSpellPlain, 5100));

    // A category: the spells of the category's set lose theirs, another spell keeps it.
    mgr.AddProcCooldown(kSpellCat, 5000, 3500);
    mgr.AddProcCooldown(kSpellPlain, 5000, 3500);
    mgr.RemoveSpellCategoryCooldown(kCategory, false, wire.Clear());
    CHECK(!mgr.HasProcCooldown(kSpellCat, 5100));
    CHECK(mgr.HasProcCooldown(kSpellPlain, 5100));

    // The arena's clear: every proc cooldown (all last seconds).
    mgr.AddProcCooldown(kSpellCat, 5000, 3500);
    mgr.RemoveArenaSpellCooldowns(wire.Clear());
    CHECK(!mgr.HasProcCooldown(kSpellCat, 5100));
    CHECK(!mgr.HasProcCooldown(kSpellPlain, 5100));

    // Every cooldown, with the spell store empty (no report then, and the proc store still clears).
    mgr.AddProcCooldown(kSpellPlain, 5000, 3500);
    mgr.RemoveAllSpellCooldown(owner, wire.Cleared(mgr));
    CHECK(!mgr.HasProcCooldown(kSpellPlain, 5100));
    CHECK(mgr.GetSpellCooldownMap().empty());
}

TEST(SpellCooldownMgr_ACastKeepingCooldownsNeitherWaitsOnThemNorStartsThem)
{
    SpellCooldownMgr mgr;
    mgr.AddSpellCooldown(93001, 0, kNow + 180000);
    mgr.AddSpellCooldown(93002, 0, kNow + 180000);
    std::vector<uint32> const ids = { 93002, 93001, 93003 };

    // The first id is free while the cast runs; what the cast starts is gone and what stood is back.
    bool ran = false;
    mgr.CastKeepingCooldowns(ids, [&]()
    {
        ran = true;
        CHECK(!mgr.HasSpellCooldown(93002, kNow));
        CHECK(mgr.HasSpellCooldown(93001, kNow));
        mgr.AddSpellCooldown(93001, 0, kNow + 900000);
        mgr.AddSpellCooldown(93002, 0, kNow + 900000);
        mgr.AddSpellCooldown(93003, 0, kNow + 900000);
    });
    CHECK(ran);
    CHECK_EQ(mgr.GetSpellCooldownDelayMs(93001, kNow), int64(180000));
    CHECK_EQ(mgr.GetSpellCooldownDelayMs(93002, kNow), int64(180000));
    CHECK(!mgr.HasSpellCooldown(93003, kNow));
}

TEST(SpellCooldownMgr_ACategoryCooldownAuraShortensTheCategorysCooldown)
{
    // recovery 10000 ms, category recovery 30000 ms: 20000 ms off leave the category 10 s, the spell its own 10 s
    SeedStores();
    Wire wire;
    SpellCooldownMgr mgr;
    SpellCooldownMgr::CastInputs inputs = wire.Inputs();
    inputs.categoryReduction = [](uint32 category) { return category == kCategory ? 20000 : 0; };
    mgr.AddSpellAndCategoryCooldowns(s_cat, 0, kNow, inputs);
    CHECK_EQ(End(mgr, kSpellCat), int64(kNow + 10000));
    CHECK_EQ(End(mgr, kSpellCatB), int64(kNow + 10000));

    // a reduction past the category's cooldown stops at 0: the spell's own cooldown stays
    SpellCooldownMgr past;
    inputs.categoryReduction = [](uint32) { return 40000; };
    past.AddSpellAndCategoryCooldowns(s_cat, 0, kNow, inputs);
    CHECK_EQ(End(past, kSpellCat), int64(kNow + 10000));
    CHECK_EQ(End(past, kSpellCatB), int64(-1));

    // an item that states 30000 ms as the spell's own and as the category's, as Hearthstone does, is shortened in both
    ItemPrototype proto = ItemPrototype();
    proto.Spells[0].SpellId = kSpellCat;
    proto.Spells[0].SpellCategory = kCategory;
    proto.Spells[0].SpellCooldown = 30000;
    proto.Spells[0].SpellCategoryCooldown = 30000;
    wire.items.known.push_back(std::make_pair(uint32(900), &proto));
    SpellCooldownMgr twice;
    inputs.categoryReduction = [](uint32) { return 20000; };
    twice.AddSpellAndCategoryCooldowns(s_cat, 900, kNow, inputs);
    CHECK_EQ(End(twice, kSpellCat), int64(kNow + 10000));
    CHECK_EQ(End(twice, kSpellCatB), int64(kNow + 10000));
    inputs.categoryReduction = [](uint32) { return 40000; };

    // a spell with a category cooldown alone, taken to 0, has none
    SpellCooldownMgr none;
    none.AddSpellAndCategoryCooldowns(s_catOnly, 0, kNow, inputs);
    CHECK(none.GetSpellCooldownMap().empty());
}
