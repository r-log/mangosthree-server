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

#ifndef MANGOSSERVER_SPELLS_CLASSES_CLASSSCRIPTS_H
#define MANGOSSERVER_SPELLS_CLASSES_CLASSSCRIPTS_H

#include "data/dbc/DBCEnums.h"
#include "spells/handlers/SpellHandlerRegistry.h"

#include <cstddef>
#include <functional>
#include <initializer_list>
#include <vector>

class SpellCooldownMgr;
class Unit;

/**
 * @file ClassScripts.h
 * @brief What every class's scripts share: the row tables of the legacy sites, the list of a class's mechanic files,
 * the held rank of a talent, the gate of a talent that works once in a while and the hit that crosses a health line.
 *
 * A class folder spells/classes/<class>/ holds <Class>.cpp and <Class>.h, and one mechanic file per talent or baseline
 * spell in the spec folder the client data names. Each mechanic file <Mechanic>.cpp defines
 * <Class>::Register<Mechanic>; src/game/CMakeLists.txt finds the files at configure time and writes
 * generated/<Class>ScriptFiles.inc, one CLASS_SCRIPT_FILE(<Mechanic>) line per file in file-name order, from
 * ClassScriptFiles.inc.in; <Class>.cpp expands it into <Class>::ScriptFiles(). The class header brings the names below
 * into its namespace (`using ClassScripts::Row;` ...), so a mechanic file writes <Class>::Row and <Class>::RegisterRows.
 */
namespace ClassScripts
{
    /// A row of a legacy site's table: a spell id and its body.
    template <class Site>
    struct Row
    {
        uint32 spellId;
        typename SpellHandler<Site>::Function function;
    };

    /// Registers every row of one site's table on `registry`; answers the number of rows.
    template <class Site, std::size_t N>
    uint32 RegisterRows(SpellHandlerRegistry& registry, Row<Site> const (&rows)[N])
    {
        for (Row<Site> const& row : rows)
        {
            registry.Register<Site>(row.spellId, row.function);
        }
        return uint32(N);
    }

    /// A mechanic file of a class folder and the function that registers its rows.
    struct ScriptFile
    {
        char const* name;                                       ///< the file's name without ".cpp"
        uint32 (*registerRows)(SpellHandlerRegistry& registry); ///< <Class>::Register<name>: its rows and defaults
    };

    /// Runs the registration of each of `files` on `registry`, in their order; answers the sum of what they answer.
    uint32 RegisterFiles(SpellHandlerRegistry& registry, std::vector<ScriptFile> const& files);

    /// The first of `ranks` (the highest first) that `unit` holds; 0 when he holds none.
    uint32 HeldRank(Unit const& unit, std::initializer_list<uint32> ranks);
    /// The amount of effect `eff` of the first held rank; 0 when he holds none.
    int32 HeldRankAmount(Unit const& unit, std::initializer_list<uint32> ranks, SpellEffectIndex eff);

    /// Whether `gapMs` have passed since `word` was last set by this function (0: never). Then `word` takes `now`. A
    /// word lives as long as its holder, so a talent's gate is open again after a login or a respec.
    bool OpensGate(int32& word, uint32 now, uint32 gapMs);

    /// Whether a hit that leaves `damage` for a unit's health takes it from `percent` of `maxHealth` or more to below
    /// that, and leaves the unit alive.
    bool FallsBelow(uint32 health, uint32 maxHealth, uint32 damage, uint32 percent);
    /// A talent's, set bonus's or trinket's "once every `seconds`", held in the cooldown store of `spell`, the spell it
    /// starts, which is saved: unlike a script word it holds over a login, a respec and a change of gear. While `spell`
    /// is on no cooldown in `store` at `nowMs` (WorldClock::NowUnixMs()), `start` runs and then the cooldown is written
    /// (a triggered cast is refused under its own cooldown, so not before). Answers whether `start` ran.
    bool StartsOnceEvery(SpellCooldownMgr& store, uint32 spell, int64 nowMs, uint32 seconds,
                         std::function<void()> const& start);
}

#endif
