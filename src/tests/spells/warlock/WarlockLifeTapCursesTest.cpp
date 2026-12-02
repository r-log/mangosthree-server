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

/// Tests of the warlock's Life Tap and curse files: affliction/LifeTap.cpp, affliction/BaneOfDoom.cpp,
/// affliction/CurseOfTheElements.cpp, affliction/CurseOfTongues.cpp and affliction/CurseOfExhaustion.cpp: the rows they
/// register, in the game's table too; Life Tap's cost and mana, Improved Life Tap's added share, Mana Feed's share for
/// the demon and a health too low to pay; the specifics of the ten
/// curse and bane ids and the one-per-caster rule's answers for them; the three cuts of a curse's time that a player's
/// curse takes on a player or on a player's pet, which a creature, a pet of a creature and a creature's curse keep out
/// of; Curse of Tongues out of the limit-only
/// diminishing group; and the roll of Bane of Doom's imp and its rows. Rows run on bare Creatures (update fields
/// allocated; no world, map, template or AI) wherever they cast nothing. A tap that pays and casts the energize, and a
/// tick that summons the imp, need a world: scenarios 1314 and 1315 record them in play.

#include "TestHarness.h"
#include "spells/classes/warlock/affliction/BaneOfDoom.h"
#include "spells/classes/warlock/affliction/CurseOfExhaustion.h"
#include "spells/classes/warlock/affliction/CurseOfTheElements.h"
#include "spells/classes/warlock/affliction/CurseOfTongues.h"
#include "spells/classes/warlock/affliction/LifeTap.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "data/ServerSpellStore.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"

#include <cstddef>
#include <cstdint>
#include <list>

namespace
{
    uint32 const LIFE_TAP = 1454;
    uint32 const LIFE_TAP_ENERGIZE = 31818;
    uint32 const IMPROVED_LIFE_TAP_RANK_2 = 18183;
    uint32 const MANA_FEED_ENERGIZE = 32553;
    uint32 const GLYPH_OF_LIFE_TAP = 63320;
    uint32 const BANE_OF_DOOM = 603;
    uint32 const EBON_IMP_SUMMON = 18662;
    uint32 const BANE_OF_AGONY = 980;
    uint32 const BANE_OF_HAVOC = 80240;
    uint32 const CURSE_OF_WEAKNESS = 702;
    uint32 const CURSE_OF_THE_ELEMENTS = 1490;
    uint32 const CURSE_OF_TONGUES = 1714;
    uint32 const CURSE_OF_EXHAUSTION = 18223;
    uint32 const CURSE_OF_AGONY_OLD = 18671;
    uint32 const CURSE_OF_AGONY_NPC_A = 69404;
    uint32 const CURSE_OF_AGONY_NPC_B = 71112;
    uint32 const FAERIE_FIRE = 770;

    // The guid parts of the units the tests stand a player and a creature up as.
    uint32 const PLAYER_COUNTER = 600010;
    uint32 const WARLOCK_COUNTER = 600017;
    uint32 const CAMEL_ENTRY = 50249;
    uint32 const CAMEL_COUNTER = 600013;

