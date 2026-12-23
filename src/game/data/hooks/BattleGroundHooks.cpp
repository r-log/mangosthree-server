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

#include "data/hooks/BattleGroundHooks.h"

#include <atomic>
#include <cstddef>

namespace
{
    std::atomic<BattleGroundHooks*> s_installed(NULL);

    BattleGroundHooks& BaseHooks()
    {
        static BattleGroundHooks hooks;
        return hooks;
    }
}

BattleGroundHooks::~BattleGroundHooks()
{
}

bool BattleGroundHooks::PlayerKilled(Player& /*victim*/, Player& /*killer*/)
{
    return false;
}

void BattleGroundHooks::CreatureKilled(Creature& /*victim*/, Player& /*responsible*/)
{
}

void BattleGroundHooks::HealingDone(Player& /*healer*/, uint32 /*gain*/)
{
}

BattleGroundHooks& BattleGroundHooks::Installed()
{
    BattleGroundHooks* hooks = s_installed.load(std::memory_order_acquire);
    return hooks ? *hooks : BaseHooks();
}

BattleGroundHooks* BattleGroundHooks::Install(BattleGroundHooks* hooks)
{
    return s_installed.exchange(hooks, std::memory_order_acq_rel);
}

bool BattleGroundHooks::IsInstalled()
{
    return s_installed.load(std::memory_order_acquire) != NULL;
}
