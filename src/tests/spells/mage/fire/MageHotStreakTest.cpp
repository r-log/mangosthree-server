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

/// Tests of the mage's Hot Streak, the script of spells/classes/mage/fire/HotStreak.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/fire/HotStreak.h"
#include "spells/mage/MageTestHelpers.h"
#include "spells/handlers/AurasHandlers.h"

#include <cmath>

using namespace MageTests;

TEST(MageScripts_HotStreakRollsOnTheSecondCritInARow)
{
    // crit, crit: the second rolls and the count starts again.
    int32 crits = 0;
    CHECK(!Mage::CountCritInARow(crits, true));
    CHECK_EQ(crits, int32(1));
    CHECK(Mage::CountCritInARow(crits, true));
    CHECK_EQ(crits, int32(0));

    // crit, hit, crit: the hit starts the count again, so the third does not roll.
    CHECK(!Mage::CountCritInARow(crits, true));
    CHECK(!Mage::CountCritInARow(crits, false));
    CHECK_EQ(crits, int32(0));
    CHECK(!Mage::CountCritInARow(crits, true));

    // crit, crit, crit, crit: the second and the fourth roll.
    CHECK(Mage::CountCritInARow(crits, true));
    CHECK(!Mage::CountCritInARow(crits, true));
    CHECK(Mage::CountCritInARow(crits, true));
    CHECK_EQ(crits, int32(0));
}

TEST(MageScripts_HotStreakChanceFallsWithTheSheetCrit)
{
    // 95 less 2.73 per point of sheet spell crit: 25% gives 26.75, 30% gives 13.1, and about 34.8% reaches 0; a sheet
    // crit of 100 or more leaves only Improved Hot Streak's roll, and a sheet crit below 0 counts as 0.
    struct Vector
    {
        float sheetCrit;
        float chance;
    };
    Vector const vectors[] =
    {
        { 0.0f, 95.0f }, { 25.0f, 26.75f }, { 30.0f, 13.1f }, { 34.8f, 0.0f }, { 100.0f, 0.0f }, { -100.0f, 95.0f },
    };
    for (Vector const& v : vectors)
    {
        CHECK(std::fabs(Mage::HotStreakChance(v.sheetCrit) - v.chance) < 0.01f);
    }
    CHECK(Mage::HotStreakChance(34.8f) >= 0.0f);
}

TEST(MageScripts_HotStreakStepRollsTheBaseChanceFirstAndImprovedOnTheSecondCrit)
{
    // A hit that does not crit clears the count and gives nothing, whatever the rolls.
    int32 crits = 0;
    CHECK(!Mage::HotStreakStep(crits, false, true, true));
    CHECK_EQ(crits, int32(0));
    crits = 1;
    CHECK(!Mage::HotStreakStep(crits, false, false, false));
    CHECK_EQ(crits, int32(0));

    // A crit whose base roll passed gives Hot Streak and clears the count, first in a row or second.
    crits = 0;
    CHECK(Mage::HotStreakStep(crits, true, true, false));
    CHECK_EQ(crits, int32(0));
    crits = 1;
    CHECK(Mage::HotStreakStep(crits, true, true, false));
    CHECK_EQ(crits, int32(0));

    // Otherwise the first crit counts, whatever Improved Hot Streak's roll says.
    crits = 0;
    CHECK(!Mage::HotStreakStep(crits, true, false, false));
    CHECK_EQ(crits, int32(1));
    crits = 0;
    CHECK(!Mage::HotStreakStep(crits, true, false, true));
    CHECK_EQ(crits, int32(1));

    // The second crit in a row clears the count whether or not Improved Hot Streak's roll passed, and gives Hot Streak
    // when it did.
    crits = 1;
    CHECK(Mage::HotStreakStep(crits, true, false, true));
    CHECK_EQ(crits, int32(0));
    crits = 1;
    CHECK(!Mage::HotStreakStep(crits, true, false, false));
    CHECK_EQ(crits, int32(0));
}

TEST(MageScripts_PushingTheLimitComesOnlyWhenHotStreakIsUsedUpWithTheTier10Bonus)
{
    // The decision: the buff used up (the default mode, in which casting Pyroblast! removes it) by a caster holding
    // Item - Mage T10 2P Bonus (70752); its running out, a dispel, a cancel, a re-application or a death gives nothing.
    CHECK(Mage::PushingTheLimitOnRemove(AURA_REMOVE_BY_DEFAULT, true));
    CHECK(!Mage::PushingTheLimitOnRemove(AURA_REMOVE_BY_DEFAULT, false));
    AuraRemoveMode const silent[] =
    {
        AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_DEATH,
    };
    for (AuraRemoveMode mode : silent)
    {
        CHECK(!Mage::PushingTheLimitOnRemove(mode, true));
    }

    // The script stands for 48108 at the aura-remove hook, in the game's table too, and ends the removal's boosts (the
    // Pushing the Limit row of the mage boost site is gone). With no caster, a caster without the bonus, or a caster
    // with it and a removal other than the default, it casts nothing.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : HOT_STREAK_BUFF_IDS)
    {
        CHECK(registry.Find<AuraRemoveHook>(spellId) != NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == registry.Find<AuraRemoveHook>(spellId));
        CHECK(game.Find<AuraBoostMageSite>(spellId) == NULL);
    }
    BareCreature target;
    BareCreature caster;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    AuraRemoveContext noCaster(target, NULL, SpellRow(row, 48108), AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
    CHECK(registry.Dispatch<AuraRemoveHook>(48108, noCaster).IsReturn());
    AuraRemoveContext noBonus(target, &caster, SpellRow(row, 48108), AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
    CHECK(registry.Dispatch<AuraRemoveHook>(48108, noBonus).IsReturn());
    HolderStorage bonusStorage;
    caster.HoldAura(70752, EmptyHolder(bonusStorage));
    for (AuraRemoveMode mode : silent)
    {
        AuraRemoveContext ranOut(target, &caster, SpellRow(row, 48108), AuraHandle(holder), mode);
        CHECK(registry.Dispatch<AuraRemoveHook>(48108, ranOut).IsReturn());
    }
}
