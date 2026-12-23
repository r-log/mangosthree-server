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

/// Tests of the leaves of the warlock's deaths embrace (affliction/DeathsEmbrace.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/warlock/affliction/DrainLife.h"
#include "spells/classes/warlock/affliction/DeathsEmbrace.h"
#include "spells/classes/warlock/affliction/SoulSiphon.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <set>
#include <string>
#include <utility>

using namespace WarlockTests;

namespace
{
    uint32 const FIRE_SPELL = 133;

    // The Shadow spells of Death's Embrace, ascending.
    uint32 const DEATHS_EMBRACE_SPELLS[] = { 172, 603, 686, 980, 6789, 7814, 17877, 27243, 27285, 30108, 30283, 47897, 48181, 87385 };
}

TEST(WarlockDrainTalents_TheFilesHoldTheirRowsInTheGameAndTheGoldenHoldsTheirKeys)
{
    // Death's Embrace: a damage-done row on each of the fourteen Shadow spells of its mask; Soul Siphon: three; Drain
    // Life's two tick rows are as before. No default.
    SpellHandlerRegistry deaths;
    CHECK_EQ(Warlock::RegisterDeathsEmbrace(deaths), uint32(14));
    CHECK_EQ(deaths.Count(), std::size_t(14));
    CHECK_EQ(deaths.CountDefaults(), std::size_t(0));
    CHECK_EQ(deaths.CountAt(DamageDoneHook::Key), std::size_t(14));
    SpellHandlerRegistry siphon;
    CHECK_EQ(Warlock::RegisterSoulSiphon(siphon), uint32(3));
    CHECK_EQ(siphon.Count(), std::size_t(3));
    CHECK_EQ(siphon.CountDefaults(), std::size_t(0));
    CHECK_EQ(siphon.CountAt(DamageDoneHook::Key), std::size_t(3));
    SpellHandlerRegistry drain;
    CHECK_EQ(Warlock::RegisterDrainLife(drain), uint32(2));
    CHECK_EQ(drain.CountAt(PeriodicTickHook::Key), std::size_t(2));

    // Every key is the game's, and a line of the golden; no id is both files'.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    std::set<uint32> keyed;
    for (uint32 spellId : DEATHS_EMBRACE_SPELLS)
    {
        CHECK(deaths.Find<DamageDoneHook>(spellId) != NULL);
        CHECK(game.Find<DamageDoneHook>(spellId) == deaths.Find<DamageDoneHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), spellId)));
        CHECK(keyed.insert(spellId).second);
    }
    for (uint32 spellId : { DRAIN_LIFE, DRAIN_LIFE_SOULBURN, DRAIN_SOUL })
    {
        CHECK(siphon.Find<DamageDoneHook>(spellId) != NULL);
        CHECK(game.Find<DamageDoneHook>(spellId) == siphon.Find<DamageDoneHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), spellId)));
        CHECK(keyed.insert(spellId).second);
    }
    CHECK_EQ(keyed.size(), std::size_t(17));

    // The talents' own spells, Drain Life's heal, Shadowflame's damage over time and Jinx's two curses hold no
    // damage-done row: the talents' auras are read from the warlock, and the others are outside the lists. (A Fire spell
    // is no proof here: Fireball holds Frostburn's row.)
    for (uint32 spellId : { DEATHS_EMBRACE_1, DEATHS_EMBRACE_2, DEATHS_EMBRACE_3, SOUL_SIPHON_1, SOUL_SIPHON_2,
                            DRAIN_LIFE_HEAL, SHADOWFLAME_DOT, JINX_1, JINX_2, 85421u, 1454u, 86230u, 35195u, 50027u })
    {
        CHECK(game.Find<DamageDoneHook>(spellId) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), spellId)));
    }
}

TEST(WarlockDrainTalents_DeathsEmbracesSpellsAreTheShadowSpellsOfItsMaskInAscendingOrder)
{
    // Corruption, Bane of Doom, Shadow Bolt, Bane of Agony, Death Coil, the Succubus's Lash of Pain, Shadowburn, Seed of
    // Corruption, its detonation, Unstable Affliction, Shadowfury, Shadowflame's hit, Haunt and the Seed's second
    // detonation row: the client's second effect of the talent over [533635, 366867, 0], less Drain Life's heal (no
    // spell carries its bit), the creatures' Lash, Siphon Life and Tug Soul, and the Physical and Fire spells of the mask.
    CHECK_EQ(Warlock::DeathsEmbraceSpellIdCount(), sizeof(DEATHS_EMBRACE_SPELLS) / sizeof(DEATHS_EMBRACE_SPELLS[0]));
    uint32 const* ids = Warlock::DeathsEmbraceSpellIds();
    CHECK(ids != NULL);
    for (std::size_t i = 0; i < Warlock::DeathsEmbraceSpellIdCount(); ++i)
    {
        CHECK_EQ(ids[i], DEATHS_EMBRACE_SPELLS[i]);
        CHECK(i == 0 || ids[i - 1] < ids[i]);
    }

    // Neither drain is in it: Drain Soul's x2 is its own, and Drain Life's talent effect is the heal.
    for (std::size_t i = 0; i < Warlock::DeathsEmbraceSpellIdCount(); ++i)
    {
        CHECK(ids[i] != DRAIN_LIFE && ids[i] != DRAIN_LIFE_SOULBURN && ids[i] != DRAIN_SOUL);
    }
}

