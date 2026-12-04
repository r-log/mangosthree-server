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
/// Walk (58875) and the on-proc row of Spirit Hunt (58877), in the game's table and the golden too, and their bodies; the
/// AI the file registers by name and the permit it answers the selector; the two wolves Feral Spirit's effect value lays
/// out as positions (Spells::SummonPositionCount); the commanded guardian's properties (1161, never Force of Nature's
/// 1562); and the leaves: the wolves' share of their master's attack power with and without the glyph, Spirit Hunt's heal
/// and the leap's rule. The AI itself, the route of prop 1161 to DoSummonGuardian (a pair of guardians, no pet slot, no
/// `character_pet` row) and the bar need a world: scenario 1635 records the summon, 1636 Spirit Walk's immunity at the
/// wolf and its master, 1711 the bar and the commands, 1712 Spirit Hunt and the share.

#include "TestHarness.h"
#include "CreatureAI.h"
#include "DBCEnums.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/shaman/pets/SpiritWolf.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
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

    uint32 const SPIRIT_HUNT = 58877;
    uint32 const SPIRIT_HUNT_HEAL = 58879;
    uint32 const GLYPH_OF_FERAL_SPIRIT = 63271;

    /// The row of Spirit Hunt run for `damage` at effect `eff` of the wolf `wolf`: the dispatch's answer.
    SpellHandlerOutcome<SpellAuraProcResult> HuntRuns(SpellHandlerRegistry& registry, BareCreature& wolf, SpellEffectIndex eff,
                                                      uint32 damage)
    {
        SpellRowStorage rowStorage;
        SpellEntry const& spell = SpellRow(rowStorage, SPIRIT_HUNT);
        SpellCooldownMgr cooldowns;
        HolderStorage holderStorage;
        OnProcContext ctx(wolf, NULL, spell, eff, AuraHandle(EmptyHolder(holderStorage)), NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT,
                          PROC_EX_NORMAL_HIT, damage, 150, ObjectGuid(), 0, NULL, cooldowns);
        return registry.Dispatch<OnProcHook>(SPIRIT_HUNT, ctx);
    }
}

namespace Spells
{
    /// The engine's leaf (SpellEffectSummonLock.cpp): whether a summon of the pets group with these properties makes
    /// guardians its summoner commands from a pet bar.
    bool CommandedPetsGroup(uint32 propertiesId);
}

TEST(ShamanSpiritWolf_TheFileHoldsSpiritWalksPreHitRowAndSpiritHuntsOnProcRowInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterSpiritWolf(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(SPIRIT_HUNT) != NULL);
    CHECK_EQ(Shaman::SPIRIT_HUNT_AURA, SPIRIT_HUNT);
    CHECK_EQ(Shaman::SPIRIT_HUNT_HEAL, SPIRIT_HUNT_HEAL);
    CHECK_EQ(Shaman::GLYPH_OF_FERAL_SPIRIT, GLYPH_OF_FERAL_SPIRIT);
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

    // Spirit Hunt's on-proc row is in the game's table and the golden, and the legacy dummy-proc row it replaced is in
    // neither; the heal it casts and the glyph hold no on-proc row.
    CHECK(game.Find<OnProcHook>(SPIRIT_HUNT) == registry.Find<OnProcHook>(SPIRIT_HUNT));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), SPIRIT_HUNT)));
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(DummyAuraProcShamanSite::Key), SPIRIT_HUNT)));
    CHECK(game.Find<DummyAuraProcShamanSite>(SPIRIT_HUNT) == NULL);
    CHECK(registry.Find<OnProcHook>(SPIRIT_HUNT_HEAL) == NULL);
    CHECK(registry.Find<OnProcHook>(GLYPH_OF_FERAL_SPIRIT) == NULL);
}

TEST(ShamanSpiritWolf_SpiritHuntsRowAnswersTheProcDoneForItsFirstEffectAndContinuesForTheOthers)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterSpiritWolf(registry);
    BareCreature wolf;
    wolf.Be(SPIRIT_WOLF, 11);

    // Effect 0 answers the proc done (no legacy handler runs after it), for a hit that dealt damage and for one that dealt
    // none (nothing is healed then); the heal itself is cast by the body, which scenario 1712 reads land.
    for (uint32 damage : { 0u, 1u, 1000u })
    {
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = HuntRuns(registry, wolf, EFFECT_INDEX_0, damage);
        CHECK(outcome.IsReturn());
        CHECK_EQ(int(outcome.GetValue()), int(SPELL_AURA_PROC_OK));
    }
    // Another effect of the holder is not the row's.
    CHECK(HuntRuns(registry, wolf, EFFECT_INDEX_1, 1000).IsContinue());
    CHECK(HuntRuns(registry, wolf, EFFECT_INDEX_2, 1000).IsContinue());
}

