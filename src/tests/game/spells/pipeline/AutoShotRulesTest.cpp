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

/// Tests of spells/pipeline/AutoShotRules.cpp: which casts hold Auto Shot and which turn it off, over the attribute
/// words the 4.3.4 client has for hunter spells.

#include "support/TestHarness.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "spells/pipeline/AutoShotRules.h"

namespace
{
    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    // A bare Spell.dbc row with these Attributes and AttributesEx2 words; it is not in the store.
    SpellEntry const& Words(SpellRowStorage& storage, uint32 attributes, uint32 attributesEx2)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->Attributes = attributes;
        row->AttributesExB = attributesEx2;
        return *row;
    }
}

TEST(AutoShotRules_ANegativeCastTimeRowIsNoCastTime)
{
    // rows 18 and 194 of SpellCastTimes hold -1000000; the ids here are used by no other test
    static SpellCastTimesEntry none = { 94118, -1000000, 0, -1000000 };
    static SpellCastTimesEntry minimum = { 94194, -1000000, 0, 1500 };
    sSpellCastTimesStore.SetEntry(94118, &none);
    sSpellCastTimesStore.SetEntry(94194, &minimum);
    SpellRowStorage storage;
    SpellEntry& row = const_cast<SpellEntry&>(Words(storage, 0, 0));
    row.CastingTimeIndex = 94118;
    CHECK_EQ(Spells::ClientCastTime(row), uint32(0));
    row.CastingTimeIndex = 94194;
    CHECK_EQ(Spells::ClientCastTime(row), uint32(1500));
}

TEST(AutoShotRules_OnlyARangedCastNotMarkedToKeepTheTimerHoldsAutoShot)
{
    SpellRowStorage storage;
    // Aimed Shot 19434, cast and instant
    CHECK(Spells::HoldsAutoShot(Words(storage, 0x10012, 0x100000), 2900));
    CHECK(!Spells::HoldsAutoShot(Words(storage, 0x10012, 0x100000), 0));
    // Aimed Shot! 82928, Steady Shot 56641, Arcane Shot 3044, Scatter Shot 19503
    CHECK(!Spells::HoldsAutoShot(Words(storage, 0x10012, 0x20000), 0));
    CHECK(!Spells::HoldsAutoShot(Words(storage, 0x10012, 0x120000), 2000));
    CHECK(!Spells::HoldsAutoShot(Words(storage, 0x10002, 0x20000), 0));
    CHECK(!Spells::HoldsAutoShot(Words(storage, 0x110002, 0x20000), 0));
    // Trap Launcher 77769 is not a ranged spell
    CHECK(!Spells::HoldsAutoShot(Words(storage, 0x2040010, 0x0), 1500));
}

TEST(AutoShotRules_AnUntriggeredCastThatStopsTheAttackTurnsAutoShotOff)
{
    SpellRowStorage storage;
    // Scatter Shot 19503
    CHECK(Spells::TurnsAutoShotOff(Words(storage, 0x110002, 0x20000), false));
    CHECK(!Spells::TurnsAutoShotOff(Words(storage, 0x110002, 0x20000), true));
    // Aimed Shot 19434, Arcane Shot 3044, Steady Shot 56641
    CHECK(!Spells::TurnsAutoShotOff(Words(storage, 0x10012, 0x100000), false));
    CHECK(!Spells::TurnsAutoShotOff(Words(storage, 0x10002, 0x20000), false));
    CHECK(!Spells::TurnsAutoShotOff(Words(storage, 0x10012, 0x120000), false));
}