    // Spells of the tests' own: Life Tap's numbers (effect 1: 120, effect 2: 15), Bane of Doom's chance (effect 1: 20),
    // a summon and an aura, and the rows the specifics are read from.
    uint32 const TAP_ROW = 94510;
    uint32 const DOOM_ROW = 94511;
    uint32 const SUMMON_ROW = 94512;
    uint32 const AURA_ROW = 94513;
    uint32 const OPTIONS_WARLOCK = 94520;
    uint32 const OPTIONS_TONGUES = 94521;
    uint32 const OPTIONS_PRIEST = 94522;
    uint32 const OPTIONS_FAERIE_FIRE = 94523;
    uint32 const CATEGORIES_CURSE = 94530;
    uint32 const CATEGORIES_NONE = 94531;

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
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
            }

            // His guid, as a player's carries it: the unit is a player to everything that reads the guid.
            void BeAPlayer(uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_PLAYER, counter));
            }

            // Charmed by the unit of `guid`.
            void BeCharmedBy(ObjectGuid guid)
            {
                SetGuidValue(UNIT_FIELD_CHARMEDBY, guid);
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

    // A holder's storage without its constructor, every byte 0: it has no aura and no unit, so the update a cut sends
    // reaches no client.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // A holder `whole` ms whole with `left` ms left, whose durations are sent.
    SpellAuraHolder& TimedHolder(HolderStorage& storage, int32 whole, int32 left)
    {
        SpellAuraHolder& holder = EmptyHolder(storage);
        holder.SetAuraMaxDuration(whole);
        holder.SetAuraDuration(left);
        return holder;
    }

    // A spell effect row of `spellId` at effect `index` of kind `effectKind` with `basePoints`, kept in `row`, in the
    // effect table.
    void StoreEffect(SpellEffectEntry& row, uint32 spellId, SpellEffectIndex index, uint32 effectKind, int32 basePoints)
    {
        row = SpellEffectEntry();
        row.SpellID = spellId;
        row.EffectIndex = index;
        row.Effect = effectKind;
        row.EffectBasePoints = basePoints;
        AddSpellEffectEntry(&row);
    }

    // The test spells' effect rows, put in the effect table once: Life Tap's second and third effects (120 and 15),
    // Bane of Doom's second (20), a summon's first and an aura's first.
    void StoreTestEffects()
    {
        static SpellEffectEntry tapMana;
        static SpellEffectEntry tapCost;
        static SpellEffectEntry doomChance;
        static SpellEffectEntry summon;
        static SpellEffectEntry aura;
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        StoreEffect(tapMana, TAP_ROW, EFFECT_INDEX_1, 0, 120);
        StoreEffect(tapCost, TAP_ROW, EFFECT_INDEX_2, 0, 15);
        StoreEffect(doomChance, DOOM_ROW, EFFECT_INDEX_1, 0, 20);
        StoreEffect(summon, SUMMON_ROW, EFFECT_INDEX_0, SPELL_EFFECT_SUMMON, 1);
        StoreEffect(aura, AURA_ROW, EFFECT_INDEX_0, SPELL_EFFECT_APPLY_AURA, 1);
    }

    struct SpecificRow
    {
        uint32 spellId;
        uint32 options;
        uint32 categories;
        SpellSpecific specific;
    };

    SpellClassOptionsEntry s_optionsWarlock;
    SpellClassOptionsEntry s_optionsTongues;
    SpellClassOptionsEntry s_optionsPriest;
    SpellClassOptionsEntry s_optionsFaerieFire;
    SpellCategoriesEntry s_categoriesCurse;
    SpellCategoriesEntry s_categoriesNone;
    ServerSpell s_stored[16];
    uint32 s_storedIds[16];
    std::size_t s_storedCount = 0;

    // The class options and categories the rows name, put in their stores once.
    void StoreOptions()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        s_optionsWarlock.SpellClassSet = SPELLFAMILY_WARLOCK;
        s_optionsWarlock.SpellClassMask = ClassFamilyMask(UI64LIT(0), 0);
        sSpellClassOptionsStore.SetEntry(OPTIONS_WARLOCK, &s_optionsWarlock);
        s_optionsTongues.SpellClassSet = SPELLFAMILY_WARLOCK;
        s_optionsTongues.SpellClassMask = ClassFamilyMask(UI64LIT(0x80000000), 2048);
        sSpellClassOptionsStore.SetEntry(OPTIONS_TONGUES, &s_optionsTongues);
        s_optionsPriest.SpellClassSet = SPELLFAMILY_PRIEST;
        s_optionsPriest.SpellClassMask = ClassFamilyMask(UI64LIT(0), 0);
        sSpellClassOptionsStore.SetEntry(OPTIONS_PRIEST, &s_optionsPriest);
        s_optionsFaerieFire.SpellClassSet = SPELLFAMILY_DRUID;
        s_optionsFaerieFire.SpellClassMask = ClassFamilyMask(UI64LIT(0x400), 0);
        sSpellClassOptionsStore.SetEntry(OPTIONS_FAERIE_FIRE, &s_optionsFaerieFire);
        s_categoriesCurse.DispelType = DISPEL_CURSE;
        sSpellCategoriesStore.SetEntry(CATEGORIES_CURSE, &s_categoriesCurse);
        s_categoriesNone.DispelType = DISPEL_NONE;
        sSpellCategoriesStore.SetEntry(CATEGORIES_NONE, &s_categoriesNone);
    }

    // Puts the spell of each row into the spell store with the options and categories the row names.
    void StoreRows(SpecificRow const* rows, std::size_t count)
    {
        StoreOptions();
        for (std::size_t i = 0; i < count; ++i)
        {
            SpellEntry& entry = s_stored[s_storedCount].Entry();
            entry.ID = rows[i].spellId;
            entry.ClassOptionsID = rows[i].options;
            entry.CategoriesID = rows[i].categories;
            sSpellStore.SetEntry(rows[i].spellId, &entry);
            s_storedIds[s_storedCount] = rows[i].spellId;
            ++s_storedCount;
        }
    }

    // Takes every spell StoreRows put out of the spell store again.
    void ForgetRows()
    {
        for (std::size_t i = 0; i < s_storedCount; ++i)
        {
            sSpellStore.SetEntry(s_storedIds[i], NULL);
        }
        s_storedCount = 0;
    }

    // The ten curse and bane ids as the client's data holds them: every one a warlock spell of the curse dispel type.
    SpecificRow const TEN[] =
    {
        { BANE_OF_DOOM,          OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_BANE },
        { BANE_OF_AGONY,         OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_BANE },
        { BANE_OF_HAVOC,         OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_BANE },
        { CURSE_OF_WEAKNESS,     OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_CURSE },
        { CURSE_OF_THE_ELEMENTS, OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_CURSE },
        { CURSE_OF_TONGUES,      OPTIONS_TONGUES, CATEGORIES_CURSE, SPELL_CURSE },
        { CURSE_OF_EXHAUSTION,   OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_CURSE },
        { CURSE_OF_AGONY_OLD,    OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_CURSE },
        { CURSE_OF_AGONY_NPC_A,  OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_CURSE },
        { CURSE_OF_AGONY_NPC_B,  OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_CURSE },
    };
    std::size_t const TEN_COUNT = sizeof(TEN) / sizeof(TEN[0]);

    // The new holder of `spellId` landing on `target`, its aura cast by `caster` (NULL: nobody the test finds), `real` as
    // given.
    void ApplyCurse(uint32 spellId, BareCreature& target, BareCreature* caster, SpellAuraHolder& holder, bool real)
    {
        SpellRowStorage storage;
        SpellEntry const& row = SpellRow(storage, spellId);
        AuraApplyContext ctx(target, caster, row, AuraHandle(holder), real);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(spellId, ctx).IsContinue());
    }

    struct CurseCut
    {
        uint32 spellId;
        int32 playerMs;
        int32 (*cut)(int32 left);
        int32 (*time)();
    };

    CurseCut const CUTS[] =
    {
        { CURSE_OF_THE_ELEMENTS, 120000, &Warlock::CurseOfTheElementsCut, &Warlock::CurseOfTheElementsPlayerMs },
        { CURSE_OF_TONGUES,      12000,  &Warlock::CurseOfTonguesCut,     &Warlock::CurseOfTonguesPlayerMs },
        { CURSE_OF_EXHAUSTION,   10000,  &Warlock::CurseOfExhaustionCut,  &Warlock::CurseOfExhaustionPlayerMs },
    };
}

