/**
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2025 MaNGOS <https://www.getmangos.eu>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

#include "support/TestHarness.h"

#include "data/hooks/GameConfig.h"
#include "maps/MoveMap.h"
#include "maps/MoveMapSharedDefines.h"

#include <DetourAlloc.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>

// A navmesh tile that stops short of the size its header names is refused. The buffer
// the loader took for it has to go back with the refusal, or every load of that grid
// takes another one.

namespace
{
    int s_live = 0;

    void* CountedAlloc(size_t size, dtAllocHint)
    {
        ++s_live;
        return std::malloc(size);
    }

    void CountedFree(void* ptr)
    {
        if (ptr)
        {
            --s_live;
            std::free(ptr);
        }
    }

    void Write(std::string const& path, void const* bytes, size_t size)
    {
        if (FILE* file = std::fopen(path.c_str(), "wb"))
        {
            std::fwrite(bytes, 1, size, file);
            std::fclose(file);
        }
    }
}

TEST(MoveMapTruncatedTileFreesItsBuffer)
{
    std::filesystem::path const root = std::filesystem::temp_directory_path() / "mangos_movemap_tile_test";
    std::filesystem::create_directories(root / "mmaps");

    dtNavMeshParams params = {};
    params.tileWidth = 533.33333f;
    params.tileHeight = 533.33333f;
    params.maxTiles = 4;
    params.maxPolys = 1024;
    Write((root / "mmaps" / "0999.mmap").string(), &params, sizeof(params));

    MmapTileHeader header;
    header.size = 4096;
    unsigned char tile[sizeof(MmapTileHeader) + 16] = {};
    std::memcpy(tile, &header, sizeof(header));
    Write((root / "mmaps" / "09993232.mmtile").string(), tile, sizeof(tile));

    // the loader reads DataDir, which only the server's configuration sets: in a test it is empty, so the tile is
    // looked for under the working directory
    std::filesystem::path const back = std::filesystem::current_path();
    std::filesystem::current_path(root);
    s_live = 0;
    dtAllocSetCustom(&CountedAlloc, &CountedFree);
    bool loaded = true;
    {
        MMAP::MMapManager manager;
        loaded = manager.loadMap(999, 32, 32);
    }
    dtAllocSetCustom(nullptr, nullptr);
    std::filesystem::current_path(back);
    std::filesystem::remove_all(root);

    CHECK(sGameConfig.GetDataPath().empty());
    CHECK(!loaded);
    CHECK_EQ(s_live, 0);
}
