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

/// Tests of the warlock's Bane of Havoc, Nether Ward and Nether Protection and of the check-proc rows the proc-trigger
/// arm gave up: destruction/BaneOfHavoc.cpp, destruction/NetherWard.cpp, destruction/NetherProtection.cpp,
/// pets/Voidwalker.cpp, demonology/Decimation.cpp and warlock/ItemSpells.cpp: the rows each registers, in the game's table
/// and the golden too (fifteen keys); the leaves, each at its edges; the truth table the arm had for Cheat Death, held
/// against its own expression over a grid of values; and the rows that run on bare Creatures (update fields allocated; no
/// world, map, template or AI) wherever they cast nothing: an effect but the first, an event with no spell or a physical
/// one, a hit nothing of which an absorb took, a holder with no such effect, a unit that holds no talent. A row that would
/// cast needs a world and a player: scenarios 1366 to 1368 record the copy, the ward and the buffs in play.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/warlock/ItemSpells.h"
#include "spells/classes/warlock/demonology/Decimation.h"
#include "spells/classes/warlock/destruction/BaneOfHavoc.h"
#include "spells/classes/warlock/destruction/NetherProtection.h"
#include "spells/classes/warlock/destruction/NetherWard.h"
#include "spells/classes/warlock/pets/Voidwalker.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/SpellCooldownMgr.h"
#include "Creature.h"
#include "DBCStructure.h"
#include "ObjectGuid.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace
{
    uint32 const BANE_OF_HAVOC = 80240;
    uint32 const HAVOC_TRACKER = 85466;
    uint32 const HAVOC_COPY = 85455;
    uint32 const DEMON_ARMOR = 687;
    uint32 const FEL_ARMOR = 28176;
    uint32 const NETHER_WARD_TALENT = 91713;
    uint32 const NETHER_PROTECTION_RANK_1 = 30299;
    uint32 const NETHER_PROTECTION_RANK_2 = 30301;
    uint32 const CONSUME_SHADOWS = 17767;
    uint32 const DECIMATION_RANK_1 = 63156;
    uint32 const DECIMATION_RANK_2 = 63158;
    uint32 const CHEAT_DEATH = 28845;
    uint32 const INCINERATE = 29722;
    uint32 const IMMOLATE = 348;
    uint32 const HELLFIRE_BURN = 1949;
    uint32 const HELLFIRE_TICK = 5857;
    uint32 const SEED_EXPLOSION = 27285;
    uint32 const RAIN_OF_FIRE_TICK = 42223;
    uint32 const FROSTBOLT = 116;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            // Unit::CleanupsBeforeDelete tears down an in-world unit only while the update fields exist. The holders
            // HoldAura put in the map are the test's own and leave the map first.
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

    // A Spell.dbc row with only its id and school mask, which the contexts name; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId, uint32 schoolMask = 0)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        row->SchoolMask = schoolMask;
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

    // The on-proc row of `spellId` for an event of `procSpellId` (school mask `schoolMask`; 0 for no spell) that dealt
    // `damage`, at effect `index` of the aura held by `owner`, whose amount is `amount`, `victim` the other unit of the
    // event (NULL for none).
    SpellAuraProcResult OnProc(uint32 spellId, BareCreature& owner, BareCreature* victim, SpellEffectIndex index,
                               uint32 procSpellId, uint32 schoolMask, int32 amount, uint32 damage)
    {
        SpellRowStorage auraRow;
        SpellRowStorage procRow;
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        SpellCooldownMgr cooldowns;
        SpellEntry const* procSpell = procSpellId ? &SpellRow(procRow, procSpellId, schoolMask) : NULL;
        OnProcContext ctx(owner, victim, SpellRow(auraRow, spellId), index, AuraHandle(holder), procSpell,
                          PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, damage, amount, ObjectGuid(), 0,
                          NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<OnProcHook>(spellId, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }

    // What the check-proc row of `spellId` answers for an event that dealt `damage`, of which an absorb took `absorbed`,
    // on `owner`, with `victim` the other unit of the event: 1 for Continue, 0 for Return(false), -1 for Return(true) and
    // -2 for a spell with no row.
    int CheckProc(uint32 spellId, BareCreature& owner, BareCreature* victim, uint32 damage, uint32 absorbed)
    {
        SpellRowStorage auraRow;
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        CheckProcContext ctx(owner, victim, SpellRow(auraRow, spellId), AuraHandle(holder), NULL,
                             PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, damage, absorbed);
        SpellHandlerOutcome<bool> outcome = SpellHandlerRegistry::Game().Dispatch<CheckProcHook>(spellId, ctx);
        if (outcome.IsContinue())
        {
            return 1;
        }
        if (!outcome.IsReturn())
        {
            return -2;
        }
        return outcome.GetValue() ? -1 : 0;
    }
}

TEST(WarlockHavocWards_TheSixFilesHoldTheirEighteenRowsInTheGameAndTheGolden)
{
    // Bane of Havoc: the apply and the removal of the bane, the tracker's on-proc row; Nether Ward: the amount rows of the
    // two armors, the apply and the removal of the talent; Nether Protection: the check-proc and on-proc rows of both
    // ranks; the Voidwalker, Decimation's two ranks and Cheat Death: a check-proc row each; the item spells (WL28) add
    // the on-proc rows of the three set bonuses. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterBaneOfHavoc(registry), uint32(3));
    CHECK_EQ(Warlock::RegisterNetherWard(registry), uint32(4));
    CHECK_EQ(Warlock::RegisterNetherProtection(registry), uint32(4));
    CHECK_EQ(Warlock::RegisterVoidwalker(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterDecimation(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterItemSpells(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(18));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(6));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(6));

    struct Key
    {
        uint32 site;
        uint32 spellId;
    };
    Key const keys[] =
    {
        { AuraAmountHook::Key, DEMON_ARMOR },
        { AuraAmountHook::Key, FEL_ARMOR },
        { AuraApplyHook::Key, BANE_OF_HAVOC },
        { AuraApplyHook::Key, NETHER_WARD_TALENT },
        { AuraRemoveHook::Key, BANE_OF_HAVOC },
        { AuraRemoveHook::Key, NETHER_WARD_TALENT },
        { CheckProcHook::Key, NETHER_PROTECTION_RANK_1 },
        { CheckProcHook::Key, NETHER_PROTECTION_RANK_2 },
        { CheckProcHook::Key, CONSUME_SHADOWS },
        { CheckProcHook::Key, DECIMATION_RANK_1 },
        { CheckProcHook::Key, DECIMATION_RANK_2 },
        { CheckProcHook::Key, CHEAT_DEATH },
        { OnProcHook::Key, HAVOC_TRACKER },
        { OnProcHook::Key, NETHER_PROTECTION_RANK_1 },
        { OnProcHook::Key, NETHER_PROTECTION_RANK_2 },
        { OnProcHook::Key, 37377 },
        { OnProcHook::Key, 37381 },
        { OnProcHook::Key, 39437 },
    };
    std::vector<std::pair<uint32, uint32> > const own = registry.Keys();
    CHECK_EQ(own.size(), sizeof(keys) / sizeof(keys[0]));
    for (Key const& key : keys)
    {
        CHECK(SpellHandlerGolden::Holds(std::make_pair(key.site, key.spellId)));
        CHECK(std::binary_search(own.begin(), own.end(), std::make_pair(key.site, key.spellId)));
    }

    // The game's table runs the same bodies.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraAmountHook>(DEMON_ARMOR) == registry.Find<AuraAmountHook>(DEMON_ARMOR));
    CHECK(game.Find<AuraAmountHook>(FEL_ARMOR) == registry.Find<AuraAmountHook>(FEL_ARMOR));
    CHECK(game.Find<AuraApplyHook>(BANE_OF_HAVOC) == registry.Find<AuraApplyHook>(BANE_OF_HAVOC));
    CHECK(game.Find<AuraRemoveHook>(NETHER_WARD_TALENT) == registry.Find<AuraRemoveHook>(NETHER_WARD_TALENT));
    CHECK(game.Find<OnProcHook>(HAVOC_TRACKER) == registry.Find<OnProcHook>(HAVOC_TRACKER));
    CHECK(game.Find<CheckProcHook>(CHEAT_DEATH) == registry.Find<CheckProcHook>(CHEAT_DEATH));

    // The talent's two ranks and the two armors share their bodies, as do Decimation's two ranks.
    CHECK(registry.Find<CheckProcHook>(NETHER_PROTECTION_RANK_1) == registry.Find<CheckProcHook>(NETHER_PROTECTION_RANK_2));
    CHECK(registry.Find<OnProcHook>(NETHER_PROTECTION_RANK_1) == registry.Find<OnProcHook>(NETHER_PROTECTION_RANK_2));
    CHECK(registry.Find<AuraAmountHook>(DEMON_ARMOR) == registry.Find<AuraAmountHook>(FEL_ARMOR));
    CHECK(registry.Find<CheckProcHook>(DECIMATION_RANK_1) == registry.Find<CheckProcHook>(DECIMATION_RANK_2));

    // The copy has no row: the engine's own cast handles it, and its attributes (no crit, no done bonus, the table) decide
    // its number. Nor have the armors a proc row here (Fel Armor's are WarlockFelArmorDarkIntentTest's), the buffs, the
    // Voidwalker's trigger spell, Decimation's buff and the item's trigger spell.
    CHECK(registry.Find<CritChanceHook>(HAVOC_COPY) == NULL);
    CHECK(registry.Find<OnProcHook>(HAVOC_COPY) == NULL);
    CHECK(registry.Find<OnProcHook>(BANE_OF_HAVOC) == NULL);
    CHECK(registry.Find<OnProcHook>(DEMON_ARMOR) == NULL);
    for (uint32 spellId : { uint32(54370), uint32(54372), uint32(54501), uint32(63165), uint32(63167), uint32(28846), uint32(91711) })
    {
        CHECK(registry.Find<CheckProcHook>(spellId) == NULL);
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
    }
}

TEST(WarlockHavocWards_TheCopyIsAShareOfTheDamageCutAsTheEngineCutsIt)
{
    CHECK_EQ(Warlock::HavocShare(1000, 15), int32(150));
    CHECK_EQ(Warlock::HavocShare(7, 15), int32(1));         // 105 over 100
    CHECK_EQ(Warlock::HavocShare(6, 15), int32(0));         // 90 over 100
    CHECK_EQ(Warlock::HavocShare(1, 15), int32(0));
    CHECK_EQ(Warlock::HavocShare(1409, 15), int32(211));    // 21135 over 100

    // Nothing for no damage or a percent that gives none.
    CHECK_EQ(Warlock::HavocShare(0, 15), int32(0));
    CHECK_EQ(Warlock::HavocShare(-1000, 15), int32(0));
    CHECK_EQ(Warlock::HavocShare(1000, 0), int32(0));
    CHECK_EQ(Warlock::HavocShare(1000, -15), int32(0));

    // The product is reckoned wide: the largest damage cannot overflow, and a hundred percent is the whole of it.
    CHECK_EQ(Warlock::HavocShare(INT32_MAX, 15), int32(322122547));
    CHECK_EQ(Warlock::HavocShare(INT32_MAX, 100), INT32_MAX);
    CHECK_EQ(Warlock::HavocShare(INT32_MAX, 1000), INT32_MAX);
}

TEST(WarlockHavocWards_ADamageEventIsCopiedUnlessItHasNoSpellNoVictimNoDamageOrIsOneOfTheFourExceptions)
{
    // His direct hits and ticks and each unit an area spell strikes are copied, and so is his burn of himself.
    CHECK(Warlock::HavocCopies(INCINERATE, true, 1000, false));
    CHECK(Warlock::HavocCopies(IMMOLATE, true, 1, false));
    CHECK(Warlock::HavocCopies(RAIN_OF_FIRE_TICK, true, 1000, false));
    CHECK(Warlock::HavocCopies(HELLFIRE_BURN, true, 700, false));

    // The copy itself, Seed of Corruption's explosion and Hellfire's tick at the units around him are not.
    CHECK(!Warlock::HavocCopies(HAVOC_COPY, true, 1000, false));
    CHECK(!Warlock::HavocCopies(SEED_EXPLOSION, true, 1000, false));
    CHECK(!Warlock::HavocCopies(HELLFIRE_TICK, true, 1000, false));

    // No spell (a melee swing: physical damage is not copied), no victim, no damage and the baned unit itself.
    CHECK(!Warlock::HavocCopies(0, true, 1000, false));
    CHECK(!Warlock::HavocCopies(INCINERATE, false, 1000, false));
    CHECK(!Warlock::HavocCopies(INCINERATE, true, 0, false));
    CHECK(!Warlock::HavocCopies(INCINERATE, true, -5, false));
    CHECK(!Warlock::HavocCopies(INCINERATE, true, 1000, true));
    CHECK(!Warlock::HavocCopies(IMMOLATE, true, 1000, true));
}

TEST(WarlockHavocWards_TheArmorsOverrideNamesNetherWardWithTheTalentAndShadowWardWithout)
{
    CHECK_EQ(Warlock::WardOverride(true), int32(91711));
    CHECK_EQ(Warlock::WardOverride(false), int32(6229));
}

TEST(WarlockHavocWards_ThePerSchoolBuffIsThatOfTheFirstSchoolOfTheSpell)
{
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_HOLY), uint32(54370));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_FIRE), uint32(54371));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_FROST), uint32(54372));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_ARCANE), uint32(54373));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_SHADOW), uint32(54374));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_NATURE), uint32(54375));

    // A physical first school and no school give none, a spell of several schools the buff of the lowest bit (Fire is
    // below Frost, Holy below all), as the engine's first-school rule picks it.
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_NORMAL), uint32(0));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_NONE), uint32(0));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_NORMAL | SPELL_SCHOOL_MASK_FIRE), uint32(0));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_ALL), uint32(0));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_FIRE | SPELL_SCHOOL_MASK_FROST), uint32(54371));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_MAGIC), uint32(54370));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_SHADOW | SPELL_SCHOOL_MASK_ARCANE), uint32(54374));

    // Any absorbed part gives the buff its chance; none gives none.
    CHECK(Warlock::NetherProtectionTakes(1));
    CHECK(Warlock::NetherProtectionTakes(5000));
    CHECK(!Warlock::NetherProtectionTakes(0));
}

