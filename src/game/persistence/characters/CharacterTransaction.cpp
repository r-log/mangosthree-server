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

#include "CharacterTransaction.h"
#include "Database/DatabaseEnv.h"
#include "Utilities/Errors.h"
#include "Log/Log.h"

#include <functional>
#include <vector>

namespace CharacterTransaction
{
    static thread_local bool s_discarding = false;
    static thread_local uint32 s_dropped = 0;       ///< the character whose saves are dropped, 0 none
    static thread_local uint32 s_joined = 0;        ///< the Begins that joined the open transaction
    static thread_local char const* s_file = nullptr;   ///< who opened it, none for a repository's own
    static thread_local int s_line = 0;

    void Begin(char const* file, int line)
    {
        if (CharacterDatabase.HasPendingTransaction())
        {
            ++s_joined;
            return;
        }
        s_file = file;
        s_line = line;
        CharacterDatabase.BeginTransaction();
    }

    void Commit()
    {
        if (s_joined)
        {
            --s_joined;
            return;
        }
        s_file = nullptr;

        if (s_discarding || (s_dropped && CharacterDatabase.PendingTransactionHasOwner(s_dropped)))
        {
            CharacterDatabase.RollbackTransaction();
            return;
        }

        CharacterDatabase.CommitTransaction();
    }

    void Rollback()
    {
        MANGOS_ASSERT(!s_joined);
        s_file = nullptr;
        CharacterDatabase.RollbackTransaction();
    }

    void Carries(uint32 characterGuid)
    {
        CharacterDatabase.AddTransactionOwner(characterGuid);
    }

    std::vector<uint32> TakeFailed()
    {
        return CharacterDatabase.TakeFailedTransactionOwners();
    }

    bool CloseLeaked()
    {
        if (!CharacterDatabase.HasPendingTransaction())
        {
            return false;
        }
        sLog.outError("A character database transaction was left open (opened at %s line %d, %u joined): committed now",
                      s_file ? s_file : "unknown", s_file ? s_line : 0, s_joined);
        s_joined = 0;
        Commit();
        return true;
    }

    void OnFailure(std::function<void()> undo)
    {
        CharacterDatabase.AddTransactionUndo(std::move(undo));
    }

    std::vector<std::function<void()>> TakeFailureUndos()
    {
        return CharacterDatabase.TakeFailedTransactionUndos();
    }

    Dropping::Dropping(uint32 characterGuid) : m_before(s_dropped)
    {
        s_dropped = characterGuid;
    }

    Dropping::~Dropping()
    {
        s_dropped = m_before;
    }

    Discarding::Discarding() : m_before(s_discarding)
    {
        s_discarding = true;
    }

    Discarding::~Discarding()
    {
        s_discarding = m_before;
    }
}
