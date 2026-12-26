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

#ifndef MANGOSSERVER_COMBAT_ENERGY_H
#define MANGOSSERVER_COMBAT_ENERGY_H

#include "Platform/Define.h"

class Player;

/**
 * @file Energy.h
 * @brief Energy: how fast it comes back, and what an avoided ability costs.
 *
 * Energy comes back at 10 a second times melee haste (patch 4.0.1; Player::MeleeHasteSpeed, so attack-speed-only auras
 * do not count). The server pays it at its 2 s tick; an energy ability cast within 500 ms of a tick is paid the time
 * since that tick at the cast (Spell::CheckPower), so that what the client's bar shows can be spent.
 *
 * The client runs that bar itself: it reckons (10 + the flat regeneration modifier) / PLAYER_FIELD_MOD_HASTE_REGEN
 * (Wow.exe 15595, CGUnit_C::GetPowerRegen), and the retail 4.3.4 captures hold 1 / haste speed in that field. The
 * server writes the field and nothing into the flat modifier.
 */

namespace Combat
{
    /// The energy a second of energy regeneration gives without haste, the client's own base.
    float const ENERGY_PER_SECOND = 10.0f;

    /// The whole energy `ms` milliseconds give at `perSecond`; the fraction stays in `carry` for the next payment.
    uint32 EnergyGained(float perSecond, uint32 ms, float& carry);

    /// What an energy ability of `cost` that missed or was dodged or parried still costs: a fifth, the 80% given back
    /// truncated off, as rage (Combat::RageSpentOnAvoidedCost). Only for a spell with
    /// SPELL_ATTR_EX_DISCOUNT_POWER_ON_MISS.
    uint32 EnergySpentOnAvoidedCost(uint32 cost);

    /// Writes `player`'s PLAYER_FIELD_MOD_HASTE_REGEN, 1 / his melee haste speed, when it changed, and pays the energy
    /// of the time since the tick at the old speed first. Nothing for a player with focus: the
    /// server's focus does not follow haste, so his client must not either. It is defined with his regeneration
    /// (PlayerRegen.cpp).
    void WriteHasteRegen(Player& player);
}

#endif