TEST(WarlockHavocWards_ConsumeShadowsCastsItsStealthDetectionAtTheFirstTickOnly)
{
    CHECK(Warlock::ConsumeShadowsTakes(0));
    CHECK(Warlock::ConsumeShadowsTakes(1));
    CHECK(!Warlock::ConsumeShadowsTakes(2));
    CHECK(!Warlock::ConsumeShadowsTakes(3));
}

TEST(WarlockHavocWards_DecimationActsAtOrBelowTheTalentsPercentOfTheVictimsHealth)
{
    // 2500 of 10000 is at 25, 2501 is not, 2550 (25.5 percent, which the engine's whole-percent cut took) is not, 2600
    // (26 percent) is not; a boss's health past 42.9 million (where the cut's 32-bit product overflowed) reads exactly.
    CHECK(Warlock::DecimationTakes(2500, 10000, 25));
    CHECK(Warlock::DecimationTakes(2499, 10000, 25));
    CHECK(!Warlock::DecimationTakes(2501, 10000, 25));
    CHECK(!Warlock::DecimationTakes(2550, 10000, 25));
    CHECK(Warlock::DecimationTakes(50000000, 200000000, 25));
    CHECK(!Warlock::DecimationTakes(50000001, 200000000, 25));
    CHECK(!Warlock::DecimationTakes(2600, 10000, 25));
    CHECK(Warlock::DecimationTakes(2000, 10000, 25));
    CHECK(!Warlock::DecimationTakes(10000, 10000, 25));

    // A victim at no health is below any percent of 0 or more; no maximum and a percent below 0 take nothing.
    CHECK(Warlock::DecimationTakes(0, 10000, 25));
    CHECK(Warlock::DecimationTakes(0, 10000, 0));
    CHECK(!Warlock::DecimationTakes(1, 10000, 0));
    CHECK(!Warlock::DecimationTakes(0, 0, 25));
    CHECK(!Warlock::DecimationTakes(2500, 10000, -1));

    // A boss's health is reckoned wide.
    CHECK(Warlock::DecimationTakes(1000000000u, 4000000000u, 25));
    CHECK(!Warlock::DecimationTakes(1000000001u, 4000000000u, 25));
}

