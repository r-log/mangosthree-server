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

/// Tests of warrior/fury/DieByTheSword.cpp: the two check-proc rows (one a rank, in the game's table and the golden
/// too); the test of 20 percent of the maximum health (a hit brings him to it or below); the proc flags of a hit he
/// takes; and the row's body: a taken hit that carries damage and leaves him at 20 percent or less goes on, any other
/// event and a unit that holds either buff is refused. Scenario 1940 records the proc, the 120 second lock and both
/// ranks' buffs.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/DieByTheSword.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI. The holders HoldAura put in the
    // holder map are the test's own storage and leave the map first.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`, so UnitAuras::HasAura(spellId) finds it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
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

    // A Spell.dbc row with only its id, which the context names; it is not in the spell store.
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

    // A holder's storage without its constructor, every byte 0 (its caster guid is the empty one).
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // What the row answers for `owner` taking a hit of `damage` of the flags `flags`.
    SpellHandlerOutcome<bool> CheckHit(SpellHandlerRegistry const& registry, Unit const& owner, uint32 flags, uint32 damage)
    {
        SpellRowStorage auraRow;
        HolderStorage storage;
        CheckProcContext ctx(owner, NULL, SpellRow(auraRow, 81914), AuraHandle(EmptyHolder(storage)), NULL, flags,
                             PROC_EX_NORMAL_HIT, damage);
        return registry.Dispatch<CheckProcHook>(81914, ctx);
    }
}

TEST(WarriorDieByTheSword_TheFileHoldsOneCheckProcRowForEachRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterDieByTheSword(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { 81913u, 81914u })
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
        CHECK(registry.Find<OnProcHook>(rank) == NULL);
    }
    CHECK(registry.Find<CheckProcHook>(81913) == registry.Find<CheckProcHook>(81914));
    CHECK_EQ(Warrior::DIE_BY_THE_SWORD_RANK_1, uint32(81913));
    CHECK_EQ(Warrior::DIE_BY_THE_SWORD_RANK_2, uint32(81914));

    // the buffs the ranks cast hold no row of this file
    for (uint32 buff : { 85386u, 86624u })
    {
        CHECK(registry.Find<CheckProcHook>(buff) == NULL);
    }
    CHECK_EQ(Warrior::DIE_BY_THE_SWORD_BUFF_RANK_1, uint32(85386));
    CHECK_EQ(Warrior::DIE_BY_THE_SWORD_BUFF_RANK_2, uint32(86624));
}

TEST(WarriorDieByTheSword_AHitBringsHimToTwentyPercentWhenHisHealthLessTheDamageIsAtMostAFifthOfHisMaximum)
{
    CHECK_EQ(Warrior::DIE_BY_THE_SWORD_PERCENT, uint32(20));

    // 150000 maximum: the line is 30000
    CHECK(Warrior::BroughtToTwentyPercent(40000, 150000, 15000));      // 25000 left, 16 percent
    CHECK(!Warrior::BroughtToTwentyPercent(150000, 150000, 60000));    // 90000 left, 60 percent
    CHECK(Warrior::BroughtToTwentyPercent(30000, 150000, 0));          // on the line
    CHECK(!Warrior::BroughtToTwentyPercent(30001, 150000, 0));         // one above it
    CHECK(Warrior::BroughtToTwentyPercent(45000, 150000, 15000));      // the damage lands him on the line
    CHECK(!Warrior::BroughtToTwentyPercent(45001, 150000, 15000));     // one above it

    // a hit that is more than his health (a killing blow) brings him to it, and no unsigned wrap hides it
    CHECK(Warrior::BroughtToTwentyPercent(1000, 150000, 5000));
    CHECK(Warrior::BroughtToTwentyPercent(0, 150000, 1));

    // a fifth of an odd maximum truncates: 20 of 100 the line is 20, of 109 it is 21 (2180 over 100)
    CHECK(Warrior::BroughtToTwentyPercent(21, 109, 0));
    CHECK(!Warrior::BroughtToTwentyPercent(22, 109, 0));

    // a maximum that overflows 32 bits when multiplied by 20 still reads right
    CHECK(Warrior::BroughtToTwentyPercent(800000000, 4000000000u, 0));
    CHECK(!Warrior::BroughtToTwentyPercent(800000001, 4000000000u, 0));
}