TEST(WarlockDrainTalents_DeathsEmbracesRankIsTheHighestPassiveAuraTheWarlockHolds)
{
    StoreTalents();

    BareCreature none;
    CHECK_EQ(Warlock::DeathsEmbraceRank(none), uint32(0));

    BareCreature first, second, both;
    Holders holders;
    holders.Hold(DEATHS_EMBRACE_1, first, first);
    holders.Hold(DEATHS_EMBRACE_2, second, second);
    CHECK_EQ(Warlock::DeathsEmbraceRank(first), uint32(1));
    CHECK_EQ(Warlock::DeathsEmbraceRank(second), uint32(2));

    // Two at once, as a talent learned over a lower rank may leave them for an instant: the higher.
    holders.Hold(DEATHS_EMBRACE_1, both, both);
    holders.Hold(DEATHS_EMBRACE_3, both, both);
    CHECK_EQ(Warlock::DeathsEmbraceRank(both), uint32(3));
    ForgetStored();
}

TEST(WarlockDrainTalents_AtOrBelowPercentIncludesTheBoundary)
{
    // 25.0% is at 25, 25.1% is not; a victim with no health is at any percent, one with no maximum at none.
    CHECK(Warlock::AtOrBelowPercent(2500, 10000, 25));
    CHECK(!Warlock::AtOrBelowPercent(2501, 10000, 25));
    CHECK(Warlock::AtOrBelowPercent(2499, 10000, 25));
    CHECK(Warlock::AtOrBelowPercent(0, 10000, 25));
    CHECK(Warlock::AtOrBelowPercent(25, 100, 25));
    CHECK(!Warlock::AtOrBelowPercent(26, 100, 25));
    CHECK(Warlock::AtOrBelowPercent(10000, 10000, 100));
    CHECK(!Warlock::AtOrBelowPercent(1, 0, 25));
    CHECK(!Warlock::AtOrBelowPercent(0, 0, 25));
    CHECK(!Warlock::AtOrBelowPercent(0, 10000, -1));

    // Exact for the largest health: all of it is above 25 and at 100.
    CHECK(!Warlock::AtOrBelowPercent(0xFFFFFFFFu, 0xFFFFFFFFu, 25));
    CHECK(Warlock::AtOrBelowPercent(0xFFFFFFFFu, 0xFFFFFFFFu, 100));
}

TEST(WarlockDrainTalents_DeathsEmbracesNumbersAreTheClientsData)
{
    // 47198 to 47200: the first effect 1, 2, 3 (Drain Life's heal), the second 4, 8, 12 (the damage), the first rank's
    // third effect 25 (the percent of health).
    StoreTalents();
    CHECK_EQ(Warlock::DeathsEmbraceThreshold(), int32(25));
    CHECK_EQ(Warlock::DeathsEmbraceDamagePercent(1), int32(4));
    CHECK_EQ(Warlock::DeathsEmbraceDamagePercent(2), int32(8));
    CHECK_EQ(Warlock::DeathsEmbraceDamagePercent(3), int32(12));
    CHECK_EQ(Warlock::DeathsEmbraceHealPercent(1), int32(1));
    CHECK_EQ(Warlock::DeathsEmbraceHealPercent(2), int32(2));
    CHECK_EQ(Warlock::DeathsEmbraceHealPercent(3), int32(3));

    // No rank, a rank above the third: none.
    for (uint32 rank : { 0u, 4u, 0xFFFFFFFFu })
    {
        CHECK_EQ(Warlock::DeathsEmbraceDamagePercent(rank), int32(0));
        CHECK_EQ(Warlock::DeathsEmbraceHealPercent(rank), int32(0));
    }
    ForgetStored();
}

TEST(WarlockDrainTalents_DeathsEmbracesFactorAndHealExtraAreGivenAtOrBelowThe25)
{
    StoreTalents();

    // The damage: (100 + 4, 8, 12) / 100 for a victim at or below 25%, 1 above it and for no rank.
    CHECK(Near(Warlock::DeathsEmbraceFactor(1, 2500, 10000), 1.04f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(2, 2500, 10000), 1.08f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(3, 2500, 10000), 1.12f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(3, 1, 10000), 1.12f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(3, 2501, 10000), 1.0f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(3, 10000, 10000), 1.0f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(0, 100, 10000), 1.0f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(3, 100, 0), 1.0f));

    // The heal: the rank's 1, 2, 3 while the warlock himself is at or below 25%, none above it.
    CHECK_EQ(Warlock::DeathsEmbraceHealExtra(1, 2500, 10000), int32(1));
    CHECK_EQ(Warlock::DeathsEmbraceHealExtra(2, 2500, 10000), int32(2));
    CHECK_EQ(Warlock::DeathsEmbraceHealExtra(3, 2500, 10000), int32(3));
    CHECK_EQ(Warlock::DeathsEmbraceHealExtra(3, 2501, 10000), int32(0));
    CHECK_EQ(Warlock::DeathsEmbraceHealExtra(0, 100, 10000), int32(0));
    CHECK_EQ(Warlock::DeathsEmbraceHealExtra(3, 100, 0), int32(0));
    ForgetStored();
}