TEST(WarlockLifeTapCurses_TheFilesHoldTheirRowsInTheGame)
{
    // Life Tap: the dummy-effect row of 1454; Bane of Doom: the periodic-tick row of 603 and the select-targets row of
    // 18662; each curse: the aura-apply row of its spell. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterLifeTap(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterBaneOfDoom(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterCurseOfTheElements(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterCurseOfTongues(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterCurseOfExhaustion(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(LIFE_TAP) != NULL);
    CHECK(game.Find<DummyEffectHook>(LIFE_TAP) == registry.Find<DummyEffectHook>(LIFE_TAP));
    CHECK(registry.Find<PeriodicTickHook>(BANE_OF_DOOM) != NULL);
    CHECK(game.Find<PeriodicTickHook>(BANE_OF_DOOM) == registry.Find<PeriodicTickHook>(BANE_OF_DOOM));
    CHECK(registry.Find<SelectTargetsHook>(EBON_IMP_SUMMON) != NULL);
    CHECK(game.Find<SelectTargetsHook>(EBON_IMP_SUMMON) == registry.Find<SelectTargetsHook>(EBON_IMP_SUMMON));
    for (CurseCut const& curse : CUTS)
    {
        CHECK(registry.Find<AuraApplyHook>(curse.spellId) != NULL);
        CHECK(game.Find<AuraApplyHook>(curse.spellId) == registry.Find<AuraApplyHook>(curse.spellId));
    }

    // The energize spell, the glyph (a global-cooldown modifier with no row), the other curse and the banes hold none
    // of these rows, but Bane of Havoc's apply row, which puts its tracker on the warlock (destruction/BaneOfHavoc.cpp).
    CHECK(game.Find<DummyEffectHook>(LIFE_TAP_ENERGIZE) == NULL);
    CHECK(game.Find<DummyEffectHook>(MANA_FEED_ENERGIZE) == NULL);
    CHECK(game.Find<DummyEffectHook>(GLYPH_OF_LIFE_TAP) == NULL);
    CHECK(game.Find<AuraApplyHook>(CURSE_OF_WEAKNESS) == NULL);
    CHECK(game.Find<AuraApplyHook>(BANE_OF_DOOM) == NULL);
    CHECK(game.Find<AuraApplyHook>(BANE_OF_AGONY) == NULL);
    CHECK(game.Find<AuraApplyHook>(BANE_OF_HAVOC) != NULL);
    CHECK(game.Find<PeriodicTickHook>(BANE_OF_HAVOC) == NULL);
    CHECK(game.Find<SelectTargetsHook>(BANE_OF_DOOM) == NULL);
}

