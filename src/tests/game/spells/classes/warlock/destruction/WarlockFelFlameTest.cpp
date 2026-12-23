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

/// Tests of the leaves of the warlock's fel flame (destruction/FelFlame.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/classes/warlock/destruction/FelFlame.h"
#include "ai/CreatureAI.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

using namespace WarlockTests;

namespace
{
    uint32 const FLAME_ROW = 3000023;
}

TEST(WarlockDots_FelFlameAddsSixSecondsToHisOwnImmolateAndUnstableAfflictionUpToTheirWholeDuration)
{
    CHECK_EQ(Warlock::FelFlameMilliseconds(6), 6000);
    CHECK_EQ(Warlock::FelFlameMilliseconds(0), 0);
    CHECK_EQ(Warlock::FelFlameMilliseconds(-6), 0);

    // His Immolate with 8 s of 15 s left (14 s after), his Unstable Affliction with 10 s left (15 s: the cap, not 16),
    // and another warlock's Immolate on the same target, left as it is.
    static SpellEffectEntry second;
    StoreEffectWithoutKind(second, FLAME_ROW, EFFECT_INDEX_1, 6);
    StoreHeld();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, FLAME_ROW);
    BareCreature warlock;
    warlock.Be(2961, 500001);
    BareCreature other;
    other.Be(2961, 500002);
    BareCreature target;
    target.Be(50249, 500003);
    SpellAuraHolder* immolate = HoldWithDurations(IMMOLATE, target, warlock, 15000, 8000);
    SpellAuraHolder* affliction = HoldWithDurations(UNSTABLE_AFFLICTION, target, warlock, 15000, 10000);
    SpellAuraHolder* theirs = HoldWithDurations(IMMOLATE, target, other, 15000, 8000);

    AfterHitContext ctx(warlock, target, row, 1234, false, 0, 0, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(FEL_FLAME, ctx).IsContinue());
    CHECK_EQ(immolate->GetAuraDuration(), int32(14000));
    CHECK_EQ(affliction->GetAuraDuration(), int32(15000));
    CHECK_EQ(theirs->GetAuraDuration(), int32(8000));
    CHECK_EQ(immolate->GetAuraMaxDuration(), int32(15000));
    CHECK_EQ(affliction->GetAuraMaxDuration(), int32(15000));

    // A heal of that spell lengthens nothing.
    immolate->SetAuraDuration(8000);
    AfterHitContext heal(warlock, target, row, 1234, false, 0, 0, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(FEL_FLAME, heal).IsContinue());
    CHECK_EQ(immolate->GetAuraDuration(), int32(8000));

    // A target with neither of his holders is left as it is.
    BareCreature bare;
    bare.Be(50249, 500004);
    AfterHitContext none(warlock, bare, row, 1234, false, 0, 0, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(FEL_FLAME, none).IsContinue());

    delete immolate;
    delete affliction;
    delete theirs;
    ForgetHeld();
}
