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

/// Tests of the warlock's refresh files: affliction/EverlastingAffliction.cpp, affliction/Pandemic.cpp and the tick
/// row of affliction/DrainSoul.cpp: the rows they register, in the game's table and the golden too, and the legacy
/// row of 47422 gone; the chances of the two talents read from the client's data (33, 66, 100; 50, 100) and the rank
/// each is read from; Pandemic's strict threshold; the rolls at their ends; the tick row's doubling intact and its
/// refreshes not cast for a warlock with neither talent; the two script effects ending their effect. AuraHandle::Refresh
/// itself is tested in SpellScriptHooksTest. Rows run on bare Creatures (update fields allocated; no world, map,
/// template or AI) wherever they cast nothing. A cast of 47422 or 92931 needs a world: scenarios 1328 and 1329 record
/// them in play.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/warlock/affliction/DrainSoul.h"
#include "spells/classes/warlock/affliction/EverlastingAffliction.h"
#include "spells/classes/warlock/affliction/Pandemic.h"
#include "spells/classes/warlock/affliction/UnstableAffliction.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/ServerSpellStore.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace
{
    uint32 const CORRUPTION = 172;
    uint32 const DRAIN_SOUL = 1120;
    uint32 const EVERLASTING_REFRESH = 47422;
    uint32 const PANDEMIC_REFRESH = 92931;
    uint32 const EVERLASTING_RANK_1 = 47201;
    uint32 const EVERLASTING_RANK_2 = 47202;
    uint32 const EVERLASTING_RANK_3 = 47203;
    uint32 const PANDEMIC_RANK_1 = 85099;
    uint32 const PANDEMIC_RANK_2 = 85100;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            // The holders HoldAura put in the map and the engine did not remove are the test's own, and leave the
            // map first.
            ~BareCreature()
            {
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`, as Unit::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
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

    // A Spell.dbc row with only its id, which the contexts name; it is not in the spell store.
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

    // A holder's storage without its constructor, every byte 0: it has no aura and is only named by the contexts.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    ServerSpell s_everlasting[3];
    SpellAuraOptionsEntry s_everlastingOptions[3];
    ServerSpell s_pandemic[2];
    SpellEffectEntry s_drainSoulThird;

    // Puts the three ranks of Everlasting Affliction into the spell store with the proc chances of the client's data
    // (33, 66, 100), and the two ranks of Pandemic with the first effect's value of the client's data (a dummy effect of
    // 50 and 100), and gives Drain Soul's third effect (25) to its id, which the tick row reads.
    void StoreTalents()
    {
        uint32 const ranks[3] = { EVERLASTING_RANK_1, EVERLASTING_RANK_2, EVERLASTING_RANK_3 };
        uint32 const chances[3] = { 33, 66, 100 };
        for (uint32 i = 0; i < 3; ++i)
        {
            s_everlasting[i].Entry().ID = ranks[i];
            s_everlasting[i].Entry().AuraOptionsID = ranks[i];
            s_everlastingOptions[i] = SpellAuraOptionsEntry();
            s_everlastingOptions[i].ProcChance = chances[i];
            sSpellAuraOptionsStore.SetEntry(ranks[i], &s_everlastingOptions[i]);
            sSpellStore.SetEntry(ranks[i], &s_everlasting[i].Entry());
        }
        uint32 const pandemic[2] = { PANDEMIC_RANK_1, PANDEMIC_RANK_2 };
        int32 const values[2] = { 50, 100 };
        for (uint32 i = 0; i < 2; ++i)
        {
            s_pandemic[i].Entry().ID = pandemic[i];
            s_pandemic[i].effect = SpellEffectEntry();
            s_pandemic[i].effect.SpellID = pandemic[i];
            s_pandemic[i].effect.EffectIndex = EFFECT_INDEX_0;
            s_pandemic[i].effect.Effect = SPELL_EFFECT_DUMMY;
            s_pandemic[i].effect.EffectBasePoints = values[i];
            sSpellStore.SetEntry(pandemic[i], &s_pandemic[i].Entry());
            AddSpellEffectEntry(&s_pandemic[i].effect);
        }
        s_drainSoulThird = SpellEffectEntry();
        s_drainSoulThird.SpellID = DRAIN_SOUL;
        s_drainSoulThird.EffectIndex = EFFECT_INDEX_2;
        s_drainSoulThird.EffectBasePoints = 25;
        AddSpellEffectEntry(&s_drainSoulThird);
    }

    // A bare creature that holds a spell power aura on the per-type list the engine reads it from, from a holder made
    // through its constructor; it deletes it when it goes. Its rank factor is 1, as a creature with no template reads
    // none, so that the done-side step of a damage over time runs on it.
    class SpellPowerCaster : public BareCreature
    {
        public:
            ~SpellPowerCaster()
            {
                Drop();
            }

            float SpellDamageRankFactor() const override
            {
                return 1.0f;
            }

            // A bare creature has no template, whose type the done side asks of the victim.
            uint32 GetCreatureType() const override
            {
                return CREATURE_TYPE_HUMANOID;
            }

            // Holds `spell`'s effect 0, a MOD_DAMAGE_DONE aura.
            void Hold(SpellEntry const* spell)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(spell, this, NULL, NULL, NULL);
                holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, NULL, holder, this), EFFECT_INDEX_0);
                AddAuraToModList(holder->GetAuraByEffectIndex(EFFECT_INDEX_0));
                m_held.push_back(holder);
            }

            // Takes the spell power off the list and deletes its holder.
            void Drop()
            {
                m_auras.ByType(SPELL_AURA_MOD_DAMAGE_DONE).clear();
                for (SpellAuraHolder* holder : m_held)
                {
                    delete holder;
                }
                m_held.clear();
            }

        private:
            std::vector<SpellAuraHolder*> m_held;
    };

    // A spell of Unstable Affliction's shape under an id of its own (the real id belongs to other tests' rows): 15 s,
    // its one effect the periodic damage at index 1, every 3 s, of 110 and a spell power coefficient of 0.2, of the Shadow
    // school; and a spell of +300 damage done at every school.
    uint32 const AFFLICTION_SHAPE = 94245;
    uint32 const SPELL_POWER = 94246;
    ServerSpell s_shape;
    SpellDurationEntry s_shapeDuration;
    ServerSpell s_power;

    void StoreShape()
    {
        s_shapeDuration.ID = AFFLICTION_SHAPE;
        s_shapeDuration.Duration[0] = 15000;
        s_shapeDuration.Duration[1] = 0;
        s_shapeDuration.Duration[2] = 15000;
        sSpellDurationStore.SetEntry(AFFLICTION_SHAPE, &s_shapeDuration);
        s_shape.Entry().ID = AFFLICTION_SHAPE;
        s_shape.Entry().DurationIndex = AFFLICTION_SHAPE;
        s_shape.Entry().SchoolMask = SPELL_SCHOOL_MASK_SHADOW;
        s_shape.effect = SpellEffectEntry();
        s_shape.effect.SpellID = AFFLICTION_SHAPE;
        s_shape.effect.EffectIndex = EFFECT_INDEX_1;
        s_shape.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        s_shape.effect.EffectAura = SPELL_AURA_PERIODIC_DAMAGE;
        s_shape.effect.EffectAuraPeriod = 3000;
        s_shape.effect.EffectBasePoints = 110;
        s_shape.effect.EffectBonusCoefficient = 0.2f;
        s_shape.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
        sSpellStore.SetEntry(AFFLICTION_SHAPE, &s_shape.Entry());
        AddSpellEffectEntry(&s_shape.effect);

        s_power.Entry().ID = SPELL_POWER;
        s_power.effect = SpellEffectEntry();
        s_power.effect.SpellID = SPELL_POWER;
        s_power.effect.EffectIndex = EFFECT_INDEX_0;
        s_power.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        s_power.effect.EffectAura = SPELL_AURA_MOD_DAMAGE_DONE;
        s_power.effect.EffectBasePoints = 300;
        s_power.effect.EffectMiscValue_0 = SPELL_SCHOOL_MASK_ALL;
        s_power.effect.ImplicitTarget_0 = TARGET_SELF;
        sSpellStore.SetEntry(SPELL_POWER, &s_power.Entry());
        AddSpellEffectEntry(&s_power.effect);
    }

    // A holder of the Everlasting Affliction rank `spellId` that `unit` holds on itself, put in its map.
    SpellAuraHolder* HoldRank(BareCreature& unit, uint32 spellId)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &unit, &unit, NULL, NULL);
        unit.HoldAura(spellId, *holder);
        return holder;
    }

    // The text of a file of src/game, read whole; empty when it cannot be read.
    std::string GameFile(char const* folder, char const* name)
    {
        std::filesystem::path const path = std::filesystem::path(MANGOS_TEST_DATA_DIR) / ".." / ".." / "game" / folder / name;
        std::ifstream file(path.string().c_str(), std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }
}

TEST(WarlockRefreshes_TheFilesHoldTheirTwoRowsInTheGameAndTheLegacyTableNoLonger)
{
    // Everlasting Affliction's dummy-effect row of 47422 and Pandemic's of 92931; no default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterEverlastingAffliction(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterPandemic(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(2));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(EVERLASTING_REFRESH) != NULL);
    CHECK(game.Find<DummyEffectHook>(EVERLASTING_REFRESH) == registry.Find<DummyEffectHook>(EVERLASTING_REFRESH));
    CHECK(registry.Find<DummyEffectHook>(PANDEMIC_REFRESH) != NULL);
    CHECK(game.Find<DummyEffectHook>(PANDEMIC_REFRESH) == registry.Find<DummyEffectHook>(PANDEMIC_REFRESH));

    // The two keys are lines of the golden.
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), EVERLASTING_REFRESH)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), PANDEMIC_REFRESH)));

    // The legacy table's row of 47422 is gone, from the game's table and from the golden; no other hook holds either id.
    CHECK(game.Find<SpellEffectScriptWarlockSite>(EVERLASTING_REFRESH) == NULL);
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(SpellEffectScriptWarlockSite::Key), EVERLASTING_REFRESH)));
    CHECK(game.Find<SpellEffectScriptWarlockSite>(PANDEMIC_REFRESH) == NULL);
    CHECK(game.Find<PeriodicTickHook>(EVERLASTING_REFRESH) == NULL);
    CHECK(game.Find<AfterHitHook>(PANDEMIC_REFRESH) == NULL);

    // The talents' own spells hold no row: the world's proc row and the script's cast do their work.
    for (uint32 spellId : { EVERLASTING_RANK_1, EVERLASTING_RANK_2, EVERLASTING_RANK_3, PANDEMIC_RANK_1, PANDEMIC_RANK_2 })
    {
        CHECK(game.Find<DummyEffectHook>(spellId) == NULL);
        CHECK(game.Find<OnProcHook>(spellId) == NULL);
    }

    // Drain Soul keeps its two rows: the aura-remove row and the periodic-tick row.
    SpellHandlerRegistry drain;
    CHECK_EQ(Warlock::RegisterDrainSoul(drain), uint32(2));
    CHECK(drain.Find<PeriodicTickHook>(DRAIN_SOUL) != NULL);
    CHECK(game.Find<PeriodicTickHook>(DRAIN_SOUL) == drain.Find<PeriodicTickHook>(DRAIN_SOUL));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), DRAIN_SOUL)));
}

TEST(WarlockRefreshes_TheLegacyEffectScriptFileNoLongerNamesTheRefresh)
{
    // The engine's table of script effects held the refresh as a label and a body that refreshed every holder of the
    // warlock whose mask named Corruption by its maximum: neither is in the file.
    std::string const text = GameFile("spells/handlers", "SpellEffectScriptHandlers.cpp");
    CHECK(!text.empty());
    CHECK(text.find("47422") == std::string::npos);
    CHECK(text.find("Everlasting") == std::string::npos);
}

TEST(WarlockRefreshes_EverlastingAfflictionsChanceIsTheRanksProcChanceInTheClientsData)
{
    // 47201 to 47203 hold a proc chance of 33, 66 and 100: the chance of a Drain Soul tick refreshing his Corruption.
    StoreTalents();
    CHECK_EQ(Warlock::EverlastingChance(1), int32(33));
    CHECK_EQ(Warlock::EverlastingChance(2), int32(66));
    CHECK_EQ(Warlock::EverlastingChance(3), int32(100));

    // No rank, a rank above the third: none.
    CHECK_EQ(Warlock::EverlastingChance(0), int32(0));
    CHECK_EQ(Warlock::EverlastingChance(4), int32(0));
    CHECK_EQ(Warlock::EverlastingChance(0xFFFFFFFFu), int32(0));
}

TEST(WarlockRefreshes_EverlastingAfflictionsRankIsTheHighestPassiveAuraTheWarlockHolds)
{
    StoreTalents();

    // None: rank 0, so a chance of 0.
    BareCreature none;
    CHECK_EQ(Warlock::EverlastingRank(none), uint32(0));
    CHECK_EQ(Warlock::EverlastingChance(Warlock::EverlastingRank(none)), int32(0));

    // Each rank alone.
    BareCreature first;
    SpellAuraHolder* one = HoldRank(first, EVERLASTING_RANK_1);
    CHECK_EQ(Warlock::EverlastingRank(first), uint32(1));
    CHECK_EQ(Warlock::EverlastingChance(Warlock::EverlastingRank(first)), int32(33));
    BareCreature second;
    SpellAuraHolder* two = HoldRank(second, EVERLASTING_RANK_2);
    CHECK_EQ(Warlock::EverlastingRank(second), uint32(2));
    CHECK_EQ(Warlock::EverlastingChance(Warlock::EverlastingRank(second)), int32(66));

    // Two at once, as a talent that is learned over a lower rank may leave them for an instant: the higher.
    BareCreature both;
    SpellAuraHolder* lower = HoldRank(both, EVERLASTING_RANK_1);
    SpellAuraHolder* top = HoldRank(both, EVERLASTING_RANK_3);
    CHECK_EQ(Warlock::EverlastingRank(both), uint32(3));
    CHECK_EQ(Warlock::EverlastingChance(Warlock::EverlastingRank(both)), int32(100));

    delete one;
    delete two;
    delete lower;
    delete top;
}

TEST(WarlockRefreshes_PandemicsChanceIsTheHighestRankKnownsFirstEffect)
{
    // 85099 and 85100 hold a dummy effect of 50 and 100.
    StoreTalents();
    CHECK_EQ(Warlock::PandemicChance(false, true), int32(50));
    CHECK_EQ(Warlock::PandemicChance(true, false), int32(100));
    CHECK_EQ(Warlock::PandemicChance(true, true), int32(100));
    CHECK_EQ(Warlock::PandemicChance(false, false), int32(0));

    // A warlock whose spell book holds neither (a bare creature knows none): 0.
    BareCreature warlock;
    CHECK(!warlock.HasSpell(PANDEMIC_RANK_1));
    CHECK(!warlock.HasSpell(PANDEMIC_RANK_2));
    CHECK_EQ(Warlock::PandemicChanceOf(warlock), int32(0));
}

TEST(WarlockRefreshes_PandemicRefreshesBelowTheThirdEffectsPercentAndNotAtIt)
{
    // The text reads "below 25% health": 2,499 of 10,000 is below, 2,500 is not, whatever a tick that doubles reads.
    CHECK(Warlock::PandemicBelow(2499, 10000, 25));
    CHECK(!Warlock::PandemicBelow(2500, 10000, 25));
    CHECK(!Warlock::PandemicBelow(2501, 10000, 25));
    CHECK(Warlock::PandemicBelow(24, 100, 25));
    CHECK(!Warlock::PandemicBelow(25, 100, 25));
    CHECK(Warlock::PandemicBelow(0, 100, 25));
    CHECK(!Warlock::PandemicBelow(100, 100, 25));

    // Drain Soul's own double damage reads the same percent "at or below": the one health the two disagree on.
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(2500, 10000, 25), uint32(2));
    CHECK(!Warlock::PandemicBelow(2500, 10000, 25));

    // A maximum of 0 and a percent of 0 or less: never.
    CHECK(!Warlock::PandemicBelow(0, 0, 25));
    CHECK(!Warlock::PandemicBelow(0, 100, 0));
    CHECK(!Warlock::PandemicBelow(0, 100, -25));

    // Large health: the products are held in 64 bits.
    CHECK(Warlock::PandemicBelow(1000000000u, 4000000000u, 25) == false);
    CHECK(Warlock::PandemicBelow(999999999u, 4000000000u, 25));
}

TEST(WarlockRefreshes_ARefreshRollsNeverAtZeroAndAlwaysAtAHundredWithNoDraw)
{
    // 33, 66 and 100 for Everlasting Affliction, 50 and 100 for Pandemic: the ends are certain, the rest a draw the
    // test does not judge.
    CHECK(!Warlock::RefreshRolls(0));
    CHECK(!Warlock::RefreshRolls(-1));
    CHECK(!Warlock::RefreshRolls(-100));
    CHECK(Warlock::RefreshRolls(100));
    CHECK(Warlock::RefreshRolls(101));
    CHECK(Warlock::RefreshRolls(0x7FFFFFFF));
    for (int32 i = 0; i < 100; ++i)
    {
        CHECK(Warlock::RefreshRolls(100));
        CHECK(!Warlock::RefreshRolls(0));
    }
}

TEST(WarlockRefreshes_ADrainSoulTickLetsTheRefreshesRollWhenItDealsDamageForACasterThatIsFound)
{
    CHECK(Warlock::DrainSoulTickRefreshes(1, true));
    CHECK(Warlock::DrainSoulTickRefreshes(5000, true));
    CHECK(!Warlock::DrainSoulTickRefreshes(0, true));
    CHECK(!Warlock::DrainSoulTickRefreshes(1, false));
    CHECK(!Warlock::DrainSoulTickRefreshes(0, false));
}

TEST(WarlockRefreshes_DrainSoulsTickRowKeepsItsDoublingAndCastsNothingForAWarlockWithNeitherTalent)
{
    // The periodic-tick row of 1120 on bare creatures: a victim at 20% of its health takes double (the percent is the
    // third effect, 25), one at 30% does not, a dummy tick and another effect deal nothing and change nothing. The
    // warlock holds neither talent, so no chance rolls and no refresh is cast (a cast needs a world).
    StoreTalents();
    SpellRowStorage row;
    SpellEntry const& spell = SpellRow(row, DRAIN_SOUL);
    CHECK_EQ(spell.CalculateSimpleValue(EFFECT_INDEX_2), int32(25));
    HolderStorage storage;
    BareCreature warlock;
    BareCreature victim;
    victim.SetMaxHealth(1000);

    victim.SetHealth(200);
    uint32 amount = 1000;
    PeriodicTickContext low(victim, &warlock, spell, EFFECT_INDEX_0, AuraHandle(EmptyHolder(storage)), amount, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, low).IsContinue());
    CHECK_EQ(amount, uint32(2000));

    victim.SetHealth(300);
    amount = 1000;
    PeriodicTickContext high(victim, &warlock, spell, EFFECT_INDEX_0, AuraHandle(EmptyHolder(storage)), amount, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, high).IsContinue());
    CHECK_EQ(amount, uint32(1000));

    // No caster found: the doubling is the engine's own step and nothing else runs.
    victim.SetHealth(200);
    amount = 1000;
    PeriodicTickContext lost(victim, NULL, spell, EFFECT_INDEX_0, AuraHandle(EmptyHolder(storage)), amount, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, lost).IsContinue());
    CHECK_EQ(amount, uint32(2000));

    // A dummy tick and the channel's other effects: untouched.
    amount = 1000;
    PeriodicTickContext dummy(victim, &warlock, spell, EFFECT_INDEX_0, AuraHandle(EmptyHolder(storage)), amount, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, dummy).IsContinue());
    CHECK_EQ(amount, uint32(1000));
    PeriodicTickContext other(victim, &warlock, spell, EFFECT_INDEX_1, AuraHandle(EmptyHolder(storage)), amount, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, other).IsContinue());
    CHECK_EQ(amount, uint32(1000));
}

TEST(WarlockRefreshes_TheTwoScriptEffectsEndTheirEffectAndTouchNothingWithoutTheWarlocksDot)
{
    // 47422 and 92931 at effect 0: Return() with no target, and with a target that holds none of the warlock's
    // Corruption or Unstable Affliction. Any other effect index continues.
    SpellRowStorage rowEverlasting;
    SpellRowStorage rowPandemic;
    SpellEntry const& everlasting = SpellRow(rowEverlasting, EVERLASTING_REFRESH);
    SpellEntry const& pandemic = SpellRow(rowPandemic, PANDEMIC_REFRESH);
    BareCreature warlock;
    BareCreature target;
    int32 value = 1;
    int32 word = 0;

    DummyEffectContext noTarget(warlock, NULL, NULL, NULL, everlasting, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(EVERLASTING_REFRESH, noTarget).IsReturn());
    DummyEffectContext bare(warlock, &target, NULL, NULL, everlasting, EFFECT_INDEX_0, value, ObjectGuid(), &target, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(EVERLASTING_REFRESH, bare).IsReturn());
    DummyEffectContext second(warlock, &target, NULL, NULL, everlasting, EFFECT_INDEX_1, value, ObjectGuid(), &target, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(EVERLASTING_REFRESH, second).IsContinue());

    DummyEffectContext pNoTarget(warlock, NULL, NULL, NULL, pandemic, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(PANDEMIC_REFRESH, pNoTarget).IsReturn());
    DummyEffectContext pBare(warlock, &target, NULL, NULL, pandemic, EFFECT_INDEX_0, value, ObjectGuid(), &target, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(PANDEMIC_REFRESH, pBare).IsReturn());
    DummyEffectContext pSecond(warlock, &target, NULL, NULL, pandemic, EFFECT_INDEX_2, value, ObjectGuid(), &target, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(PANDEMIC_REFRESH, pSecond).IsContinue());

    // Neither effect changed the value the engine holds, and the target holds nothing of the warlock's.
    CHECK_EQ(value, int32(1));
    CHECK(target.GetSpellAuraHolder(CORRUPTION, warlock.GetObjectGuid()) == NULL);
    CHECK(target.GetSpellAuraHolder(30108, warlock.GetObjectGuid()) == NULL);
}

TEST(WarlockRefreshes_ARefreshedUnstableAfflictionReckonsItsBacklashAgainWithTheSpellPowerOfNow)
{
    // A holder of the shape of Unstable Affliction that its caster made at no spell power: 15 s, a tick every 3 s with
    // 2 s to the next, 110 a tick, and in the word of its periodic effect the backlash then (2 x 9 x its value, no spell
    // power). The warlock now has 300 spell power. The refresh lasts the 15 s again after the tick that is due, takes
    // the done-side step at the spell power of now (110 + 300 a tick for a creature, whose coefficient is 1), and the
    // word is the backlash of now: nine times 0.2 of the 300 more, 540. A real Unstable Affliction on a real target
    // does the same through the dummy-effect row of 92931; that cast needs a world, scenario 1329 records it.
    StoreShape();
    SpellEntry const* shape = sSpellStore.LookupEntry(AFFLICTION_SHAPE);
    SpellEntry const* power = sSpellStore.LookupEntry(SPELL_POWER);
    SpellPowerCaster warlock;
    SpellAuraHolder* holder = new SpellAuraHolder(shape, &warlock, &warlock, NULL, NULL);
    int32 basePoints = 110;
    holder->AddAura(CreateAura(shape, EFFECT_INDEX_1, &basePoints, holder, &warlock), EFFECT_INDEX_1);
    Aura* dot = holder->GetAuraByEffectIndex(EFFECT_INDEX_1);
    dot->SetPeriodic(true);
    dot->CarryTickTimer(2000);
    holder->SetAuraDuration(9000);
    AuraHandle handle(*holder);
    int32 const base = warlock.CalculateSpellDamage(&warlock, shape, EFFECT_INDEX_1);
    int32 const before = Warlock::UnstableAfflictionBacklash(base, 0, 0.2f);
    handle.ScriptWord(EFFECT_INDEX_1) = before;
    CHECK_EQ(Warlock::ReckonUnstableAfflictionBacklash(warlock, warlock, *shape), before);

    warlock.Hold(power);
    Warlock::RefreshUnstableAffliction(warlock, warlock, *holder, *shape);
    CHECK_EQ(handle.ScriptWord(EFFECT_INDEX_1), Warlock::ReckonUnstableAfflictionBacklash(warlock, warlock, *shape));
    CHECK_EQ(handle.ScriptWord(EFFECT_INDEX_1), Warlock::UnstableAfflictionBacklash(base, 300, 0.2f));
    CHECK_EQ(handle.ScriptWord(EFFECT_INDEX_1) - before, 540);
    CHECK_EQ(handle.ScriptWord(EFFECT_INDEX_0), 0);
    CHECK_EQ(handle.ScriptWord(EFFECT_INDEX_2), 0);

    // The refresh itself: the 15 s and the due tick, the amount at the spell power of now.
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(17000));
    CHECK_EQ(holder->GetAuraDuration(), int32(17000));
    CHECK_EQ(dot->GetPeriodicTimer(), int32(2000));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_1), 410);
    CHECK_EQ(dot->GetTickAmountBeforeDone(), int32(110));
    delete holder;
}