TEST(WarlockLifeTapCurses_LifeTapCostsTheCostEffectsShareOfHisMaxHealthAndGivesTheManaEffectsShareOfIt)
{
    // The client's numbers, 15 of the maximum health and 120 of that: a maximum of 1000 costs 150 and gives 180.
    CHECK_EQ(Warlock::LifeTapCost(1000, 15), uint32(150));
    CHECK_EQ(Warlock::LifeTapMana(150, 120), int32(180));
    CHECK_EQ(Warlock::LifeTapCost(100000, 15), uint32(15000));
    CHECK_EQ(Warlock::LifeTapMana(15000, 120), int32(18000));

    // Improved Life Tap's ranks add 10 and 20 to the 120: 130 and 140 of the cost.
    CHECK_EQ(Warlock::LifeTapMana(15000, 130), int32(19500));
    CHECK_EQ(Warlock::LifeTapMana(15000, 140), int32(21000));

    // The fraction is cut off at each step: 1005 x 15 / 100 is 150, and 151 x 120 / 100 is 181.
    CHECK_EQ(Warlock::LifeTapCost(1005, 15), uint32(150));
    CHECK_EQ(Warlock::LifeTapMana(151, 120), int32(181));
    CHECK_EQ(Warlock::LifeTapCost(6, 15), uint32(0));
    CHECK_EQ(Warlock::LifeTapMana(0, 120), int32(0));

    // A percent of 0 or less costs and gives nothing.
    CHECK_EQ(Warlock::LifeTapCost(1000, 0), uint32(0));
    CHECK_EQ(Warlock::LifeTapCost(1000, -15), uint32(0));
    CHECK_EQ(Warlock::LifeTapMana(150, 0), int32(0));
    CHECK_EQ(Warlock::LifeTapMana(150, -120), int32(0));

    // The largest numbers wrap nowhere: the cost of a maximum of 2^32 - 1 is 644245094, and the mana is held to the
    // largest value of the energize's base points.
    CHECK_EQ(Warlock::LifeTapCost(UINT32_MAX, 15), uint32(644245094));
    CHECK_EQ(Warlock::LifeTapMana(UINT32_MAX, 120), int32(INT32_MAX));
}

TEST(WarlockLifeTapCurses_ImprovedLifeTapAddsItsAmountToTheManaShare)
{
    // The tooltip's $tap1 and $tap2 add the rank's 10 or 20 to the second effect's 120; no talent, or an amount of 0 or
    // less, leaves the 120.
    CHECK_EQ(Warlock::LifeTapManaPercent(120, 0), int32(120));
    CHECK_EQ(Warlock::LifeTapManaPercent(120, 10), int32(130));
    CHECK_EQ(Warlock::LifeTapManaPercent(120, 20), int32(140));
    CHECK_EQ(Warlock::LifeTapManaPercent(120, -10), int32(120));
}

TEST(WarlockLifeTapCurses_ManaFeedGivesTheDemonItsShareOfTheTapsMana)
{
    // The share of the mana the tap gave: 30 or 60 percent, the fraction cut off.
    CHECK_EQ(Warlock::ManaFeedShare(18000, 30), int32(5400));
    CHECK_EQ(Warlock::ManaFeedShare(21000, 60), int32(12600));
    CHECK_EQ(Warlock::ManaFeedShare(19500, 30), int32(5850));
    CHECK_EQ(Warlock::ManaFeedShare(3, 30), int32(0));

    // No talent, a percent or a mana of 0 or less: nothing.
    CHECK_EQ(Warlock::ManaFeedShare(21000, 0), int32(0));
    CHECK_EQ(Warlock::ManaFeedShare(21000, -30), int32(0));
    CHECK_EQ(Warlock::ManaFeedShare(0, 60), int32(0));
    CHECK_EQ(Warlock::ManaFeedShare(-5, 60), int32(0));

    // The largest mana wraps nowhere: 2147483647 x 60 / 100 is 1288490188, and a share over the largest value is held
    // to it.
    CHECK_EQ(Warlock::ManaFeedShare(INT32_MAX, 60), int32(1288490188));
    CHECK_EQ(Warlock::ManaFeedShare(INT32_MAX, 200), int32(INT32_MAX));
}

TEST(WarlockLifeTapCurses_LifeTapPaysOnlyFromAHealthAboveTheCost)
{
    CHECK(Warlock::LifeTapPays(151, 150));
    CHECK(!Warlock::LifeTapPays(150, 150));
    CHECK(!Warlock::LifeTapPays(149, 150));
    CHECK(!Warlock::LifeTapPays(0, 0));
    CHECK(Warlock::LifeTapPays(1, 0));
}

TEST(WarlockLifeTapCurses_LifeTapTakesTheCostFromHisHealthAndAnswersTheMana)
{
    BareCreature warlock;
    warlock.SetMaxHealth(1000);

    // At full health: 150 off his health, 180 of mana given; again, from 850: 700 left.
    warlock.SetHealth(1000);
    CHECK_EQ(Warlock::LifeTapPay(warlock, 15, 120), int32(180));
    CHECK_EQ(warlock.GetHealth(), uint32(850));
    CHECK_EQ(Warlock::LifeTapPay(warlock, 15, 120), int32(180));
    CHECK_EQ(warlock.GetHealth(), uint32(700));

    // A health one above the cost pays and is left at 1; a health at the cost pays nothing and keeps it.
    warlock.SetHealth(151);
    CHECK_EQ(Warlock::LifeTapPay(warlock, 15, 120), int32(180));
    CHECK_EQ(warlock.GetHealth(), uint32(1));
    warlock.SetHealth(150);
    CHECK_EQ(Warlock::LifeTapPay(warlock, 15, 120), int32(0));
    CHECK_EQ(warlock.GetHealth(), uint32(150));
    warlock.SetHealth(100);
    CHECK_EQ(Warlock::LifeTapPay(warlock, 15, 120), int32(0));
    CHECK_EQ(warlock.GetHealth(), uint32(100));

    // A cost that gives no mana pays nothing: a maximum of 6 costs 0, and a mana percent of 0 gives none.
    BareCreature frail;
    frail.SetMaxHealth(6);
    frail.SetHealth(6);
    CHECK_EQ(Warlock::LifeTapPay(frail, 15, 120), int32(0));
    CHECK_EQ(frail.GetHealth(), uint32(6));
    warlock.SetHealth(1000);
    CHECK_EQ(Warlock::LifeTapPay(warlock, 15, 0), int32(0));
    CHECK_EQ(Warlock::LifeTapPay(warlock, 0, 120), int32(0));
    CHECK_EQ(warlock.GetHealth(), uint32(1000));
}

