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

#ifndef MANGOS_H_CHARACTERTRANSACTION
#define MANGOS_H_CHARACTERTRANSACTION

/// Opens and commits a transaction on the character database around writes that the game issues
/// one repository call at a time, so they still reach the database as one queued item.
namespace CharacterTransaction
{
    /// Opens a transaction on the character database.
    void Begin();

    /// Commits the transaction Begin opened.
    void Commit();

    /// Drops the transaction Begin opened, and every write queued into it.
    void Rollback();

    /// While one lives, Commit drops the transaction instead of sending it, on this thread. For the
    /// harness alone, whose players have no rows to write.
    class Discarding
    {
        public:
            Discarding();
            ~Discarding();

            Discarding(Discarding const&) = delete;
            Discarding& operator=(Discarding const&) = delete;

        private:
            bool m_before;      ///< what it was, put back at the end
    };
}

#endif
