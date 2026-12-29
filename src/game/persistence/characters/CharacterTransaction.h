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

#include "Platform/Define.h"

#include <functional>
#include <vector>

/// Opens and commits a transaction on the character database around writes that the game issues
/// one repository call at a time, so they still reach the database as one queued item.
namespace CharacterTransaction
{
    /// Opens a transaction on the character database. With one open already it joins that one, so
    /// that a step which saves on its own can be made part of a larger whole.
    /// The two arguments name the caller, for the log of one that is left open.
    void Begin(char const* file = __builtin_FILE(), int line = __builtin_LINE());

    /// Commits the transaction Begin opened. The Commit of a Begin that joined only leaves it.
    void Commit();

    /// Drops the transaction Begin opened, and every write queued into it. Not for one that joined.
    void Rollback();

    /// Names a character whose state the open transaction writes. A transaction that fails at the
    /// database is then told of him by TakeFailed. Nothing without an open transaction.
    void Carries(uint32 characterGuid);

    /// For the end of a thread's turn of the tick, where none may be open: one that is, which
    /// would take in every later write of this thread and never send it, is logged and committed.
    /// Returns whether there was one.
    bool CloseLeaked();

    /// Gives the open transaction something to run if it fails at the database: for what memory
    /// holds outside the characters it names. Nothing without an open transaction.
    void OnFailure(std::function<void()> undo);

    /// The characters of the transactions that failed since the last call.
    std::vector<uint32> TakeFailed();

    /// The undos of the transactions that failed since the last call. The world thread runs them.
    std::vector<std::function<void()>> TakeFailureUndos();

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

    /// While one lives, Commit drops this character's transactions, on this thread: what memory
    /// holds of him is no longer to be written.
    class Dropping
    {
        public:
            explicit Dropping(uint32 characterGuid);
            ~Dropping();

            Dropping(Dropping const&) = delete;
            Dropping& operator=(Dropping const&) = delete;

        private:
            uint32 m_before;    ///< the one dropped before, put back at the end
    };
}

#endif