TEST(WarlockLifeTapCurses_LifeTapsRowEndsTheFirstEffectAndPaysNothingFromAHealthTooLow)
{
    StoreTestEffects();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, TAP_ROW);
    BareCreature warlock;
    warlock.Be(2961, 600001);
    warlock.SetMaxHealth(1000);

    // 100 of 1000: under the cost of 150, so nothing comes off, no energize is cast, and the effect still ends.
    warlock.SetHealth(100);
    int32 value = 0;
    int32 word = 0;
    DummyEffectContext tooLow(warlock, &warlock, NULL, NULL, row, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(LIFE_TAP, tooLow).IsReturn());
    CHECK_EQ(warlock.GetHealth(), uint32(100));
    CHECK_EQ(value, int32(0));

    // The same with Improved Life Tap's second rank held: the share is bigger, the cost the same, so a health under it
    // pays nothing still.
    HolderStorage improvedStorage;
    SpellAuraHolder& improved = EmptyHolder(improvedStorage);
    warlock.HoldAura(IMPROVED_LIFE_TAP_RANK_2, improved);
    DummyEffectContext improvedTooLow(warlock, &warlock, NULL, NULL, row, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(LIFE_TAP, improvedTooLow).IsReturn());
    CHECK_EQ(warlock.GetHealth(), uint32(100));
    CHECK_EQ(value, int32(0));

    // A maximum health too low for the cost to give mana is no tap either.
    BareCreature frail;
    frail.Be(2961, 600002);
    frail.SetMaxHealth(6);
    frail.SetHealth(6);
    DummyEffectContext tiny(frail, &frail, NULL, NULL, row, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(LIFE_TAP, tiny).IsReturn());
    CHECK_EQ(frail.GetHealth(), uint32(6));

    // Another effect of the spell is not the tap: the effect goes on to the engine's, and nothing is paid.
    warlock.SetHealth(1000);
    DummyEffectContext other(warlock, &warlock, NULL, NULL, row, EFFECT_INDEX_1, value, ObjectGuid(), NULL, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(LIFE_TAP, other).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(1000));
}

TEST(WarlockLifeTapCurses_TheTenCurseAndBaneIdsHaveTheirSpecifics)
{
    StoreRows(TEN, TEN_COUNT);
    CHECK_EQ(TEN_COUNT, std::size_t(10));

    // The three banes are SPELL_BANE, the seven others of the curse type SPELL_CURSE.
    for (std::size_t i = 0; i < TEN_COUNT; ++i)
    {
        CHECK_EQ(int(GetSpellSpecific(TEN[i].spellId)), int(TEN[i].specific));
    }

    // A priest spell of the curse type, a warlock spell of no dispel type and a spell the store lacks are neither.
    SpecificRow const others[] =
    {
        { 94540, OPTIONS_PRIEST,  CATEGORIES_CURSE, SPELL_NORMAL },
        { 94541, OPTIONS_WARLOCK, CATEGORIES_NONE,  SPELL_NORMAL },
    };
    StoreRows(others, 2);
    for (SpecificRow const& row : others)
    {
        CHECK_EQ(int(GetSpellSpecific(row.spellId)), int(row.specific));
    }
    CHECK_EQ(int(GetSpellSpecific(94542)), int(SPELL_NORMAL));
    ForgetRows();
}

TEST(WarlockLifeTapCurses_AWarlockHoldsOneBaneAndOneCurseAndEachReplacesItsOwnKind)
{
    // One of each kind from the same caster: a curse replaces a curse and a bane replaces a bane, and neither replaces
    // the other, as the bane's and the curse's own text asks ("Only one Bane per Warlock", "Only one Curse per
    // Warlock"). The rule that reads the specifics holds a unit's other holders against the new one with these answers.
    CHECK(IsSingleFromSpellSpecificPerTargetPerCaster(SPELL_CURSE, SPELL_CURSE));
    CHECK(IsSingleFromSpellSpecificPerTargetPerCaster(SPELL_BANE, SPELL_BANE));
    CHECK(!IsSingleFromSpellSpecificPerTargetPerCaster(SPELL_BANE, SPELL_CURSE));
    CHECK(!IsSingleFromSpellSpecificPerTargetPerCaster(SPELL_CURSE, SPELL_BANE));
    CHECK(!IsSingleFromSpellSpecificPerTargetPerCaster(SPELL_BANE, SPELL_NORMAL));
    CHECK(!IsSingleFromSpellSpecificPerTargetPerCaster(SPELL_NORMAL, SPELL_BANE));

    // Another caster's curse and bane are left alone: neither is a one-per-target specific.
    CHECK(!IsSingleFromSpellSpecificPerTarget(SPELL_BANE, SPELL_BANE));
    CHECK(!IsSingleFromSpellSpecificPerTarget(SPELL_CURSE, SPELL_CURSE));
    CHECK(!IsSingleFromSpellSpecificPerTarget(SPELL_BANE, SPELL_CURSE));

    // The ranks rule, for the ranks of another caster's spell, takes the bane as it takes the curse and keeps the two
    // apart.
    CHECK(IsSingleFromSpellSpecificSpellRanksPerTarget(SPELL_CURSE, SPELL_CURSE));
    CHECK(IsSingleFromSpellSpecificSpellRanksPerTarget(SPELL_BANE, SPELL_BANE));
    CHECK(!IsSingleFromSpellSpecificSpellRanksPerTarget(SPELL_BANE, SPELL_CURSE));
    CHECK(!IsSingleFromSpellSpecificSpellRanksPerTarget(SPELL_CURSE, SPELL_BANE));
}

