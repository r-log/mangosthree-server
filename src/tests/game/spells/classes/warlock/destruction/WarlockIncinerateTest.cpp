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

/// Tests of the leaves of the warlock's incinerate (destruction/Incinerate.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/classes/warlock/destruction/Incinerate.h"
#include "ai/CreatureAI.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

using namespace WarlockTests;

TEST(WarlockDots_IncinerateAddsASixthOfItsValueOnAnImmolatedTarget)
{
    // 1000 and a sixth: 1166 (the fraction cut off); 600: 700; 5: 5 (a sixth of 5 is 0); nothing for a target without
    // Immolate, and a value of 0 or less stays.
    CHECK_EQ(Warlock::IncinerateValue(1000, true), 1166);
    CHECK_EQ(Warlock::IncinerateValue(600, true), 700);
    CHECK_EQ(Warlock::IncinerateValue(5, true), 5);
    CHECK_EQ(Warlock::IncinerateValue(1000, false), 1000);
    CHECK_EQ(Warlock::IncinerateValue(0, true), 0);
    CHECK_EQ(Warlock::IncinerateValue(-60, true), -60);

    // The row on a bare target that holds Immolate of any warlock's: the first effect's value grows by its sixth; the
    // second effect's, a target with none and a hit with no target are left.
    StoreHeld();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, INCINERATE);
    BareCreature warlock;
    warlock.Be(2961, 500011);
    BareCreature other;
    other.Be(2961, 500012);
    BareCreature clean;
    clean.Be(50249, 500013);
    BareCreature burning;
    burning.Be(50249, 500014);
    SpellAuraHolder* immolate = HoldWithDurations(IMMOLATE, burning, other, 15000, 9000);

    int32 value = 600;
    EffectValueContext hit(warlock, &burning, row, EFFECT_INDEX_0, value);
    CHECK(SpellHandlerRegistry::Game().Dispatch<EffectValueHook>(INCINERATE, hit).IsContinue());
    CHECK_EQ(value, 700);

    value = 600;
    EffectValueContext second(warlock, &burning, row, EFFECT_INDEX_1, value);
    CHECK(SpellHandlerRegistry::Game().Dispatch<EffectValueHook>(INCINERATE, second).IsContinue());
    CHECK_EQ(value, 600);

    value = 600;
    EffectValueContext cleanHit(warlock, &clean, row, EFFECT_INDEX_0, value);
    CHECK(SpellHandlerRegistry::Game().Dispatch<EffectValueHook>(INCINERATE, cleanHit).IsContinue());
    CHECK_EQ(value, 600);

    value = 600;
    EffectValueContext noTarget(warlock, NULL, row, EFFECT_INDEX_0, value);
    CHECK(SpellHandlerRegistry::Game().Dispatch<EffectValueHook>(INCINERATE, noTarget).IsContinue());
    CHECK_EQ(value, 600);

    delete immolate;
    ForgetHeld();
}
