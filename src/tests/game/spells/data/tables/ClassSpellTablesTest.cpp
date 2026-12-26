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

#include "support/TestHarness.h"

#include "Auth/BigNumber.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/ClassSpellTables.h"

#include <algorithm>
#include <cstddef>
#include <vector>

TEST(SpellTables_EachHasteSpellAnswersItsOwnLockoutAndNoOtherSpellAnswersOne)
{
    // The four pairs, as the haste spells' texts name them: Bloodlust's Sated, Heroism's Exhaustion, Time Warp's
    // Temporal Displacement, Ancient Hysteria's Insanity.
    CHECK_EQ(LustLockoutOf(2825), uint32(57724));
    CHECK_EQ(LustLockoutOf(32182), uint32(57723));
    CHECK_EQ(LustLockoutOf(80353), uint32(80354));
    CHECK_EQ(LustLockoutOf(90355), uint32(95809));

    // Frostbolt (116), the lockouts themselves and any other id answer none.
    for (uint32 spellId : { 116u, 57724u, 57723u, 80354u, 95809u, 0u, 12345u })
    {
        CHECK_EQ(LustLockoutOf(spellId), uint32(0));
    }

    // The table's haste spells by ascending id, then 0 past its end.
    CHECK_EQ(LustSpellAt(0), uint32(2825));
    CHECK_EQ(LustSpellAt(1), uint32(32182));
    CHECK_EQ(LustSpellAt(2), uint32(80353));
    CHECK_EQ(LustSpellAt(3), uint32(90355));
    CHECK_EQ(LustSpellAt(4), uint32(0));
    CHECK_EQ(LustSpellAt(1000), uint32(0));
}

TEST(SpellTables_TheLockoutsAreTheLustTablesAnswersAndNoOtherSpell)
{
    // Sated, Exhaustion, Temporal Displacement and Insanity are lockouts.
    for (uint32 spellId : { 57724u, 57723u, 80354u, 95809u })
    {
        CHECK(IsLustLockout(spellId));
    }

    // The haste spells themselves, Frostbolt (116) and any other id are none.
    for (uint32 spellId : { 2825u, 32182u, 80353u, 90355u, 116u, 0u, 12345u })
    {
        CHECK(!IsLustLockout(spellId));
    }
}

TEST(SpellTables_TitanGripHoldsTheAxesMacesSwordsFistsAndDaggersAndNotThePolearmsNorTheStaves)
{
    // Titan's Grip's weapon mask in the client data (46917: 41395) names the item subclasses 0 and 1 (axes), 4 and 5
    // (maces), 7 and 8 (swords), 13 (fist weapons) and 15 (daggers).
    for (uint32 subclass : { 0u, 1u, 4u, 5u, 7u, 8u, 13u, 15u })
    {
        CHECK(Spells::TitanGripHolds(subclass));
    }

    // The two-handed weapons it does not hold: the polearm (6) and the staff (10), and every other subclass, the
    // bows (2), guns (3), the exotics (11, 12), the miscellaneous (14), thrown (16), spears (17), crossbows (18),
    // wands (19), fishing poles (20) and a subclass past the mask's width.
    for (uint32 subclass : { 2u, 3u, 6u, 9u, 10u, 11u, 12u, 14u, 16u, 17u, 18u, 19u, 20u, 31u, 32u, 200u })
    {
        CHECK(!Spells::TitanGripHolds(subclass));
    }

    uint32 held = 0;
    for (uint32 subclass = 0; subclass < 64; ++subclass)
    {
        if (Spells::TitanGripHolds(subclass))
        {
            ++held;
        }
    }
    CHECK_EQ(held, uint32(8));
}

TEST(SpellTables_AnItemSubclassMaskHoldsItsBitsAndNoSubclassPastTheWord)
{
    CHECK(Spells::ItemSubclassInMask(41395, 1));
    CHECK(!Spells::ItemSubclassInMask(41395, 6));
    CHECK(Spells::ItemSubclassInMask(1 << 10, 10));
    CHECK(!Spells::ItemSubclassInMask(1 << 10, 9));
    CHECK(!Spells::ItemSubclassInMask(0, 0));

    // The all-bits mask a spell with no equipped item restriction could hold: every subclass of the word, none past it.
    CHECK(Spells::ItemSubclassInMask(-1, 0));
    CHECK(Spells::ItemSubclassInMask(-1, 31));
    CHECK(!Spells::ItemSubclassInMask(-1, 32));
}

TEST(SpellTables_ZeroDispelTakesNone_NamesCleanseSpiritShamanisticRageCleanseAndRemoveCorruption)
{
    CHECK(Spells::ZeroDispelTakesNone(51886));
    CHECK(Spells::ZeroDispelTakesNone(30823));
    // Cleanse: its Magic effect holds 0 until Sacred Cleansing adds 1, so a paladin without the talent takes none.
    CHECK(Spells::ZeroDispelTakesNone(4987));
    // Remove Corruption: its Magic effect holds 0 until Nature's Cure adds 1.
    CHECK(Spells::ZeroDispelTakesNone(2782));

    // The other zero dispels (the creature and quest spells), the improvements that add to the
    // effect (Sacred Cleansing among them) and ids no table holds keep the 0-means-1 reading.
    for (uint32 spellId : { 36544u, 77130u, 63280u, 53551u, 12345u, 0u })
    {
        CHECK(!Spells::ZeroDispelTakesNone(spellId));
    }
}

TEST(SpellTables_ShredAndMaulCountAsBleedsAndNoOtherSpellDoes)
{
    CHECK_EQ(Spells::AddedMechanicMask(5221), uint32(1) << (MECHANIC_BLEED - 1));
    CHECK_EQ(Spells::AddedMechanicMask(6807), uint32(1) << (MECHANIC_BLEED - 1));
    for (uint32 spellId : { 0u, 116u, 33876u, 33878u, 54811u })
    {
        CHECK_EQ(Spells::AddedMechanicMask(spellId), uint32(0));
    }
}