TEST(WarriorDieByTheSword_TheTakenHitFlagsAreTheSevenOfTheWorldsRow)
{
    // the proc flags the world's row gives rank 2 (and, with it, rank 1): 664232
    CHECK_EQ(Warrior::DIE_BY_THE_SWORD_TAKEN_HITS, uint32(664232));
    CHECK_EQ(uint32(PROC_FLAG_TAKEN_MELEE_HIT), uint32(0x8));
    CHECK_EQ(uint32(PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT), uint32(0x20000));
    CHECK_EQ(uint32(PROC_FLAG_ON_TAKE_PERIODIC), uint32(0x80000));

    // none of the flags of a hit he deals
    CHECK_EQ(Warrior::DIE_BY_THE_SWORD_TAKEN_HITS & PROC_FLAG_SUCCESSFUL_MELEE_HIT, uint32(0));
    CHECK_EQ(Warrior::DIE_BY_THE_SWORD_TAKEN_HITS & PROC_FLAG_SUCCESSFUL_AOE_SPELL_HIT, uint32(0));
    CHECK_EQ(Warrior::DIE_BY_THE_SWORD_TAKEN_HITS & PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, uint32(0));
}

TEST(WarriorDieByTheSword_TheRowLetsThroughOnlyATakenHitThatLeavesHimAtTwentyPercentOrLess)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterDieByTheSword(registry);
    BareCreature warrior;
    warrior.SetMaxHealth(150000);

    // a hit of 15000 that leaves him at 16 percent, whichever taken flag carries it: Continue (the engine's own test,
    // the lock and the buff's cast follow)
    warrior.SetHealth(40000);
    for (uint32 flags : { uint32(PROC_FLAG_TAKEN_MELEE_HIT), uint32(PROC_FLAG_TAKEN_MELEE_SPELL_HIT),
                          uint32(PROC_FLAG_TAKEN_RANGED_HIT), uint32(PROC_FLAG_TAKEN_RANGED_SPELL_HIT),
                          uint32(PROC_FLAG_TAKEN_AOE_SPELL_HIT), uint32(PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT),
                          uint32(PROC_FLAG_ON_TAKE_PERIODIC),
                          uint32(PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT | PROC_FLAG_TAKEN_ANY_DAMAGE) })
    {
        SpellHandlerOutcome<bool> const outcome = CheckHit(registry, warrior, flags, 15000);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // a hit that leaves him at 60 percent: Return(false)
    warrior.SetHealth(150000);
    SpellHandlerOutcome<bool> hit = CheckHit(registry, warrior, PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT, 60000);
    CHECK(hit.IsReturn());
    CHECK(!hit.GetValue());

    // on the line, 30000 left, and one above it
    warrior.SetHealth(45000);
    CHECK(CheckHit(registry, warrior, PROC_FLAG_TAKEN_MELEE_HIT, 15000).IsContinue());
    warrior.SetHealth(45001);
    CHECK(CheckHit(registry, warrior, PROC_FLAG_TAKEN_MELEE_HIT, 15000).IsReturn());

    // a hit his absorbs took whole carries no damage: refused, though he stands below the line
    warrior.SetHealth(20000);
    SpellHandlerOutcome<bool> absorbed = CheckHit(registry, warrior, PROC_FLAG_TAKEN_MELEE_HIT, 0);
    CHECK(absorbed.IsReturn());
    CHECK(!absorbed.GetValue());

    // an event of the flags of a hit he deals (rank 1's data holds an area hit of his own) is refused, however much
    // damage it carries
    warrior.SetHealth(20000);
    for (uint32 flags : { uint32(PROC_FLAG_SUCCESSFUL_MELEE_HIT), uint32(PROC_FLAG_SUCCESSFUL_AOE_SPELL_HIT),
                          uint32(PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT), uint32(PROC_FLAG_NONE) })
    {
        SpellHandlerOutcome<bool> const outcome = CheckHit(registry, warrior, flags, 10000);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }
}

TEST(WarriorDieByTheSword_TheRowRefusesAHitWhileEitherBuffStands)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterDieByTheSword(registry);
    BareCreature plain;
    BareCreature rankOne;
    BareCreature rankTwo;
    HolderStorage first;
    HolderStorage second;
    rankOne.HoldAura(85386, EmptyHolder(first));
    rankTwo.HoldAura(86624, EmptyHolder(second));
    for (BareCreature* warrior : { &plain, &rankOne, &rankTwo })
    {
        warrior->SetMaxHealth(150000);
        warrior->SetHealth(40000);
    }

    // the same hit: Continue with no buff, Return(false) with either
    CHECK(CheckHit(registry, plain, PROC_FLAG_TAKEN_MELEE_HIT, 15000).IsContinue());
    for (BareCreature* warrior : { &rankOne, &rankTwo })
    {
        SpellHandlerOutcome<bool> const outcome = CheckHit(registry, *warrior, PROC_FLAG_TAKEN_MELEE_HIT, 15000);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }
}
