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

/// Tests of warrior/fury/Slam.cpp: the one row it registers at the dummy-effect hook of Slam (1464), in the game's
/// table too; that it runs for the first effect alone, ends the effect with Return, with a target and without one, and,
/// with none of the hits in the test's spell store, casts nothing (the unit's cast returns on the store miss before it
/// touches a map), whether the caster holds Bloodsurge and Single-Minded Fury or not; the hits it picks (50782, or
/// 50783 under Bloodsurge; 81101, or 97992), the rule that tells a Slam Bloodsurge made instant (the cast's own cast
/// time of 0) and the rule for the off hand's hit (the talent and a fitting weapon in each hand); and the spells it
/// names. Scenario 1833 records the hit a cast Slam lands, and scenarios 1936 to 1939 the hits under Bloodsurge and
/// with the talent.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/Slam.h"
#include "spells/classes/warrior/fury/Bloodsurge.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/DummyEffectHook.h"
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
}

TEST(WarriorSlam_TheFileHoldsOneDummyEffectRowForSlamInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterSlam(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(Warrior::SLAM) != NULL);
    CHECK(game.Find<DummyEffectHook>(Warrior::SLAM) == registry.Find<DummyEffectHook>(Warrior::SLAM));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), Warrior::SLAM)));

    // The hits it casts hold no row of this file.
    for (uint32 hit : { Warrior::SLAM_HIT, Warrior::SLAM_HIT_BLOODSURGE, Warrior::SLAM_OFF_HIT,
                        Warrior::SLAM_OFF_HIT_BLOODSURGE })
    {
        CHECK(registry.Find<DummyEffectHook>(hit) == NULL);
    }
}

TEST(WarriorSlam_TheRowEndsTheFirstEffectAndLeavesTheOthersAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterSlam(registry);
    BareCreature caster;
    BareCreature target;
    SpellRowStorage row;
    int32 value = 250;
    int32 word = 3;

    // The second and third effects are not the dummy effect: Continue, nothing changed.
    for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        DummyEffectContext other(caster, &target, NULL, NULL, SpellRow(row, Warrior::SLAM), effect, value, ObjectGuid(),
                                 &target, word);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(Warrior::SLAM, other);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // The first effect ends the effect; the test store holds none of the hits, so nothing lands on either unit.
    DummyEffectContext first(caster, &target, NULL, NULL, SpellRow(row, Warrior::SLAM), EFFECT_INDEX_0, value,
                             ObjectGuid(), &target, word);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(Warrior::SLAM, first);
    CHECK(outcome.IsReturn());
    CHECK_EQ(value, int32(250));
    CHECK_EQ(word, int32(3));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());

    // With no unit target it still ends the effect.
    DummyEffectContext untargeted(caster, NULL, NULL, NULL, SpellRow(row, Warrior::SLAM), EFFECT_INDEX_0, value,
                                  ObjectGuid(), NULL, word);
    CHECK(registry.Dispatch<DummyEffectHook>(Warrior::SLAM, untargeted).IsReturn());
}

