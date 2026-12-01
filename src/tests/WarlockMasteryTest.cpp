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

/// Tests of the leaves of the warlock's guardian mastery: pets/Infernal.cpp's passive for the Infernal and the Doomguard
/// (96101, the Tamed Pet Passive of creature family 19) and the rule of the AI's one cast of it. The cast itself, the
/// amount it holds and the demons that follow the mastery (Pet::UpdateOwnerScaling) need a world and a player, which no
/// unit test has: scenarios 1340 and 1341 record them. SpellTablesTest holds the table of the demons' five passives.

#include "TestHarness.h"
#include "spells/classes/warlock/pets/Infernal.h"

namespace
{
    uint32 const INFERNAL = 89;
    uint32 const DOOMGUARD = 11859;
    uint32 const TAMED_PET_PASSIVE_OF_FAMILY_19 = 96101;
}

TEST(WarlockMastery_TheInfernalAndTheDoomguardHoldTheDoomguardFamilysPassiveAndNoOtherCreatureDoes)
{
    CHECK_EQ(Warlock::GuardianMasteryPassive(INFERNAL), TAMED_PET_PASSIVE_OF_FAMILY_19);
    CHECK_EQ(Warlock::GuardianMasteryPassive(DOOMGUARD), TAMED_PET_PASSIVE_OF_FAMILY_19);

    // The Felguard (17252), the Imp (416), the Voidwalker (1860), the Succubus (1863), the Felhunter (417), the entries
    // beside the two guardians and no creature are none.
    for (uint32 entry : { 17252u, 416u, 1860u, 1863u, 417u, 88u, 90u, 11858u, 11860u, 0u })
    {
        CHECK_EQ(Warlock::GuardianMasteryPassive(entry), uint32(0));
    }
}

TEST(WarlockMastery_AGuardianCastsItsPassiveOnceWhileAliveForAWarlockPlayer)
{
    // The first update of a live guardian whose owner is a warlock player: the cast.
    CHECK(Warlock::GuardianCastsPassive(false, true, true));

    // Any later update: the flag is set, so no second holder.
    CHECK(!Warlock::GuardianCastsPassive(true, true, true));
    CHECK(!Warlock::GuardianCastsPassive(true, true, false));

    // A dead guardian and a guardian whose owner is no warlock player (another class, a creature, none) cast nothing.
    CHECK(!Warlock::GuardianCastsPassive(false, false, true));
    CHECK(!Warlock::GuardianCastsPassive(false, true, false));
    CHECK(!Warlock::GuardianCastsPassive(false, false, false));
    CHECK(!Warlock::GuardianCastsPassive(true, false, true));
    CHECK(!Warlock::GuardianCastsPassive(true, false, false));
}