TEST(ShamanSpiritWolf_TheWolvesTakeAShareOfTheirMastersAttackPowerAndTheGlyphAddsItsOwn)
{
    // The ruling's 30 percent of his attack power, the glyph's effect 0 (30) on top.
    CHECK_EQ(Shaman::SPIRIT_WOLF_ATTACK_POWER_SHARE, 30);
    CHECK_EQ(Shaman::SpiritWolfAttackPower(1000.0f, 30, 0), 300);
    CHECK_EQ(Shaman::SpiritWolfAttackPower(1000.0f, 30, 30), 600);
    CHECK_EQ(Shaman::SpiritWolfAttackPower(3000.0f, 30, 30), 1800);
    // A glyph amount of nothing or less changes nothing; so does a share of nothing or less.
    CHECK_EQ(Shaman::SpiritWolfAttackPower(1000.0f, 30, -5), Shaman::SpiritWolfAttackPower(1000.0f, 30, 0));
    CHECK_EQ(Shaman::SpiritWolfAttackPower(1000.0f, 0, 30), 300);
    CHECK_EQ(Shaman::SpiritWolfAttackPower(1000.0f, -10, 0), 0);
    // No attack power, or a negative one, gives none.
    CHECK_EQ(Shaman::SpiritWolfAttackPower(0.0f, 30, 30), 0);
    CHECK_EQ(Shaman::SpiritWolfAttackPower(-500.0f, 30, 30), 0);
    // The glyph doubles the share: the whole is twice the base's.
    CHECK_EQ(2 * Shaman::SpiritWolfAttackPower(2000.0f, 30, 0), Shaman::SpiritWolfAttackPower(2000.0f, 30, 30));
}

TEST(ShamanSpiritWolf_SpiritHuntHealsAHundredAndFiftyPercentOfTheHitTruncated)
{
    CHECK_EQ(Shaman::SpiritHuntHeal(1000, 150), 1500);
    CHECK_EQ(Shaman::SpiritHuntHeal(101, 150), 151);                    // 151.5 truncated
    CHECK_EQ(Shaman::SpiritHuntHeal(1, 150), 1);
    CHECK_EQ(Shaman::SpiritHuntHeal(0, 150), 0);
    CHECK_EQ(Shaman::SpiritHuntHeal(1000, 0), 0);
    CHECK_EQ(Shaman::SpiritHuntHeal(1000, -150), 0);
    // A hit near the top of the range does not overflow.
    CHECK_EQ(Shaman::SpiritHuntHeal(1000000000u, 150), 1500000000);
}

TEST(ShamanSpiritWolf_AWolfLeapsOnlyWhenTheLeapIsReadyAndTheVictimIsBeyondReachAndWithinThirtyYards)
{
    CHECK_EQ(Shaman::SPIRIT_WOLF_LEAP_RANGE, 30.0f);
    CHECK_EQ(Shaman::SPIRIT_WOLF_LEAP_MS, uint32(20000));
    CHECK(Shaman::WolfLeaps(10.0f, 3.0f, true));
    CHECK(Shaman::WolfLeaps(30.0f, 3.0f, true));                        // the range's edge is in
    CHECK(!Shaman::WolfLeaps(30.5f, 3.0f, true));
    CHECK(!Shaman::WolfLeaps(3.0f, 3.0f, true));                        // in reach: it walks
    CHECK(!Shaman::WolfLeaps(1.0f, 3.0f, true));
    CHECK(!Shaman::WolfLeaps(10.0f, 3.0f, false));                      // the 20 s are not over
}

TEST(ShamanSpiritWolf_OnlyFeralSpiritsPropertiesMakeCommandedGuardians)
{
    // 51533's text puts the wolves "under the command of the Shaman"; Force of Nature's treants (1562) are sent "to
    // attack enemy targets" and keep no bar (the user's ruling 4).
    CHECK(Spells::CommandedPetsGroup(FERAL_SPIRIT_PROPERTIES));
    CHECK(!Spells::CommandedPetsGroup(FORCE_OF_NATURE_PROPERTIES));
    for (uint32 other : { 0u, 1u, 61u, 121u, 647u, 1021u, 1160u, 1162u })
    {
        CHECK(!Spells::CommandedPetsGroup(other));
    }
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
    CHECK_EQ(Shaman::RegisterSpiritWolf(registry), uint32(2));

    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    CHECK(ais.HasItem("SpiritWolfAI"));
    CHECK_STR(Shaman::SPIRIT_WOLF_AI, "SpiritWolfAI");

    // A second registration, on a table of its own, adds its row again but no AI.
    std::size_t const known = ais.GetRegisteredItems().size();
    SpellHandlerRegistry again;
    CHECK_EQ(Shaman::RegisterSpiritWolf(again), uint32(2));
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
    // the bar of a commanded wolf (Passive, Stay, a Follow not ended) holds it off his victim
    CHECK(!Shaman::AssistTakesOwnersVictim(false, true, true));
    CHECK(!Shaman::AssistTakesOwnersVictim(true, true, true));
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