TEST(WarlockLifeTapCurses_CurseOfTonguesIsOutOfTheLimitOnlyGroupAndTheOtherFamilyRulesStand)
{
    SpecificRow const rows[] =
    {
        { CURSE_OF_TONGUES, OPTIONS_TONGUES,      CATEGORIES_CURSE, SPELL_CURSE },
        { FAERIE_FIRE,      OPTIONS_FAERIE_FIRE,  CATEGORIES_NONE,  SPELL_NORMAL },
    };
    StoreRows(rows, 2);

    // Tongues is in no diminishing group, so no cut of the engine's reaches it and its time on a player is its row's.
    SpellEntry const* tongues = sSpellStore.LookupEntry(CURSE_OF_TONGUES);
    CHECK(tongues != NULL);
    CHECK_EQ(int(GetDiminishingReturnsGroupForSpell(tongues, false)), int(DIMINISHING_NONE));
    CHECK_EQ(int(GetDiminishingReturnsGroupForSpell(tongues, true)), int(DIMINISHING_NONE));
    CHECK_EQ(GetDiminishingReturnsLimitDuration(DIMINISHING_NONE, tongues), int32(0));

    // The other limit-only rules stand: Faerie Fire is in the group and keeps its 40 s on a player.
    SpellEntry const* faerieFire = sSpellStore.LookupEntry(FAERIE_FIRE);
    CHECK(faerieFire != NULL);
    CHECK_EQ(int(GetDiminishingReturnsGroupForSpell(faerieFire, false)), int(DIMINISHING_LIMITONLY));
    CHECK_EQ(GetDiminishingReturnsLimitDuration(DIMINISHING_LIMITONLY, faerieFire), int32(40000));
    ForgetRows();
}

