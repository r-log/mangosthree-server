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

/// Tests of survival/WyvernSting.cpp and of the diminishing returns of the hunter's sleeps.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/survival/WyvernSting.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraRemoveHook.h"

TEST(HunterWyvernSting_BitesByDamageAtItsEndAndWhenCancelled)
{
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_SHIELD_BREAK,
                                 AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_DAMAGE })
    {
        CHECK(Hunter::WyvernStingBites(mode));
    }
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_DEATH,
                                 AURA_REMOVE_BY_DELETE, AURA_REMOVE_BY_TRACKING, AURA_REMOVE_BY_TARGET_LIMIT })
    {
        CHECK(!Hunter::WyvernStingBites(mode));
    }
}

TEST(HunterWyvernSting_TheDispellerSleepsForAShareOfTheTimeLeft)
{
    CHECK_EQ(Hunter::WyvernStingBacklash(4000, 25), 1000);
    CHECK_EQ(Hunter::WyvernStingBacklash(4000, 50), 2000);
    CHECK_EQ(Hunter::WyvernStingBacklash(3999, 25), 999);
    CHECK_EQ(Hunter::WyvernStingBacklash(0, 50), 0);
    CHECK_EQ(Hunter::WyvernStingBacklash(-1, 50), 0);
    CHECK_EQ(Hunter::WyvernStingBacklash(4000, 0), 0);
}

TEST(HunterWyvernSting_TheSleepsShareTheDisorientGroupAndTheDamageHasNone)
{
    CHECK_EQ(int(Spells::DiminishingGroupOf(3355)), int(DIMINISHING_DISORIENT));
    CHECK_EQ(int(Spells::DiminishingGroupOf(19386)), int(DIMINISHING_DISORIENT));
    CHECK_EQ(int(Spells::DiminishingGroupOf(24131)), int(DIMINISHING_NONE));
    CHECK_EQ(int(Spells::DiminishingGroupOf(53517)), int(DIMINISHING_NONE));
    CHECK_EQ(Spells::PvpDurationLimitMs(19386), int32(6000));
    CHECK_EQ(Spells::PvpDurationLimitMs(3355), int32(0));
    CHECK_EQ(Spells::PvpDurationLimitMs(53517), int32(0));
}
