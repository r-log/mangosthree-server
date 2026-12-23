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

/// Tests of the leaves of the warlock's soul harvest (demonology/SoulHarvest.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/classes/warlock/affliction/DrainSoul.h"
#include "spells/classes/warlock/destruction/Shadowburn.h"
#include "spells/classes/warlock/demonology/SoulHarvest.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <cstdint>

using namespace WarlockTests;

namespace
{
    uint32 const SOUL_HARVEST = 79268;

    uint32 const SOUL_HARVEST_TWIN = 101976;

    uint32 const SOUL_HARVEST_SHARD = 101977;

    uint32 const DRAIN_SOUL_SHARDS = 79264;

    uint32 const GLYPH_OF_DRAIN_SOUL = 58070;

    uint32 const GLYPH_OF_DRAIN_SOUL_MANA = 58068;

    uint32 const SOUL_SHARD_ENERGIZE = 95810;
}

TEST(WarlockShards_TheFilesHoldTheirSixRowsInTheGame)
{
    // Soul Harvest's two ids at the periodic-tick hook, Drain Soul and Shadowburn's marker at the aura-remove hook, Drain
    // Soul's periodic-tick row and Shadowburn's own after-hit row (Glyph of Shadowburn's reset); no default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterSoulHarvest(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterDrainSoul(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterShadowburn(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(0));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { SOUL_HARVEST, SOUL_HARVEST_TWIN })
    {
        CHECK(registry.Find<PeriodicTickHook>(spellId) != NULL);
        CHECK(game.Find<PeriodicTickHook>(spellId) == registry.Find<PeriodicTickHook>(spellId));
    }
    // One body for both ids of the channel.
    CHECK(registry.Find<PeriodicTickHook>(SOUL_HARVEST) == registry.Find<PeriodicTickHook>(SOUL_HARVEST_TWIN));
    for (uint32 spellId : { DRAIN_SOUL, SHADOWBURN_MARKER })
    {
        CHECK(registry.Find<AuraRemoveHook>(spellId) != NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == registry.Find<AuraRemoveHook>(spellId));
    }
    CHECK(registry.Find<PeriodicTickHook>(DRAIN_SOUL) != NULL);
    CHECK(game.Find<PeriodicTickHook>(DRAIN_SOUL) == registry.Find<PeriodicTickHook>(DRAIN_SOUL));

    // The shards' own energizes, the glyph and its mana, and Shadowburn itself hold no row at either hook (Shadowburn's own
    // row is at the after-hit hook).
    for (uint32 spellId : { SOUL_HARVEST_SHARD, DRAIN_SOUL_SHARDS, GLYPH_OF_DRAIN_SOUL, GLYPH_OF_DRAIN_SOUL_MANA,
                            SHADOWBURN, SOUL_SHARD_ENERGIZE })
    {
        CHECK(game.Find<PeriodicTickHook>(spellId) == NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == NULL);
    }
    // Soul Harvest has no remove row.
    CHECK(game.Find<AuraRemoveHook>(SOUL_HARVEST) == NULL);
    CHECK(game.Find<AuraRemoveHook>(SOUL_HARVEST_TWIN) == NULL);
}

TEST(WarlockShards_SoulHarvestGivesAShardOnTheThirdSixthAndNinthTick)
{
    // Ticks 1 to 10: a shard on 3, 6 and 9, none on the rest; the tenth, which a hasted channel makes, gives none.
    bool const wanted[10] = { false, false, true, false, false, true, false, false, true, false };
    for (int32 tick = 1; tick <= 10; ++tick)
    {
        CHECK(Warlock::SoulHarvestGivesShard(tick) == wanted[tick - 1]);
    }

    // Past the ninth no tick gives one, whatever the haste: the cap of three holds.
    for (int32 tick = 11; tick <= 40; ++tick)
    {
        CHECK(!Warlock::SoulHarvestGivesShard(tick));
    }

    // No tick before the first: the holder's word starts at 0 and the tick counts itself first.
    CHECK(!Warlock::SoulHarvestGivesShard(0));
    CHECK(!Warlock::SoulHarvestGivesShard(-3));
    CHECK(!Warlock::SoulHarvestGivesShard(INT32_MIN));
}

TEST(WarlockShards_ASoulHarvestThatTicksAnyNumberOfTimesGivesThreeShardsAtMost)
{
    // The shards of a channel that ticked n times: one for each of its third, sixth and ninth tick that came.
    uint32 const wanted[21] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3 };
    for (int32 ticks = 0; ticks <= 20; ++ticks)
    {
        uint32 shards = 0;
        for (int32 tick = 1; tick <= ticks; ++tick)
        {
            shards += Warlock::SoulHarvestGivesShard(tick) ? 1 : 0;
        }
        CHECK_EQ(shards, wanted[ticks]);
    }
}

TEST(WarlockShards_SoulHarvestsTickRowCountsEffectZeroAndLeavesTheHealthTickAlone)
{
    SpellHandlerRegistry registry;
    Warlock::RegisterSoulHarvest(registry);
    BareCreature warlock;
    BareCreature other;
    HolderStorage storage;
    SpellRowStorage row;
    uint32 amount = 0;

    for (uint32 spellId : { SOUL_HARVEST, SOUL_HARVEST_TWIN })
    {
        // Each tick of effect 0 counts itself in the holder's word and is the script's; the first two give no shard,
        // so nothing is cast. The word is the holder's, so a second holder of the other id starts from 0 again.
        AuraHandle word(EmptyHolder(storage));
        for (int32 tick = 1; tick <= 2; ++tick)
        {
            PeriodicTickContext ctx(warlock, &warlock, SpellRow(row, spellId), EFFECT_INDEX_0, word, amount, true);
            CHECK(registry.Dispatch<PeriodicTickHook>(spellId, ctx).IsReturn());
            CHECK_EQ(word.ScriptWord(EFFECT_INDEX_0), tick);
            CHECK_EQ(word.ScriptWord(EFFECT_INDEX_1), 0);
        }
    }

    // The health tick, effect 1, is the engine's: the row neither counts nor ends it.
    {
        SpellRowStorage healthRow;
        AuraHandle word(EmptyHolder(storage));
        PeriodicTickContext ctx(warlock, &warlock, SpellRow(healthRow, SOUL_HARVEST), EFFECT_INDEX_1, word, amount,
                                false);
        CHECK(registry.Dispatch<PeriodicTickHook>(SOUL_HARVEST, ctx).IsContinue());
        CHECK_EQ(word.ScriptWord(EFFECT_INDEX_0), 0);
        CHECK_EQ(word.ScriptWord(EFFECT_INDEX_1), 0);
    }

    // An aura whose caster is not found counts nothing and gives nothing.
    {
        SpellRowStorage noCasterRow;
        AuraHandle word(EmptyHolder(storage));
        PeriodicTickContext ctx(other, NULL, SpellRow(noCasterRow, SOUL_HARVEST), EFFECT_INDEX_0, word, amount, true);
        CHECK(registry.Dispatch<PeriodicTickHook>(SOUL_HARVEST, ctx).IsContinue());
        CHECK_EQ(word.ScriptWord(EFFECT_INDEX_0), 0);
    }
}