TEST(WarlockLifeTapCurses_EachCurseLastsItsSniffedTimeWhenAPlayerCastsItOnAPlayerOrAPlayersPet)
{
    // The sniff's whole durations on players: the Elements 120 s, Tongues 12 s, Exhaustion 10 s.
    for (CurseCut const& curse : CUTS)
    {
        CHECK_EQ(curse.time(), curse.playerMs);

        // The cut that leaves that time: nothing for a holder with that time or less, and for one that does not run out;
        // the difference for one with more.
        CHECK_EQ(curse.cut(30000000), 30000000 - curse.playerMs);
        CHECK_EQ(curse.cut(curse.playerMs + 1), int32(1));
        CHECK_EQ(curse.cut(curse.playerMs), int32(0));
        CHECK_EQ(curse.cut(curse.playerMs - 1), int32(0));
        CHECK_EQ(curse.cut(0), int32(0));
        CHECK_EQ(curse.cut(-1), int32(0));
    }
    CHECK_EQ(Warlock::CurseOfTheElementsCut(300000), int32(180000));
    CHECK_EQ(Warlock::CurseOfTonguesCut(30000), int32(18000));
    CHECK_EQ(Warlock::CurseOfExhaustionCut(30000), int32(20000));

    for (CurseCut const& curse : CUTS)
    {
        int32 const whole = curse.spellId == CURSE_OF_THE_ELEMENTS ? 300000 : 30000;

        // The caster: a player, the warlock.
        BareCreature warlock;
        warlock.BeAPlayer(WARLOCK_COUNTER);

        // A player: the holder's time left and its whole duration are the player's time.
        BareCreature player;
        player.BeAPlayer(PLAYER_COUNTER);
        HolderStorage onPlayer;
        SpellAuraHolder& playerHolder = TimedHolder(onPlayer, whole, whole);
        ApplyCurse(curse.spellId, player, &warlock, playerHolder, true);
        CHECK_EQ(playerHolder.GetAuraDuration(), curse.playerMs);
        CHECK_EQ(playerHolder.GetAuraMaxDuration(), curse.playerMs);

        // A player's pet, and a unit a player charms.
        BareCreature pet;
        pet.Be(416, 600011);
        pet.SetOwnerGuid(ObjectGuid(HIGHGUID_PLAYER, PLAYER_COUNTER));
        HolderStorage onPet;
        SpellAuraHolder& petHolder = TimedHolder(onPet, whole, whole);
        ApplyCurse(curse.spellId, pet, &warlock, petHolder, true);
        CHECK_EQ(petHolder.GetAuraDuration(), curse.playerMs);
        CHECK_EQ(petHolder.GetAuraMaxDuration(), curse.playerMs);

        BareCreature charmed;
        charmed.Be(2961, 600012);
        charmed.BeCharmedBy(ObjectGuid(HIGHGUID_PLAYER, PLAYER_COUNTER));
        HolderStorage onCharmed;
        SpellAuraHolder& charmedHolder = TimedHolder(onCharmed, whole, whole);
        ApplyCurse(curse.spellId, charmed, &warlock, charmedHolder, true);
        CHECK_EQ(charmedHolder.GetAuraDuration(), curse.playerMs);

        // A caster a player owns (his pet) counts as the player: the cut stands.
        BareCreature casterPet;
        casterPet.Be(416, 600015);
        casterPet.SetOwnerGuid(ObjectGuid(HIGHGUID_PLAYER, WARLOCK_COUNTER));
        HolderStorage byPet;
        SpellAuraHolder& byPetHolder = TimedHolder(byPet, whole, whole);
        ApplyCurse(curse.spellId, player, &casterPet, byPetHolder, true);
        CHECK_EQ(byPetHolder.GetAuraDuration(), curse.playerMs);

        // A creature, and the pet of a creature, keep the spell's time from a player's curse.
        BareCreature creature;
        creature.Be(CAMEL_ENTRY, CAMEL_COUNTER);
        HolderStorage onCreature;
        SpellAuraHolder& creatureHolder = TimedHolder(onCreature, whole, whole);
        ApplyCurse(curse.spellId, creature, &warlock, creatureHolder, true);
        CHECK_EQ(creatureHolder.GetAuraDuration(), whole);
        CHECK_EQ(creatureHolder.GetAuraMaxDuration(), whole);

        BareCreature creaturesPet;
        creaturesPet.Be(416, 600014);
        creaturesPet.SetOwnerGuid(ObjectGuid(HIGHGUID_UNIT, CAMEL_ENTRY, CAMEL_COUNTER));
        HolderStorage onCreaturesPet;
        SpellAuraHolder& creaturesPetHolder = TimedHolder(onCreaturesPet, whole, whole);
        ApplyCurse(curse.spellId, creaturesPet, &warlock, creaturesPetHolder, true);
        CHECK_EQ(creaturesPetHolder.GetAuraDuration(), whole);

        // A creature's curse on a player, or on a player's pet, is not cut: the cut is a player against a player. The
        // same for a caster a creature owns and for a caster that is not found.
        BareCreature caster;
        caster.Be(CAMEL_ENTRY, CAMEL_COUNTER + 1);
        HolderStorage byCreature;
        SpellAuraHolder& byCreatureHolder = TimedHolder(byCreature, whole, whole);
        ApplyCurse(curse.spellId, player, &caster, byCreatureHolder, true);
        CHECK_EQ(byCreatureHolder.GetAuraDuration(), whole);
        CHECK_EQ(byCreatureHolder.GetAuraMaxDuration(), whole);

        HolderStorage byCreatureOnPet;
        SpellAuraHolder& byCreatureOnPetHolder = TimedHolder(byCreatureOnPet, whole, whole);
        ApplyCurse(curse.spellId, pet, &caster, byCreatureOnPetHolder, true);
        CHECK_EQ(byCreatureOnPetHolder.GetAuraDuration(), whole);

        BareCreature creaturesCharge;
        creaturesCharge.Be(416, 600016);
        creaturesCharge.SetOwnerGuid(ObjectGuid(HIGHGUID_UNIT, CAMEL_ENTRY, CAMEL_COUNTER + 1));
        HolderStorage byCreaturesPet;
        SpellAuraHolder& byCreaturesPetHolder = TimedHolder(byCreaturesPet, whole, whole);
        ApplyCurse(curse.spellId, player, &creaturesCharge, byCreaturesPetHolder, true);
        CHECK_EQ(byCreaturesPetHolder.GetAuraDuration(), whole);

        HolderStorage byNobody;
        SpellAuraHolder& byNobodyHolder = TimedHolder(byNobody, whole, whole);
        ApplyCurse(curse.spellId, player, NULL, byNobodyHolder, true);
        CHECK_EQ(byNobodyHolder.GetAuraDuration(), whole);
        CHECK_EQ(byNobodyHolder.GetAuraMaxDuration(), whole);

        // The call before the add (`real` false) cuts nothing, on a player too.
        HolderStorage before;
        SpellAuraHolder& beforeHolder = TimedHolder(before, whole, whole);
        ApplyCurse(curse.spellId, player, &warlock, beforeHolder, false);
        CHECK_EQ(beforeHolder.GetAuraDuration(), whole);
        CHECK_EQ(beforeHolder.GetAuraMaxDuration(), whole);

        // A holder with less time left than the player's keeps it (a refresh by a dispel's remnant, a saved aura), and its
        // whole duration; one that does not run out is left as it is.
        HolderStorage shorter;
        SpellAuraHolder& shorterHolder = TimedHolder(shorter, whole, curse.playerMs - 1000);
        ApplyCurse(curse.spellId, player, &warlock, shorterHolder, true);
        CHECK_EQ(shorterHolder.GetAuraDuration(), curse.playerMs - 1000);
        CHECK_EQ(shorterHolder.GetAuraMaxDuration(), whole);

        HolderStorage lasting;
        SpellAuraHolder& lastingHolder = TimedHolder(lasting, -1, -1);
        ApplyCurse(curse.spellId, player, &warlock, lastingHolder, true);
        CHECK_EQ(lastingHolder.GetAuraDuration(), int32(-1));
    }

    // The curses with no cut and the banes hold no apply row, so they keep their time on a player.
    CHECK(SpellHandlerRegistry::Game().Find<AuraApplyHook>(CURSE_OF_WEAKNESS) == NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AuraApplyHook>(BANE_OF_DOOM) == NULL);
}

