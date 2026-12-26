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

/// Tests of shared/FreeCast.cpp: which event may spend a free cast's charge.

#include "support/TestHarness.h"
#include "data/dbc/DBCStores.h"
#include "spells/classes/shared/FreeCast.h"
#include "spells/handlers/SpellHandlerRegistry.h"

namespace
{
    // The class options row the test gives a spell that has one.
    uint32 const kOptions = 96002;
    SpellClassOptionsEntry s_options;

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    // A bare Spell.dbc row of `spellId` whose class options are the row `optionsId`, whose power row is `powerId` and
    // whose rune cost row is `runeCostId` (0: none); it is not in the store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId, uint32 optionsId = 0, uint32 powerId = 0,
                               uint32 runeCostId = 0)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        row->ClassOptionsID = optionsId;
        row->PowerDisplayID = powerId;
        row->RuneCostID = runeCostId;
        return *row;
    }

    // Puts the class options row into the store once.
    void StoreOptions()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        s_options.SpellClassSet = SPELLFAMILY_DEATHKNIGHT;
        sSpellClassOptionsStore.SetEntry(kOptions, &s_options);
    }
}

TEST(SharedFreeCast_AMeleeEventSpendsAndASpellWithNoClassOptionsDoesNot)
{
    StoreOptions();
    SpellRowStorage storage;
    CHECK(Shared::FreeCastSpendsOn(NULL));
    CHECK(Shared::FreeCastSpendsOn(&SpellRow(storage, 48982, kOptions, 0, 581)));
    // Arcane Torrent, a racial: a cost or none, it has no class options.
    CHECK(!Shared::FreeCastSpendsOn(&SpellRow(storage, 50613, 0, 2194)));

    SpellHandlerRegistry registry;
    CHECK_EQ(Shared::RegisterFreeCast(registry), uint32(0));
}

TEST(SharedFreeCast_ASpellWithNoCostSpendsNoCharge)
{
    StoreOptions();
    SpellRowStorage storage;
    // Death Coil, which has a power row, and its bolts 47632 and 47633, which have Death Coil's class mask and no
    // cost.
    CHECK(Shared::FreeCastSpendsOn(&SpellRow(storage, 47541, kOptions, 2194)));
    CHECK(!Shared::FreeCastSpendsOn(&SpellRow(storage, 47632, kOptions)));
    CHECK(!Shared::FreeCastSpendsOn(&SpellRow(storage, 47633, kOptions)));
    CHECK(!Shared::FreeCastSpendsOn(&SpellRow(storage, 53365)));
    // Howling Blast, Icy Touch, Blood Boil and Rune Tap, which the death knight's other buffs serve, each have a rune
    // cost.
    CHECK(Shared::FreeCastSpendsOn(&SpellRow(storage, 49184, kOptions, 0, 647)));
    CHECK(Shared::FreeCastSpendsOn(&SpellRow(storage, 45477, kOptions, 0, 241)));
    CHECK(Shared::FreeCastSpendsOn(&SpellRow(storage, 48721, kOptions, 0, 523)));
    CHECK(Shared::FreeCastSpendsOn(&SpellRow(storage, 48982, kOptions, 0, 581)));
}
