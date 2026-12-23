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

#ifndef MANGOSSERVER_SPELLS_HOOKS_REGISTER_H
#define MANGOSSERVER_SPELLS_HOOKS_REGISTER_H

#include "HookKeys.h"
#include "spells/handlers/SpellHandlerRegistry.h"

#include <cstddef>

/**
 * @file Register.h
 * @brief RegisterScript and RegisterRanks: a script hook row in the registry.
 *
 * The caller names the hook and so includes its header; this one needs only the key.
 */

/// Registers `f` for `spellId` on `Hook`; false, and nothing changes, when the key is taken or `f` is NULL. A legacy
/// site of SpellHandlerRegistry.h does not compile here: its rows are lines of its table.
template <class Hook>
bool RegisterScript(SpellHandlerRegistry& r, uint32 spellId, typename SpellHandler<Hook>::Function f)
{
    static_assert(Hook::Key >= SPELL_SCRIPT_HOOK_CHECK_CAST,
                  "RegisterScript takes a script hook; a legacy site's rows are lines of its table");
    return r.Register<Hook>(spellId, f);
}

/// Registers `f` under every id of `ids` on `Hook`; returns N, so the boot assert sees a key taken twice. A legacy site
/// of SpellHandlerRegistry.h does not compile here: its rows are lines of its table.
template <class Hook, size_t N>
uint32 RegisterRanks(SpellHandlerRegistry& r, uint32 const (&ids)[N], typename SpellHandler<Hook>::Function f)
{
    static_assert(Hook::Key >= SPELL_SCRIPT_HOOK_CHECK_CAST,
                  "RegisterRanks takes a script hook; a legacy site's rows are lines of its table");
    for (size_t i = 0; i < N; ++i)
    {
        RegisterScript<Hook>(r, ids[i], f);
    }
    return uint32(N);
}

#endif
