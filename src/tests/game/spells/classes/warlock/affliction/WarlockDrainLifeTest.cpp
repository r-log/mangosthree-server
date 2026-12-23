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

/// Tests of the leaves of the warlock's drain life (affliction/DrainLife.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/classes/warlock/affliction/DrainLife.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

using namespace WarlockTests;

TEST(WarlockDots_DrainLifeHealsAtEveryTickOfItsDamageEffectThatDealsDamage)
{
    // The first effect, no dummy tick, damage above 0 and a caster found: the heal. Any other effect, a dummy tick, a
    // tick of 0 or no caster: none.
    CHECK(Warlock::DrainLifeHeals(EFFECT_INDEX_0, false, 1, true));
    CHECK(Warlock::DrainLifeHeals(EFFECT_INDEX_0, false, 5000, true));
    CHECK(!Warlock::DrainLifeHeals(EFFECT_INDEX_0, false, 0, true));
    CHECK(!Warlock::DrainLifeHeals(EFFECT_INDEX_0, true, 5000, true));
    CHECK(!Warlock::DrainLifeHeals(EFFECT_INDEX_0, false, 5000, false));
    CHECK(!Warlock::DrainLifeHeals(EFFECT_INDEX_1, false, 5000, true));
    CHECK(!Warlock::DrainLifeHeals(EFFECT_INDEX_2, false, 5000, true));

    // The rows leave the tick to the engine, and with no caster cast nothing (a cast needs a world, which these
    // creatures lack).
    BareCreature target;
    SpellRowStorage storage;
    HolderStorage holderStorage;
    for (uint32 spellId : { DRAIN_LIFE, DRAIN_LIFE_SOULBURN })
    {
        uint32 tick = 4321;
        PeriodicTickContext ctx(target, NULL, SpellRow(storage, spellId), EFFECT_INDEX_0,
                                AuraHandle(EmptyHolder(holderStorage)), tick, false);
        CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(spellId, ctx).IsContinue());
        CHECK_EQ(tick, uint32(4321));
    }
}
