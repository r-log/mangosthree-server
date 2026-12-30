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

// The cell's count of active objects, which keeps its grid from unloading: an object that stops being active leaves
// the count, whether it stays in the cell or is taken out of it.

#include "support/TestHarness.h"

#include "maps/grid/Grid.h"
#include "maps/grid/GridReference.h"

template <typename... Ts> struct TypeList;

namespace
{
    struct Thing
    {
        bool active = false;
        GridReference<Thing> ref;
        bool IsActiveObject() const { return active; }
        GridReference<Thing>& GetGridRef() { return ref; }
    };
    struct Player
    {
        GridReference<Player> ref;
        GridReference<Player>& GetGridRef() { return ref; }
    };

    using Cell = Grid<Player, TypeMapContainer<TypeList<Player>>, TypeMapContainer<TypeList<Thing>>>;
}

TEST(GridActiveObjects_AnObjectNoLongerActiveLeavesTheCountWhenTakenOut)
{
    Thing thing;
    Cell cell;
    thing.active = true;
    cell.AddGridObject(&thing);
    CHECK(cell.ActiveObjectsInGrid() == 1);

    thing.active = false;
    cell.RemoveGridObject(&thing);
    CHECK(cell.ActiveObjectsInGrid() == 0);
}

TEST(GridActiveObjects_AnObjectThatStaysCanBeTakenOffTheCount)
{
    Thing thing;
    Cell cell;
    thing.active = true;
    cell.AddGridObject(&thing);

    thing.active = false;
    cell.RemoveActiveObject(&thing);
    CHECK(cell.ActiveObjectsInGrid() == 0);
}