TEST(WarlockHavocWards_CheatDeathActsOnTheHitThatTakesTheHolderFromAtOrAboveAFifthOfHisHealthToBelowIt)
{
    // A fifth of 5000 is 1000: 1000 less 1 is below it, 999 is under it before the hit, and a hit of nothing leaves it.
    CHECK(Warlock::CheatDeathTakes(1000, 5000, 100));
    CHECK(Warlock::CheatDeathTakes(1000, 5000, 1));
    CHECK(!Warlock::CheatDeathTakes(999, 5000, 1));
    CHECK(!Warlock::CheatDeathTakes(1000, 5000, 0));
    CHECK(!Warlock::CheatDeathTakes(0, 5000, 100));

    // From above it: the hit has to take him under it, and a blow that kills him does too.
    CHECK(Warlock::CheatDeathTakes(5000, 5000, 4001));
    CHECK(!Warlock::CheatDeathTakes(5000, 5000, 4000));
    CHECK(Warlock::CheatDeathTakes(5000, 5000, 5000));
    CHECK(Warlock::CheatDeathTakes(1200, 5000, 4000));
    CHECK(!Warlock::CheatDeathTakes(5000, 5000, 100));

    // A fifth is cut as the engine's integer division cuts it: 5004 over 5 is 1000.
    CHECK(Warlock::CheatDeathTakes(1000, 5004, 1));
    CHECK(!Warlock::CheatDeathTakes(999, 5004, 1));

    // No maximum: a fifth of 0; the arm's signed sum lets a hit take 0 health below it, and refuses one that leaves 0.
    CHECK(Warlock::CheatDeathTakes(0, 0, 1));
    CHECK(!Warlock::CheatDeathTakes(1, 0, 1));

    // The arm's own expression, `health - damage >= a fifth || health < a fifth` refusing, over a grid of values.
    uint32 const maxima[] = { 5000, 5003, 100000 };
    uint32 const healths[] = { 0, 999, 1000, 1001, 2500, 4999, 5000, 20000, 100000 };
    uint32 const damages[] = { 0, 1, 100, 999, 1000, 4000, 5000, 6000, 80000 };
    for (uint32 maxHealth : maxima)
    {
        for (uint32 health : healths)
        {
            if (health > maxHealth)
            {
                continue;
            }
            for (uint32 damage : damages)
            {
                int32 const fifth = int32(maxHealth) / 5;
                bool const armRefuses = int32(health) - int32(damage) >= fifth || int32(health) < fifth;
                CHECK_EQ(Warlock::CheatDeathTakes(health, maxHealth, damage), !armRefuses);
            }
        }
    }
}

