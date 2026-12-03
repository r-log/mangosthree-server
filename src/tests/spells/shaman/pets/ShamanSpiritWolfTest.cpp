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

/// Tests of spells/classes/shaman/pets/SpiritWolf.cpp and of the summon rules Feral Spirit rides: the pre-hit row of Spirit
/// Walk (58875), in the game's table and the golden too, and its body; the AI the file registers by name and the permit it
/// answers the selector; the two wolves Feral Spirit's effect value lays out as positions (Spells::SummonPositionCount);
/// and that the wolf's AI is the shaman guardians' base with nothing added. The AI itself and the route of prop 1161 to
/// DoSummonGuardian (a pair of guardians, no pet slot, no `character_pet` row) need a world: scenario 1635 records the
/// summon, scenario 1636 Spirit Walk's immunity at the wolf and its master.

#include "TestHarness.h"
#include "CreatureAI.h"
#include "DBCEnums.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/shaman/pets/SpiritWolf.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/pipeline/SummonRules.h"
#include "spells/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <utility>

using namespace ShamanTests;

namespace
{
    uint32 const FERAL_SPIRIT = 51533;
    uint32 const SPIRIT_WALK = 58875;
    uint32 const SPIRIT_WALK_IMMUNITY = 58876;
    uint32 const SPIRIT_WOLF = 29264;

    /// The summon properties of Feral Spirit (1161) and of Force of Nature (1562): both are of the pets group and of the pet
    /// title in the client's data.
    uint32 const FERAL_SPIRIT_PROPERTIES = 1161;
    uint32 const FORCE_OF_NATURE_PROPERTIES = 1562;
}

TEST(ShamanSpiritWolf_SpiritWalkHoldsOnePreHitRowInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterSpiritWolf(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK(registry.Find<PreHitHook>(SPIRIT_WALK) != NULL);
    CHECK_EQ(Shaman::SPIRIT_WALK_SPELL, SPIRIT_WALK);
    CHECK_EQ(Shaman::SPIRIT_WALK_IMMUNITY_SPELL, SPIRIT_WALK_IMMUNITY);

    // Feral Spirit (51533), the wolf's immunity (58876) and the Spirit Wolf's other spells hold no pre-hit row.
    for (uint32 spellId : { FERAL_SPIRIT, SPIRIT_WALK_IMMUNITY, 58861u, 58867u, 58857u })
    {
        CHECK(registry.Find<PreHitHook>(spellId) == NULL);
    }

    // The game's table holds the row, the golden lists it, and every pre-hit row of the game's table is a class script's.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<PreHitHook>(SPIRIT_WALK) == registry.Find<PreHitHook>(SPIRIT_WALK));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), SPIRIT_WALK)));
    CHECK_EQ(game.CountAt(PreHitHook::Key), SpellHandlerGolden::RowsWithClassScripts(registry, PreHitHook::Key));
}

TEST(ShamanSpiritWolf_TheRowAnswersContinueForEachUnitSpiritWalkHitsAndMissesAnotherSpell)
{
    // The class's table and the game's answer Continue for a hit of Spirit Walk; the cast of 58876 at the hit unit is the
    // body's, and the test's spell store holds no 58876, so nothing lands here (scenario 1636 reads it land on the wolf).
    SpellHandlerRegistry registry;
    Shaman::RegisterSpiritWolf(registry);
    BareCreature wolf;
    wolf.Be(SPIRIT_WOLF, 11);
    BareCreature master;
    master.Be(50249, 12);
    SpellRowStorage row;
    for (BareCreature* unit : { &wolf, &master })
    {
        PreHitContext hit(wolf, *unit, SpellRow(row, SPIRIT_WALK), NULL);
        CHECK(registry.Dispatch<PreHitHook>(SPIRIT_WALK, hit).IsContinue());
        PreHitContext inGame(wolf, *unit, SpellRow(row, SPIRIT_WALK), NULL);
        CHECK(SpellHandlerRegistry::Game().Dispatch<PreHitHook>(SPIRIT_WALK, inGame).IsContinue());
    }
    CHECK(wolf.GetSpellAuraHolderMap().empty());
    CHECK(master.GetSpellAuraHolderMap().empty());

    // A spell with no row is a miss.
    PreHitContext other(wolf, master, SpellRow(row, FERAL_SPIRIT), NULL);
    CHECK(registry.Dispatch<PreHitHook>(FERAL_SPIRIT, other).IsMiss());
}

TEST(ShamanSpiritWolf_TheFileRegistersItsAIByTheNameTheWorldGivesTheCreature)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterSpiritWolf(registry), uint32(1));

    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    CHECK(ais.HasItem("SpiritWolfAI"));
    CHECK_STR(Shaman::SPIRIT_WOLF_AI, "SpiritWolfAI");

    // A second registration, on a table of its own, adds its row again but no AI.
    std::size_t const known = ais.GetRegisteredItems().size();
    SpellHandlerRegistry again;
    CHECK_EQ(Shaman::RegisterSpiritWolf(again), uint32(1));
    CHECK_EQ(ais.GetRegisteredItems().size(), known);
}