TEST(WarlockDrainTalents_DrainLifesHealPercentAddsTheTalentsExtraToTheHealsOwn)
{
    // The heal's own 2% alone, and with the extra of rank 1, 2 and 3: 3, 4 and 5%.
    CHECK_EQ(Warlock::DrainLifeHealPercent(2, 0), int32(2));
    CHECK_EQ(Warlock::DrainLifeHealPercent(2, 1), int32(3));
    CHECK_EQ(Warlock::DrainLifeHealPercent(2, 2), int32(4));
    CHECK_EQ(Warlock::DrainLifeHealPercent(2, 3), int32(5));

    // An extra below 0 adds nothing.
    CHECK_EQ(Warlock::DrainLifeHealPercent(2, -1), int32(2));
}

TEST(WarlockDrainTalents_ADeathsEmbraceRowRaisesOnlyTheSpellItIsKeyedOnForAVictimAtOrBelow25)
{
    StoreTalents();
    StoreHeldForDrainTalents();

    BareCreature talented, plain, victim;
    Holders holders;
    holders.Hold(DEATHS_EMBRACE_3, talented, talented);

    // A Shadow Bolt at a victim at 25%: x 1.12; at 26%: unchanged; for a warlock without the talent: unchanged.
    victim.SetHealthOf(2500, 10000);
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, talented, victim), 1.12f));
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, plain, victim), 1.0f));
    victim.SetHealthOf(2600, 10000);
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, talented, victim), 1.0f));

    // A damage over time is read the same, at the amount it is applied with: Corruption at 20%.
    victim.SetHealthOf(2000, 10000);
    CHECK(Near(DoneFor(CORRUPTION, CORRUPTION, talented, victim), 1.12f));

    // Every row of the file raises its own spell, and is read for it alone: the engine runs a damage-done row for the
    // damage spell and again for each dummy aura its caster holds, keyed by that aura's spell, so a row dispatched for
    // another spell's damage (a Fire spell, or a Shadow spell of another row) leaves it as it is.
    for (std::size_t i = 0; i < Warlock::DeathsEmbraceSpellIdCount(); ++i)
    {
        uint32 const id = Warlock::DeathsEmbraceSpellIds()[i];
        CHECK(Near(DoneFor(id, id, talented, victim), 1.12f));
        CHECK(Near(DoneFor(id, FIRE_SPELL, talented, victim), 1.0f));
        CHECK(Near(DoneFor(id, SHADOW_BOLT == id ? CORRUPTION : SHADOW_BOLT, talented, victim), 1.0f));
    }

    // A victim with no maximum health is at no percent.
    BareCreature empty;
    empty.SetHealthOf(0, 0);
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, talented, empty), 1.0f));
    ForgetStored();
}

TEST(WarlockDrainTalents_TheRanksGiveFourEightAndTwelvePercent)
{
    StoreTalents();
    StoreHeldForDrainTalents();

    BareCreature one, two, three, victim;
    Holders holders;
    holders.Hold(DEATHS_EMBRACE_1, one, one);
    holders.Hold(DEATHS_EMBRACE_2, two, two);
    holders.Hold(DEATHS_EMBRACE_3, three, three);
    victim.SetHealthOf(1000, 10000);
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, one, victim), 1.04f));
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, two, victim), 1.08f));
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, three, victim), 1.12f));
    ForgetStored();
}

TEST(WarlockDrainTalents_TheEnginesLowHealthQueryNamesMoltenFurysScriptsAndNoLongerDeathsEmbraces)
{
    // The class-script list of Spells::LowHealthDamageMultiplier holds Molten Fury's three scripts and none of Death's
    // Embrace's (6917, 6926, 6928); SpellScriptHooksTest reads the query itself with the auras. The two legacy cases of
    // UnitCombat::SpellDamageBonusDone, Soul Siphon's (4992, 4993) and Death's Embrace's unreachable one (6916, 6925,
    // 6927), are gone with it.
    std::string const queries = GameFile("spells/auras", "SpellScriptQueries.cpp");
    CHECK(!queries.empty());
    std::size_t const list = queries.find("LOW_HEALTH_SCRIPTS[] = {");
    CHECK(list != std::string::npos);
    std::string const body = list == std::string::npos ? std::string() : queries.substr(list, queries.find('}', list) - list);
    for (char const* script : { "4919", "4920", "12368" })
    {
        CHECK(body.find(script) != std::string::npos);
    }
    for (char const* script : { "6917", "6926", "6928" })
    {
        CHECK(body.find(script) == std::string::npos);
    }

    std::string const bonus = GameFile("entities/unit", "UnitCombatBonus.cpp");
    CHECK(!bonus.empty());
    for (char const* label : { "case 4992", "case 4993", "case 6916", "case 6925", "case 6927", "Soul Siphon" })
    {
        CHECK(bonus.find(label) == std::string::npos);
    }
}
