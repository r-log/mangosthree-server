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

#include "spells/RuneService.h"

#include "entities/player/Player.h"
#include "entities/player/spells/RuneMgr.h"
#include "Utilities/Util.h"

namespace
{
    /// `unit` as a death knight, const as `unit` is; NULL for any other unit.
    template <class UnitType>
    auto DeathKnightOf(UnitType& unit)
    {
        auto player = unit.ToPlayer();
        return player && player->getClass() == CLASS_DEATH_KNIGHT ? player : nullptr;
    }
}

Player* Runes::KnightOf(Unit& unit)
{
    return DeathKnightOf(unit);
}

uint32 Runes::DeathRunes(Unit const& unit)
{
    Player const* knight = DeathKnightOf(unit);
    uint32 count = 0;
    for (uint8 i = 0; knight && i < MAX_RUNES; ++i)
    {
        count += knight->GetRuneMgr().GetCurrentRune(i) == RUNE_DEATH ? 1u : 0u;
    }
    return count;
}

bool Runes::AllOnCooldown(Unit const& unit)
{
    Player const* knight = DeathKnightOf(unit);
    return knight && !knight->GetRuneMgr().GetRunesState();
}

bool Runes::PlacesOnCooldown(RuneMgr const& runes, RuneType base)
{
    for (uint8 i = 0; i < MAX_RUNES; ++i)
    {
        if (runes.GetBaseRune(i) == base && !runes.GetRuneCooldown(i))
        {
            return false;
        }
    }
    return true;
}

bool Runes::PlacesOnCooldown(Unit const& unit, RuneType base)
{
    Player const* knight = DeathKnightOf(unit);
    return knight && PlacesOnCooldown(knight->GetRuneMgr(), base);
}

uint32 Runes::ConvertSpent(Unit& unit, uint32 baseTypes)
{
    Player* knight = KnightOf(unit);
    if (!knight)
    {
        return 0;
    }

    RuneMgr& runes = knight->GetRuneMgr();
    uint8 const turned = runes.ConvertSlots(runes.SpentSlots(), baseTypes,
        [knight](RuneConvertedFact const& fact) { knight->SendConvertedRune(fact); });

    uint32 count = 0;
    for (uint8 i = 0; i < MAX_RUNES; ++i)
    {
        count += (turned >> i) & 1u;
    }
    return count;
}

bool Runes::ReadyQueuedRune(Unit& unit)
{
    Player* knight = KnightOf(unit);
    if (!knight)
    {
        return false;
    }

    RuneMgr& runes = knight->GetRuneMgr();
    uint8 waiting[MAX_RUNES / 2];
    uint32 count = 0;
    for (uint8 pair = 0; pair < MAX_RUNES / 2; ++pair)
    {
        int32 const slot = runes.QueuedSlot(pair);
        if (slot >= 0)
        {
            waiting[count++] = uint8(slot);
        }
    }
    if (!count)
    {
        return false;
    }

    uint8 const slot = waiting[urand(0, count - 1)];
    runes.SetRuneCooldown(slot, 0);
    knight->AddRunePower(slot);
    return true;
}
