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

/// Tests of spells/classes/paladin/retribution/SacredShield.cpp: the one row it registers (the check-proc row of the
/// talent 85285), in the game's table and the golden too, and what it answers for a hit of a given damage at a given
/// health: a hit that takes health off the paladin and leaves him below 30 percent of his maximum health goes on to
/// the engine's proc (Continue), every other is refused (Return false), a hit an absorb took whole among them. The
/// absorb the proc casts (96263) holds no row; the once a minute is the world database's proc cooldown, and the
/// absorb in play is scenario 2089's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/retribution/SacredShield.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Sacred Shield and the absorb its proc casts (Spell.dbc).
    uint32 const kSacredShield = 85285;
    uint32 const kAbsorb = 96263;

    // A paladin of `maxHealth` at `health` (BareCreature: the update fields allocated, no map).
    class Wounded : public BareCreature
    {
        public:
            Wounded(uint32 maxHealth, uint32 health)
            {
                Be(50249, 4);
                SetMaxHealth(maxHealth);
                SetHealth(health);
            }
    };

    // The check-proc row's answer for a hit of `damage` taken by `owner`, `absorbed` more taken by his absorbs: 1 when
    // it lets the event go on to the engine's own proc handling (Continue), 0 when it refuses it (Return false), -1 for
    // any other outcome.
    int Answer(SpellHandlerRegistry& registry, Wounded& owner, uint32 damage, uint32 absorbed = 0)
    {
        SpellRowStorage storage;
        HolderStorage holderStorage;
        CheckProcContext ctx(owner, NULL, SpellRow(storage, kSacredShield), AuraHandle(EmptyHolder(holderStorage)),
                             NULL, PROC_FLAG_TAKEN_MELEE_HIT, PROC_EX_NORMAL_HIT, damage, absorbed);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(kSacredShield, ctx);
        if (outcome.IsContinue())
        {
            return 1;
        }
        return outcome.IsReturn() && !outcome.GetValue() ? 0 : -1;
    }
}

TEST(PaladinSacredShield_TheFileHoldsItsOneRowInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterSacredShield(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK(registry.Find<CheckProcHook>(kSacredShield) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(kSacredShield) ==
          registry.Find<CheckProcHook>(kSacredShield));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), kSacredShield)));

    // The absorb holds no row, and the talent holds no row of another hook: the proc is the client's own (it casts the
    // absorb), and the engine handles it.
    CHECK(registry.Find<CheckProcHook>(kAbsorb) == NULL);
    CHECK(registry.Find<OnProcHook>(kSacredShield) == NULL);
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), kAbsorb)));
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kSacredShield)));
}

TEST(PaladinSacredShield_ADropBelowThirtyPercentOfTheMaximumHealthGoesOnAndNothingElseDoes)
{
    CHECK_EQ(Paladin::SACRED_SHIELD_HEALTH_PERCENT, int32(30));
    SpellHandlerRegistry registry;
    Paladin::RegisterSacredShield(registry);

    // A maximum of 100000: the line is 30000. The hit's procs come before its damage, so what counts is the health
    // less the damage of the event.
    {
        // at half health a hit of 2000 leaves 48000: refused (the first hit of scenario 2089)
        Wounded paladin(100000, 50000);
        CHECK_EQ(Answer(registry, paladin, 2000), 0);
    }
    {
        // one point above the line, and on it, are refused; one point under it goes on
        Wounded paladin(100000, 32000);
        CHECK_EQ(Answer(registry, paladin, 1999), 0);       // 30001
        CHECK_EQ(Answer(registry, paladin, 2000), 0);       // 30000: not below it
        CHECK_EQ(Answer(registry, paladin, 2001), 1);       // 29999
    }
    {
        // a hit that leaves him at 24 percent goes on (the second hit of the scenario)
        Wounded paladin(100000, 26000);
        CHECK_EQ(Answer(registry, paladin, 2000), 1);
    }
    {
        // already below the line, one more hit that takes health goes on: the minute between two Sacred Shields is
        // the proc cooldown's (scenario 2089's last hit)
        Wounded paladin(100000, 20000);
        CHECK_EQ(Answer(registry, paladin, 1000), 1);
        CHECK_EQ(Answer(registry, paladin, 1), 1);
    }
    {
        // a hit an absorb took whole reduces nothing: refused, below the line or above it
        Wounded below(100000, 20000);
        CHECK_EQ(Answer(registry, below, 0, 3000), 0);
        CHECK_EQ(Answer(registry, below, 0), 0);
        Wounded above(100000, 50000);
        CHECK_EQ(Answer(registry, above, 0, 3000), 0);
        // the part an absorb took does not count against the line: 50000 less the 2000 that got through is 48000
        CHECK_EQ(Answer(registry, above, 2000, 5000), 0);
        // and a hit that gets some through to a unit below the line goes on, whatever its absorbs took
        CHECK_EQ(Answer(registry, below, 200, 5000), 1);
    }
    {
        // a blow past his health leaves less than nothing, which is below the line
        Wounded paladin(100000, 1000);
        CHECK_EQ(Answer(registry, paladin, 5000), 1);
    }
    {
        // the line follows the maximum health: 30 percent of 3333 is 999 (the engine cuts the share to a whole point)
        Wounded paladin(3333, 1500);
        CHECK_EQ(Answer(registry, paladin, 501), 0);        // 999: not below it
        CHECK_EQ(Answer(registry, paladin, 502), 1);        // 998
    }
}