TEST(WarlockLifeTapCurses_BaneOfDoomSummonsAtItsEffectsChanceOfTheHundredRolls)
{
    // A chance of 20 takes the rolls 0 to 19 of the draws 0 to 99: 20 of them.
    uint32 hits = 0;
    for (int32 roll = 0; roll < 100; ++roll)
    {
        bool const summons = Warlock::BaneOfDoomSummons(20, roll);
        CHECK_EQ(summons, roll < 20);
        hits += summons ? 1 : 0;
    }
    CHECK_EQ(hits, uint32(20));

    // A chance of 1 takes the roll 0 alone; 0 or less never; 100 or more always.
    CHECK(Warlock::BaneOfDoomSummons(1, 0));
    CHECK(!Warlock::BaneOfDoomSummons(1, 1));
    for (int32 roll = 0; roll < 100; ++roll)
    {
        CHECK(!Warlock::BaneOfDoomSummons(0, roll));
        CHECK(!Warlock::BaneOfDoomSummons(-20, roll));
        CHECK(Warlock::BaneOfDoomSummons(100, roll));
        CHECK(Warlock::BaneOfDoomSummons(150, roll));
    }
}

TEST(WarlockLifeTapCurses_BaneOfDoomsTickRowLeavesTheTickAndOtherEffectsAlone)
{
    StoreTestEffects();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, DOOM_ROW);
    BareCreature target;
    target.Be(50249, 600020);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);

    // The first effect's tick, a hundred times, with no caster found, so that a roll that hits casts nothing: the tick
    // is the engine's, whatever the roll.
    for (int draw = 0; draw < 100; ++draw)
    {
        uint32 amount = 777;
        PeriodicTickContext tick(target, NULL, row, EFFECT_INDEX_0, AuraHandle(holder), amount, false);
        CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(BANE_OF_DOOM, tick).IsContinue());
        CHECK_EQ(amount, uint32(777));
    }

    // A dummy tick and another effect are left alone.
    uint32 amount = 777;
    PeriodicTickContext dummy(target, NULL, row, EFFECT_INDEX_0, AuraHandle(holder), amount, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(BANE_OF_DOOM, dummy).IsContinue());
    PeriodicTickContext second(target, NULL, row, EFFECT_INDEX_1, AuraHandle(holder), amount, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(BANE_OF_DOOM, second).IsContinue());
    CHECK_EQ(amount, uint32(777));
}

TEST(WarlockLifeTapCurses_TheEbonImpsSummonTakesTheWarlockAsItsOnlyTarget)
{
    StoreTestEffects();
    BareCreature warlock;
    warlock.Be(2961, 600030);
    BareCreature other;
    other.Be(50249, 600031);
    SpellRowStorage storage;
    SpellEntry const& summon = SpellRow(storage, SUMMON_ROW);

    // The summon's effect: whatever the list held, it ends as the warlock alone, final.
    std::list<Unit*> targets;
    targets.push_back(&other);
    targets.push_back(&other);
    uint32 maxTargets = 3;
    SelectTargetsContext ctx(warlock, summon, EFFECT_INDEX_0, 63, targets, maxTargets);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(EBON_IMP_SUMMON, ctx).IsReturn());
    CHECK_EQ(targets.size(), std::size_t(1));
    CHECK(targets.front() == &warlock);

    // The empty list a cast aimed at a point leaves gets the warlock too.
    std::list<Unit*> none;
    SelectTargetsContext empty(warlock, summon, EFFECT_INDEX_0, 63, none, maxTargets);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(EBON_IMP_SUMMON, empty).IsReturn());
    CHECK_EQ(none.size(), std::size_t(1));
    CHECK(none.front() == &warlock);

    // An effect that is no summon keeps its list.
    SpellRowStorage auraStorage;
    SpellEntry const& aura = SpellRow(auraStorage, AURA_ROW);
    std::list<Unit*> kept;
    kept.push_back(&other);
    SelectTargetsContext notSummon(warlock, aura, EFFECT_INDEX_0, 63, kept, maxTargets);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(EBON_IMP_SUMMON, notSummon).IsContinue());
    CHECK_EQ(kept.size(), std::size_t(1));
    CHECK(kept.front() == &other);
}
