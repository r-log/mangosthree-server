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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_ANTIMAGICSHELL_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_ANTIMAGICSHELL_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file AntiMagicShell.h
 * @brief Anti-Magic Shell (48707): the ids and leaves of AntiMagicShell.cpp.
 *
 * The shell takes its percent (effect 0: 75, raised by Magic Suppression) of each magic blow until it has taken its
 * other percent (effect 1: 50) of the knight's maximum health, then it ends. Effect 0's amount stays that share and
 * effect 1's amount is the pool that is left, as the client is shown them. A knight with Magic Suppression gains runic
 * power for what the shell takes.
 */

namespace DeathKnight
{
    /// Registers the shell's aura-amount, absorb and aura-apply rows on `registry`; answers 3, the rows registered.
    uint32 RegisterAntiMagicShell(SpellHandlerRegistry& registry);

    /// Anti-Magic Shell, and the energize it casts at the knight (effect 0: runic power, in tenths).
    uint32 const ANTI_MAGIC_SHELL = 48707;
    uint32 const ANTI_MAGIC_SHELL_POWER = 49088;

    /// The three ranks of Magic Suppression: the talent that turns what the shell takes into runic power.
    uint32 const MAGIC_SUPPRESSION[] = { 49224, 49610, 49611 };

    /// What the shell takes of a blow: `percent` of `remaining`, at most the pool.
    int32 AntiMagicShellTakes(int32 remaining, int32 pool, int32 percent);
}

#endif