TEST(ShamanSpiritWolf_TheAIFitsAPetOfItsEntryAndNoOtherCreature)
{
    uint32 const wolf = Shaman::SPIRIT_WOLF_ENTRY;
    CHECK_EQ(wolf, SPIRIT_WOLF);
    CHECK_EQ(Shaman::AssistGuardianPermit(true, wolf, wolf), int(PERMIT_BASE_SPECIAL));
    // A wild summon of the entry (a Creature, not a Pet) and a Pet of another entry, the elementals among them, do not fit.
    CHECK_EQ(Shaman::AssistGuardianPermit(false, wolf, wolf), int(PERMIT_BASE_NO));
    CHECK_EQ(Shaman::AssistGuardianPermit(true, Shaman::FIRE_ELEMENTAL_ENTRY, wolf), int(PERMIT_BASE_NO));
    CHECK_EQ(Shaman::AssistGuardianPermit(true, 15352, wolf), int(PERMIT_BASE_NO));
    CHECK_EQ(Shaman::AssistGuardianPermit(true, 0, wolf), int(PERMIT_BASE_NO));

    // It takes the unit its owner fights when it has no victim of its own, as every guardian of the base does, and keeps
    // its own victim.
    CHECK(Shaman::AssistTakesOwnersVictim(false, true));
    CHECK(!Shaman::AssistTakesOwnersVictim(true, true));
    CHECK(!Shaman::AssistTakesOwnersVictim(false, false));
}

TEST(ShamanSpiritWolf_FeralSpiritsValueOfTwoLaysOutTwoWolfPositions)
{
    // 51533's effect 0 is a summon of the pet title with the value 2: two positions, which Spell::EffectSummonType fills with
    // one guardian each; the engine's count rule keeps the value for every title but the totem's.
    CHECK_EQ(Spells::SummonPositionCount(2, UNITNAME_SUMMON_TITLE_PET, FERAL_SPIRIT_PROPERTIES), uint32(2));
    CHECK_EQ(Spells::SummonPositionCount(2, UNITNAME_SUMMON_TITLE_PET, FORCE_OF_NATURE_PROPERTIES), uint32(2));
    CHECK_EQ(Spells::SummonPositionCount(3, UNITNAME_SUMMON_TITLE_PET, FORCE_OF_NATURE_PROPERTIES), uint32(3));
    // A value of nothing or less is still one wolf.
    CHECK_EQ(Spells::SummonPositionCount(0, UNITNAME_SUMMON_TITLE_PET, FERAL_SPIRIT_PROPERTIES), uint32(1));
    CHECK_EQ(Shaman::FERAL_SPIRIT_SPELL, FERAL_SPIRIT);
    CHECK(FERAL_SPIRIT_PROPERTIES != Spells::kTotemSummonPropertiesBattlestand);
    CHECK(FERAL_SPIRIT_PROPERTIES != Spells::kTotemSummonPropertiesAntiMagicZone);
}