TEST(WarriorSlam_TheRowEndsTheEffectForACasterWithBloodsurgeAndSingleMindedFury)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterSlam(registry);
    BareCreature caster;
    BareCreature target;
    HolderStorage bloodsurge;
    HolderStorage talent;
    caster.HoldAura(Warrior::BLOODSURGE_BUFF, EmptyHolder(bloodsurge));
    caster.HoldAura(Warrior::SINGLE_MINDED_FURY, EmptyHolder(talent));
    SpellRowStorage row;
    int32 value = 250;
    int32 word = 3;

    // Both held: the row reads the talent and the hands, and Bloodsurge from the cast under way (the bare caster has
    // none, and the row never spends the buff itself) before it casts anything; the test store holds none of the four
    // hits and the bare caster holds no weapon in either hand, so nothing lands, and the effect ends with its value and
    // the word as they were, the two holders where they were.
    DummyEffectContext first(caster, &target, NULL, NULL, SpellRow(row, Warrior::SLAM), EFFECT_INDEX_0, value,
                             ObjectGuid(), &target, word);
    CHECK(registry.Dispatch<DummyEffectHook>(Warrior::SLAM, first).IsReturn());
    CHECK_EQ(value, int32(250));
    CHECK_EQ(word, int32(3));
    CHECK_EQ(caster.Auras().GetSpellAuraHolderMap().size(), std::size_t(2));
    CHECK(caster.Auras().HasAura(Warrior::BLOODSURGE_BUFF));
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(WarriorSlam_BloodsurgePicksTheTwinsOfTheMainAndTheOffHandHit)
{
    CHECK_EQ(Warrior::SlamHitFor(false), uint32(50782));
    CHECK_EQ(Warrior::SlamHitFor(true), uint32(50783));
    CHECK_EQ(Warrior::SlamOffHitFor(false), uint32(81101));
    CHECK_EQ(Warrior::SlamOffHitFor(true), uint32(97992));

    // the picks are the constants the hits go by, and none is the dummy cast
    CHECK_EQ(Warrior::SlamHitFor(false), Warrior::SLAM_HIT);
    CHECK_EQ(Warrior::SlamHitFor(true), Warrior::SLAM_HIT_BLOODSURGE);
    CHECK_EQ(Warrior::SlamOffHitFor(false), Warrior::SLAM_OFF_HIT);
    CHECK_EQ(Warrior::SlamOffHitFor(true), Warrior::SLAM_OFF_HIT_BLOODSURGE);
    for (bool bloodsurge : { false, true })
    {
        CHECK(Warrior::SlamHitFor(bloodsurge) != Warrior::SLAM);
        CHECK(Warrior::SlamOffHitFor(bloodsurge) != Warrior::SLAM);
    }
}

TEST(WarriorSlam_TheOffHandStrikesOnlyWithTheTalentAndAFittingWeaponInEachHand)
{
    CHECK(Warrior::SlamStrikesWithBothHands(true, true, true));

    // a hand whose weapon does not fit the talent's requirement (a two-hander under Titan's Grip, a shield, an empty
    // hand, a polearm), either of the two or both
    CHECK(!Warrior::SlamStrikesWithBothHands(true, false, true));
    CHECK(!Warrior::SlamStrikesWithBothHands(true, true, false));
    CHECK(!Warrior::SlamStrikesWithBothHands(true, false, false));

    // no talent, whatever the hands hold
    for (bool main : { false, true })
    {
        for (bool off : { false, true })
        {
            CHECK(!Warrior::SlamStrikesWithBothHands(false, main, off));
        }
    }
}

TEST(WarriorSlam_OnlyASlamCastAtNoCastTimeUsedBloodsurge)
{
    // Slam at the cast time 0 that Bloodsurge's -100 percent leaves it
    CHECK(Warrior::SlamUsedBloodsurge(1464, 0));
    CHECK_EQ(Warrior::SLAM, uint32(1464));

    // Slam at its own 1500 ms, and at the 1000 and 500 ms Improved Slam's two ranks leave it (never 0)
    for (int32 castTimeMs : { 1500, 1000, 500 })
    {
        CHECK(!Warrior::SlamUsedBloodsurge(1464, castTimeMs));
    }

    // another spell at 0 (the hits Slam casts are instant), whatever it is
    for (uint32 spellId : { 50782u, 50783u, 81101u, 97992u, 78u, 23881u, 0u })
    {
        CHECK(!Warrior::SlamUsedBloodsurge(spellId, 0));
    }
}

TEST(WarriorSlam_TheSpellsItNamesAreTheClientsDummyHitsAndTalent)
{
    CHECK_EQ(Warrior::SLAM, uint32(1464));
    CHECK_EQ(Warrior::SLAM_HIT, uint32(50782));
    CHECK_EQ(Warrior::SLAM_HIT_BLOODSURGE, uint32(50783));
    CHECK_EQ(Warrior::SLAM_OFF_HIT, uint32(81101));
    CHECK_EQ(Warrior::SLAM_OFF_HIT_BLOODSURGE, uint32(97992));
    CHECK_EQ(Warrior::SINGLE_MINDED_FURY, uint32(81099));
    CHECK_EQ(Warrior::SINGLE_MINDED_FURY, WarriorTests::SINGLE_MINDED_FURY);
    CHECK_EQ(Warrior::BLOODSURGE_BUFF, uint32(46916));
}