TEST(WarlockHavocWards_TheTrackerAndTheBaneRowsCastAndRemoveNothingForAnAuraWhoseCasterIsNotFound)
{
    BareCreature target;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // The apply, before and after the holder is added, with no caster: the row casts nothing and lets the engine go on.
    AuraApplyContext before(target, NULL, SpellRow(row, BANE_OF_HAVOC), AuraHandle(holder), false);
    CHECK(game.Dispatch<AuraApplyHook>(BANE_OF_HAVOC, before).IsContinue());
    AuraApplyContext after(target, NULL, SpellRow(row, BANE_OF_HAVOC), AuraHandle(holder), true);
    CHECK(game.Dispatch<AuraApplyHook>(BANE_OF_HAVOC, after).IsContinue());

    // The removal, in each mode that matters, with no caster: nothing is removed.
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_DISPEL })
    {
        AuraRemoveContext removed(target, NULL, SpellRow(row, BANE_OF_HAVOC), AuraHandle(holder), mode);
        CHECK(game.Dispatch<AuraRemoveHook>(BANE_OF_HAVOC, removed).IsContinue());
    }
}

TEST(WarlockHavocWards_TheTrackerCopiesNothingForAnEffectButTheFirstAndForAWarlockWhoseBaneStandsOnNoUnit)
{
    // A bare warlock has no tracked single-target aura, so no unit is baned: every event answers CANT_TRIGGER, a spell's
    // hit, a tick and a swing alike, as does the tracker's effect but the first.
    BareCreature warlock;
    BareCreature victim;
    for (uint32 procSpellId : { INCINERATE, IMMOLATE, HELLFIRE_BURN, uint32(0) })
    {
        CHECK(OnProc(HAVOC_TRACKER, warlock, &victim, EFFECT_INDEX_0, procSpellId, 4, 0, 1400) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProc(HAVOC_TRACKER, warlock, NULL, EFFECT_INDEX_0, procSpellId, 4, 0, 1400) == SPELL_AURA_PROC_CANT_TRIGGER);
    }
    for (SpellEffectIndex index : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        CHECK(OnProc(HAVOC_TRACKER, warlock, &victim, index, INCINERATE, 4, 0, 1400) == SPELL_AURA_PROC_CANT_TRIGGER);
    }
}

