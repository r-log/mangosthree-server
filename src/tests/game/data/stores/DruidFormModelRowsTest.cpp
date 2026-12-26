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

/// The racial models of the druid forms that have them, as world update 22.16.058 leaves `creature_model_race` and
/// `creature_model_info`: one entry per race, and an info row for every model named (the loader skips an entry
/// without one). The rows are typed here, so that the tests run with no database.

#include "support/TestHarness.h"
#include "data/stores/CreatureModelRaceStore.h"
#include "data/dbc/SharedDefines.h"

#include <set>

namespace
{
    /// Cat, Bear, Swift Flight and Flight Form's models (SpellShapeshiftForm.dbc).
    uint32 const FORM_MODELS[] = { 892, 2281, 21243, 20857 };

    struct Row
    {
        uint32 modelId;
        uint32 raceMask;
        uint32 racial;
    };

    /// 562: orc, undead, tauren and blood elf; 690 adds troll; 128 troll; 2097152 worgen.
    Row const ROWS[] =
    {
        { 892, 562, 8571 }, { 2281, 562, 2289 }, { 21243, 562, 21244 }, { 20857, 690, 20872 },
        { 892, 128, 33666 }, { 2281, 128, 33657 }, { 21243, 128, 37730 },
        { 892, 2097152, 33660 }, { 2281, 2097152, 33650 }, { 21243, 2097152, 37729 },
    };

    /// The racial models `creature_model_info` holds: the full database's, and 33657, 33660 and 37730, which the
    /// update adds.
    uint32 const INFO_ROWS[] = { 2289, 8571, 20872, 21244, 33650, 33657, 33660, 33666, 37729, 37730 };

    CreatureModelRaceStore Loaded()
    {
        CreatureModelRaceStore store;
        for (Row const& row : ROWS)
        {
            CreatureModelRace race = CreatureModelRace();
            race.modelid = row.modelId;
            race.racemask = row.raceMask;
            race.modelid_racial = row.racial;
            store.Add(race);
        }
        return store;
    }

    /// The racial model of `model` for `race`; 0 when the race takes the form's own.
    uint32 RacialModel(CreatureModelRaceStore const& store, uint32 model, uint8 race)
    {
        CreatureModelRaceStore::CreatureModelRaceMapBounds bounds = store.ForModel(model);
        for (; bounds.first != bounds.second; ++bounds.first)
        {
            if (bounds.first->second.racemask & (1u << (race - 1)))
            {
                return bounds.first->second.modelid_racial;
            }
        }
        return 0;
    }
}

TEST(DruidFormModelRows_ARaceStandsInOneEntryOfAModel)
{
    CreatureModelRaceStore const store = Loaded();
    for (uint32 model : FORM_MODELS)
    {
        uint32 held = 0;
        CreatureModelRaceStore::CreatureModelRaceMapBounds bounds = store.ForModel(model);
        for (; bounds.first != bounds.second; ++bounds.first)
        {
            CHECK_EQ(held & bounds.first->second.racemask, uint32(0));
            held |= bounds.first->second.racemask;
        }
    }
}

TEST(DruidFormModelRows_EveryRacialModelHasAnInfoRow)
{
    std::set<uint32> const info(std::begin(INFO_ROWS), std::end(INFO_ROWS));
    for (Row const& row : ROWS)
    {
        CHECK_EQ(info.count(row.racial), size_t(1));
    }
}

TEST(DruidFormModelRows_EachDruidRaceTakesItsOwnModels)
{
    CreatureModelRaceStore const store = Loaded();
    uint32 const troll[] = { 33666, 33657, 37730, 20872 };
    uint32 const worgen[] = { 33660, 33650, 37729, 0 };
    uint32 const tauren[] = { 8571, 2289, 21244, 20872 };
    for (size_t i = 0; i < 4; ++i)
    {
        CHECK_EQ(RacialModel(store, FORM_MODELS[i], RACE_TROLL), troll[i]);
        CHECK_EQ(RacialModel(store, FORM_MODELS[i], RACE_WORGEN), worgen[i]);
        CHECK_EQ(RacialModel(store, FORM_MODELS[i], RACE_TAUREN), tauren[i]);
        CHECK_EQ(RacialModel(store, FORM_MODELS[i], RACE_NIGHTELF), uint32(0));
    }
}
