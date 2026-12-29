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

/// Tests of the mage's Ritual Of Refreshment, the script of spells/classes/mage/arcane/RitualOfRefreshment.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/RitualOfRefreshment.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/handlers/SpellEffectDummyHandlers.h"
#include "session/WorldSession.h"
#include "entities/player/ClientCallbacks.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/SpellCooldownMgr.h"
#include "entities/unit/UnitCasting.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <vector>

using namespace MageTests;

TEST(MageScripts_RitualOfRefreshmentRankIsTheTableWhoseFoodTheLevelAllows)
{
    // 92827 (the Conjured Mana Cake table, the cake at level 85) from 85, 92824 (the Strudel table, level 80) from 80,
    // 74650 (the Biscuit table) below, down to the ritual's own level, 76.
    CHECK_EQ(Mage::RitualOfRefreshmentRank(85), uint32(92827));
    CHECK_EQ(Mage::RitualOfRefreshmentRank(84), uint32(92824));
    CHECK_EQ(Mage::RitualOfRefreshmentRank(80), uint32(92824));
    CHECK_EQ(Mage::RitualOfRefreshmentRank(79), uint32(74650));
    CHECK_EQ(Mage::RitualOfRefreshmentRank(76), uint32(74650));
}

TEST(MageScripts_RitualOfRefreshmentRunsOnTheDummyEffectHook)
{
    // Ritual of Refreshment holds a dummy-effect row, in the game's table too; its three ranks hold none.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CheckRowsInTheGame<DummyEffectHook>(registry, RITUAL_OF_REFRESHMENT_IDS);
    for (uint32 rank : { 74650u, 92824u, 92827u })
    {
        CHECK(game.Find<DummyEffectHook>(rank) == NULL);
    }

    // The body on a bare caster of level 85, as the effect at himself calls it: it ends the effect, leaves the
    // effect's value and the cast's word as they are, and starts no channel of his. A smoke case: a creature keeps no
    // cooldowns of a player's kind, and the test's store holds no 92827, so the cast of the rank ends at its lookup and
    // builds nothing; this case cannot tell the rank it tried. The leaf's vectors pin the rank, the next test the
    // cooldown taken off, and scenario 1122 the cast itself.
    BareCreature caster;
    caster.SetUInt32Value(UNIT_FIELD_LEVEL, 85);
    CHECK_EQ(caster.getLevel(), uint32(85));
    CHECK(sSpellStore.LookupEntry(92827) == NULL);
    SpellRowStorage row;
    int32 value = 0;
    int32 word = 0;
    DummyEffectContext ctx(caster, &caster, NULL, NULL, SpellRow(row, 43987), EFFECT_INDEX_0, value, ObjectGuid(),
                           &caster, word);
    CHECK(registry.Dispatch<DummyEffectHook>(43987, ctx).IsReturn());
    CHECK_EQ(value, int32(0));
    CHECK_EQ(word, int32(0));
    CHECK(caster.Casting().GetCurrentSpell(CURRENT_CHANNELED_SPELL) == NULL);
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
}

TEST(MageScripts_RitualOfRefreshmentTakesTheCooldownOffTheRankForTheLevelAlone)
{
    // The ritual's cast starts the cooldown of the category it shares with its three ranks (1177, 300 s) before its
    // effect runs, so all three ranks stand on cooldown when the script runs, and Spell::CheckCast refuses a cast of a
    // spell on cooldown, triggered or not. On a player of level 85, 80 and 76 the script takes the cooldown off the
    // rank for his level (92827, 92824, 74650) and leaves the other two on; his client is told nothing. The refusal
    // itself needs a spell row and a live cast, which a test cannot build: the test's store holds no rank, so the cast
    // ends at its lookup and starts no cooldown again. Scenario 1122 pins the cast.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    WorldSession session(1, "ritual", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    SessionPlayer mage(session);
    static std::vector<uint32> s_cleared;
    s_cleared.clear();
    CooldownSinks sinks;
    sinks.cleared = [](CooldownsClearedFact const& fact)
    {
        s_cleared.insert(s_cleared.end(), fact.spellIds.begin(), fact.spellIds.end());
    };
    mage.SetCooldownSinks(sinks);

    uint32 const ranks[] = { 74650, 92824, 92827 };
    for (uint32 rank : ranks)
    {
        CHECK(sSpellStore.LookupEntry(rank) == NULL);
    }
    struct LevelRank
    {
        uint32 level;
        uint32 rank;
    };
    LevelRank const cases[] = { { 85, 92827 }, { 80, 92824 }, { 76, 74650 } };
    int64 const now = WorldClock::NowUnixMs();
    SpellRowStorage row;
    for (LevelRank const& levelRank : cases)
    {
        mage.SetUInt32Value(UNIT_FIELD_LEVEL, levelRank.level);
        for (uint32 rank : ranks)
        {
            mage.Casting().GetSpellCooldownMgr().AddSpellCooldown(rank, 0, now + 300 * 1000);
        }
        int32 value = 0;
        int32 word = 0;
        DummyEffectContext ctx(mage, &mage, NULL, NULL, SpellRow(row, 43987), EFFECT_INDEX_0, value, ObjectGuid(),
                               &mage, word);
        CHECK(registry.Dispatch<DummyEffectHook>(43987, ctx).IsReturn());
        for (uint32 rank : ranks)
        {
            CHECK(mage.Casting().GetSpellCooldownMgr().HasSpellCooldown(rank, now) == (rank != levelRank.rank));
        }
        CHECK_EQ(value, int32(0));
        CHECK_EQ(word, int32(0));
    }
    CHECK(s_cleared.empty());
    CHECK(mage.Casting().GetCurrentSpell(CURRENT_CHANNELED_SPELL) == NULL);
}
