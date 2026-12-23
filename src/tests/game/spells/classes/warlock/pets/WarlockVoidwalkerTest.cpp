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

/// Tests of the leaves of the warlock's voidwalker (pets/Voidwalker.cpp).

#include "support/TestHarness.h"
#include "spells/classes/warlock/pets/Voidwalker.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

using namespace WarlockTests;

TEST(WarlockHavocWards_ConsumeShadowsCastsItsStealthDetectionAtTheFirstTickOnly)
{
    CHECK(Warlock::ConsumeShadowsTakes(0));
    CHECK(Warlock::ConsumeShadowsTakes(1));
    CHECK(!Warlock::ConsumeShadowsTakes(2));
    CHECK(!Warlock::ConsumeShadowsTakes(3));
}

TEST(WarlockHavocWards_TheVoidwalkerAndDecimationAndCheatDeathRowsRefuseWhatTheirHoldersCannotAnswer)
{
    BareCreature owner;
    BareCreature victim;

    // Consume Shadows: a holder with no heal effect is refused at every tick.
    CHECK_EQ(CheckProcWithVictim(CONSUME_SHADOWS, owner, &victim, 0, 0), 0);

    // Decimation: no victim, or a holder with no second effect (no percent), is refused, however low the victim is.
    victim.SetMaxHealth(10000);
    victim.SetHealth(2000);
    for (uint32 spellId : { DECIMATION_RANK_1, DECIMATION_RANK_2 })
    {
        CHECK_EQ(CheckProcWithVictim(spellId, owner, NULL, 1000, 0), 0);
        CHECK_EQ(CheckProcWithVictim(spellId, owner, &victim, 1000, 0), 0);
    }

    // Cheat Death reads the holder's own health and the hit: from a fifth to below it goes on to the engine, the rest is
    // refused.
    owner.SetMaxHealth(5000);
    owner.SetHealth(1000);
    CHECK_EQ(CheckProcWithVictim(CHEAT_DEATH, owner, &victim, 100, 0), 1);
    CHECK_EQ(CheckProcWithVictim(CHEAT_DEATH, owner, &victim, 0, 0), 0);
    owner.SetHealth(999);
    CHECK_EQ(CheckProcWithVictim(CHEAT_DEATH, owner, &victim, 100, 0), 0);
    owner.SetHealth(5000);
    CHECK_EQ(CheckProcWithVictim(CHEAT_DEATH, owner, &victim, 100, 0), 0);
    CHECK_EQ(CheckProcWithVictim(CHEAT_DEATH, owner, &victim, 4001, 0), 1);
}