TEST(WarlockHavocWards_TheTrackerAnswersCantTriggerForABaneWhoseUnitIsNotFoundOnHisMap)
{
    // His list names a unit of his bane, but he is in no world and so has no map to find it on: nothing is copied.
    BareCreature warlock;
    BareCreature victim;
    SpellRowStorage baneRow;
    Unit::TrackedAuraTargetMap& tracked = warlock.GetTrackedAuraTargets(TRACK_AURA_TYPE_SINGLE_TARGET);
    tracked.insert(Unit::TrackedAuraTargetMap::value_type(&SpellRow(baneRow, BANE_OF_HAVOC),
                                                          ObjectGuid(HIGHGUID_UNIT, uint32(600061), uint32(600061))));
    CHECK(OnProc(HAVOC_TRACKER, warlock, &victim, EFFECT_INDEX_0, INCINERATE, 4, 0, 1400) == SPELL_AURA_PROC_CANT_TRIGGER);
    tracked.clear();
}

TEST(WarlockHavocWards_NetherProtectionIsRefusedForAHitThatNoAbsorbTookAnythingOf)
{
    BareCreature warlock;
    BareCreature camel;
    for (uint32 spellId : { NETHER_PROTECTION_RANK_1, NETHER_PROTECTION_RANK_2 })
    {
        // Return(false): the whole holder is left out of the event.
        CHECK_EQ(CheckProc(spellId, warlock, &camel, 1400, 0), 0);
        CHECK_EQ(CheckProc(spellId, warlock, &camel, 0, 0), 0);
        CHECK_EQ(CheckProc(spellId, warlock, NULL, 1400, 0), 0);

        // Continue: the engine's own rules decide, for a hit an absorb took part of and for one it took whole.
        CHECK_EQ(CheckProc(spellId, warlock, &camel, 900, 500), 1);
        CHECK_EQ(CheckProc(spellId, warlock, &camel, 0, 1400), 1);
    }
}

