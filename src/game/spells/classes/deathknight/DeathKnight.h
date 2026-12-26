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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHKNIGHT_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHKNIGHT_H

#include "data/dbc/DBCEnums.h"
#include "spells/classes/ClassScripts.h"

#include <cstddef>
#include <ctime>
#include <functional>
#include <initializer_list>
#include <vector>

struct SpellEntry;
class SpellCooldownMgr;
class Unit;

/**
 * @file DeathKnight.h
 * @brief The death knight's spell scripts, registered by spell id in the spell handler registry.
 *
 * DeathKnight.cpp holds RegisterDeathKnightScripts and the list of the folder's mechanic files. Every other .cpp under
 * this folder, in a spec folder below it (blood/, frost/, unholy/: the talent tree a talent sits in, the skill line a
 * baseline spell is taught by), is a mechanic file: <Mechanic>.cpp, its name unique within the class, defines
 * DeathKnight::Register<Mechanic>, which registers the file's rows (a Row table per legacy site of
 * SpellHandlerRegistry.h through RegisterRows, and RegisterScript or RegisterRanks per script hook
 * of spells/hooks/) and answers the rows and defaults it registered. src/game/CMakeLists.txt lists the folder's
 * mechanic files at configure time, in file-name order (from ClassScriptFiles.inc.in, see ClassScripts.h; the folder is
 * deathknight and the class DeathKnight), and RegisterDeathKnightScripts calls each of them, so a new mechanic file
 * needs no line in any other file. A mechanic file declares its leaves in a header of its own, <Mechanic>.h, and
 * includes this one for the helpers below.
 */

/// Registers every death knight row: those of each mechanic file under the folder, in file-name order
/// (DeathKnight::ScriptFiles).
/// Returns the rows and defaults registered; a row whose key was taken does not change the table, so a caller that
/// finds fewer keys than rows has a duplicate.
uint32 RegisterDeathKnightScripts(SpellHandlerRegistry& registry);

namespace DeathKnight
{
    using ClassScripts::Row;
    using ClassScripts::RegisterRows;
    using ClassScripts::ScriptFile;
    using ClassScripts::RegisterFiles;

    /// Every mechanic file under the folder, by file name: each .cpp under spells/classes/deathknight but
    /// DeathKnight.cpp, as src/game/CMakeLists.txt found them at configure time.
    std::vector<ScriptFile> const& ScriptFiles();

    /// Whether `spell` is a strike of the off hand (it asks for an off-hand weapon, AttributesEx3 0x01000000).
    bool IsOffHandStrike(SpellEntry const& spell);
    /// The first of `ranks` (the highest first) that `unit` holds; 0 when he holds none.
    uint32 HeldRank(Unit const& unit, std::initializer_list<uint32> ranks);
    /// The amount of effect `eff` of the first held rank; 0 when he holds none.
    int32 HeldRankAmount(Unit const& unit, std::initializer_list<uint32> ranks, SpellEffectIndex eff);

    /// Whether the event is a melee attack of the aura's holder that landed: a white swing or a melee strike that hit,
    /// a fully absorbed one too. Not a cast's end, an avoided attack, a spell of another kind or a taunt.
    bool LandedMeleeAttack(uint32 procFlag, uint32 procEx, bool isSpell, uint32 damage, uint32 absorbed);
    /// Whether a hit that leaves `damage` for his health takes it from `percent` of `maxHealth` or more to below that,
    /// and leaves him alive.
    bool FallsBelow(uint32 health, uint32 maxHealth, uint32 damage, uint32 percent);
    /// Whether `gapMs` have passed since `word` was last set by this function (0: never). Then `word` takes `now`. A
    /// word lives as long as its holder, so a talent's gate is open again after a login or a respec.
    bool OpensGate(int32& word, uint32 now, uint32 gapMs);
    /// A talent's or set bonus's "once every `seconds`", held in the cooldown store of `spell`, the spell it starts,
    /// which is saved: unlike a script word it holds over a login, a respec and a change of armour. While `spell` is
    /// on no cooldown in `store` at `now`, `start` runs and then the cooldown is written (a triggered cast is refused
    /// under its own cooldown, so not before). Answers whether `start` ran.
    bool StartsOnceEvery(SpellCooldownMgr& store, uint32 spell, time_t now, uint32 seconds,
                         std::function<void()> const& start);
}

#endif
