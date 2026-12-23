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

#ifndef MANGOS_H_CURRENCYPACKETS
#define MANGOS_H_CURRENCYPACKETS

#include "entities/player/inventory/CurrencyMgr.h"

class WorldPacket;

/// Initializes `packet` as the client's notice of a currency's new count: three bits (the week
/// count sent, the season count sent, no message), then the season count if sent, the total, the
/// id and the week count if sent.
void BuildSetCurrencyPacket(WorldPacket& packet, CurrencySetFact const& fact);

/// Initializes `packet` as the client's week limit of a currency: the limit, then the id.
void BuildSetCurrencyWeekLimitPacket(WorldPacket& packet, CurrencyWeekCapFact const& fact);

/// Initializes `packet` as the client's notice that every week count is reset: no payload.
void BuildWeeklyResetCurrenciesPacket(WorldPacket& packet, CurrencyWeekResetFact const& fact);

/// Initializes `packet` as the client's list of every currency: the count in 23 bits, each
/// currency's bits (the week count sent, the four flag bits, the week cap sent, the season count
/// sent), then each currency's total, week cap if sent, season count if sent, id and week count if
/// sent.
void BuildSendCurrenciesPacket(WorldPacket& packet, CurrencyListFact const& fact);

#endif