TEST(WarlockHavocWards_NetherProtectionCastsNothingForAnEffectButTheFirstAnEventWithNoSpellOrAPhysicalOne)
{
    BareCreature warlock;
    BareCreature camel;
    for (uint32 spellId : { NETHER_PROTECTION_RANK_1, NETHER_PROTECTION_RANK_2 })
    {
        // The second effect (the +100 on Nether Ward's chance) reaches the row for the same hit.
        for (SpellEffectIndex index : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
        {
            CHECK(OnProc(spellId, warlock, &camel, index, FROSTBOLT, SPELL_SCHOOL_MASK_FROST, 15, 0) == SPELL_AURA_PROC_CANT_TRIGGER);
        }

        // No spell (a swing), a physical spell, and a spell of no school give no buff.
        CHECK(OnProc(spellId, warlock, &camel, EFFECT_INDEX_0, 0, 0, 15, 0) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProc(spellId, warlock, &camel, EFFECT_INDEX_0, 172, SPELL_SCHOOL_MASK_NORMAL, 15, 0) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProc(spellId, warlock, &camel, EFFECT_INDEX_0, 172, SPELL_SCHOOL_MASK_NONE, 15, 0) == SPELL_AURA_PROC_CANT_TRIGGER);
    }
}

TEST(WarlockHavocWards_TheArmorsOverrideAmountFollowsTheTalentTheirHolderHolds)
{
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    SpellRowStorage row;
    BareCreature warlock;
    for (uint32 armor : { DEMON_ARMOR, FEL_ARMOR })
    {
        // The third effect, the override of Shadow Ward: the data's 6112, which names no spell, becomes Shadow Ward for a
        // warlock without the talent. The armor's other effects keep their amounts.
        int32 amount = 6112;
        AuraAmountContext third(&warlock, warlock, SpellRow(row, armor), EFFECT_INDEX_2, amount);
        CHECK(game.Dispatch<AuraAmountHook>(armor, third).IsContinue());
        CHECK_EQ(amount, int32(6229));
        for (SpellEffectIndex index : { EFFECT_INDEX_0, EFFECT_INDEX_1 })
        {
            amount = 90;
            AuraAmountContext other(&warlock, warlock, SpellRow(row, armor), index, amount);
            CHECK(game.Dispatch<AuraAmountHook>(armor, other).IsContinue());
            CHECK_EQ(amount, int32(90));
        }
    }

    // With the talent it is Nether Ward's absorb, whoever cast the aura (the unit the aura is made for holds the talent).
    HolderStorage storage;
    warlock.HoldAura(NETHER_WARD_TALENT, EmptyHolder(storage));
    for (uint32 armor : { DEMON_ARMOR, FEL_ARMOR })
    {
        int32 amount = 6112;
        AuraAmountContext talented(&warlock, warlock, SpellRow(row, armor), EFFECT_INDEX_2, amount);
        game.Dispatch<AuraAmountHook>(armor, talented);
        CHECK_EQ(amount, int32(91711));

        amount = 6112;
        AuraAmountContext noCaster(NULL, warlock, SpellRow(row, armor), EFFECT_INDEX_2, amount);
        game.Dispatch<AuraAmountHook>(armor, noCaster);
        CHECK_EQ(amount, int32(91711));
    }
}

TEST(WarlockHavocWards_TheTalentsRowsLeaveAWarlockInNoArmorAsTheyFindHim)
{
    // A warlock in no armor: learning or losing the talent changes nothing and the engine goes on.
    BareCreature warlock;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    AuraApplyContext before(warlock, &warlock, SpellRow(row, NETHER_WARD_TALENT), AuraHandle(holder), false);
    CHECK(game.Dispatch<AuraApplyHook>(NETHER_WARD_TALENT, before).IsContinue());
    AuraApplyContext after(warlock, &warlock, SpellRow(row, NETHER_WARD_TALENT), AuraHandle(holder), true);
    CHECK(game.Dispatch<AuraApplyHook>(NETHER_WARD_TALENT, after).IsContinue());
    AuraRemoveContext removed(warlock, &warlock, SpellRow(row, NETHER_WARD_TALENT), AuraHandle(holder),
                              AURA_REMOVE_BY_DEFAULT);
    CHECK(game.Dispatch<AuraRemoveHook>(NETHER_WARD_TALENT, removed).IsContinue());
    CHECK(warlock.GetSpellAuraHolderMap().empty());
}

TEST(WarlockHavocWards_TheVoidwalkerAndDecimationAndCheatDeathRowsRefuseWhatTheirHoldersCannotAnswer)
{
    BareCreature owner;
    BareCreature victim;

    // Consume Shadows: a holder with no heal effect is refused at every tick.
    CHECK_EQ(CheckProc(CONSUME_SHADOWS, owner, &victim, 0, 0), 0);

    // Decimation: no victim, or a holder with no second effect (no percent), is refused, however low the victim is.
    victim.SetMaxHealth(10000);
    victim.SetHealth(2000);
    for (uint32 spellId : { DECIMATION_RANK_1, DECIMATION_RANK_2 })
    {
        CHECK_EQ(CheckProc(spellId, owner, NULL, 1000, 0), 0);
        CHECK_EQ(CheckProc(spellId, owner, &victim, 1000, 0), 0);
    }

    // Cheat Death reads the holder's own health and the hit: from a fifth to below it goes on to the engine, the rest is
    // refused.
    owner.SetMaxHealth(5000);
    owner.SetHealth(1000);
    CHECK_EQ(CheckProc(CHEAT_DEATH, owner, &victim, 100, 0), 1);
    CHECK_EQ(CheckProc(CHEAT_DEATH, owner, &victim, 0, 0), 0);
    owner.SetHealth(999);
    CHECK_EQ(CheckProc(CHEAT_DEATH, owner, &victim, 100, 0), 0);
    owner.SetHealth(5000);
    CHECK_EQ(CheckProc(CHEAT_DEATH, owner, &victim, 100, 0), 0);
    CHECK_EQ(CheckProc(CHEAT_DEATH, owner, &victim, 4001, 0), 1);
}
