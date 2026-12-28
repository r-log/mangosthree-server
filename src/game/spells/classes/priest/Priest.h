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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PRIEST_PRIEST_H
#define MANGOSSERVER_SPELLS_CLASSES_PRIEST_PRIEST_H

#include "spells/classes/ClassScripts.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <vector>

/**
 * @file Priest.h
 * @brief The priest's spell scripts, registered by spell id in the spell handler registry.
 *
 * Priest.cpp holds RegisterPriestScripts, the list of the folder's mechanic files and the class-wide helpers the
 * mechanic files share (ProcEffectIs, CastProcSpell, CastProcTriggerSpell, HeldRank, HeldAmount). ItemSpells.cpp at the
 * class root holds the rows of the item auras no priest skill line teaches (Priest Tier 6 Trinket 40438, Oracle Healing
 * Bonus 26169, Frozen Shadoweave 39372, Vestments of Faith's Greater Heal 28809, Priest T10 Healer 2P Bonus 70770 and
 * Greater Heal Refund 37594), and BlessedRecovery.cpp the ranks of Blessed Recovery (27811, 27815, 27816), which no
 * skill line, talent or glyph teaches in the 4.3.4 data. Every other .cpp under this
 * folder, in a spec folder below it (discipline/, holy/, shadow/: the talent tree a talent sits in, the skill line a
 * baseline spell is taught by), is a mechanic file: <Mechanic>.cpp, its name unique within the class, defines
 * Priest::Register<Mechanic>, which registers the file's rows (a Row table per legacy site of SpellHandlerRegistry.h
 * through RegisterRows, and RegisterScript or RegisterRanks per script hook of spells/hooks/) and answers the rows
 * and defaults it registered. src/game/CMakeLists.txt lists the folder's mechanic files at configure time, in file-name
 * order (from ClassScriptFiles.inc.in, see ClassScripts.h), and RegisterPriestScripts calls each of them, so a new
 * mechanic file needs no line in any other file. A mechanic file declares its leaves in a header of its own,
 * <Mechanic>.h, and includes this one for the helpers below.
 */

/// Registers every priest row: those of each mechanic file under the folder, in file-name order (Priest::ScriptFiles).
/// Returns the rows and defaults registered; a row whose key was taken does not change the table, so a caller that
/// finds fewer keys than rows has a duplicate.
uint32 RegisterPriestScripts(SpellHandlerRegistry& registry);

namespace Priest
{
    /// The ranks of Twin Disciplines, the highest first: a priest holds one. Its effect 0 holds the percent of his
    /// damage done, its effect 1 that of his healing done.
    uint32 const TWIN_DISCIPLINES[] = { 47588, 47587, 47586 };

    using ClassScripts::Row;
    using ClassScripts::RegisterRows;
    using ClassScripts::ScriptFile;
    using ClassScripts::RegisterFiles;

    /// Every mechanic file under the folder, by file name: each .cpp under spells/classes/priest but Priest.cpp, as
    /// src/game/CMakeLists.txt found them at configure time.
    std::vector<ScriptFile> const& ScriptFiles();

    /// Whether the aura effect a proc runs for is of `auraType`. A proc script runs for every effect of its spell that
    /// passed the proc's class-mask checks; it acts for the effects of the aura type whose proc handler it stands for,
    /// and lets the handler of any other run. Defined in Priest.cpp.
    bool ProcEffectIs(OnProcContext const& ctx, uint32 auraType);

    /// The end of a proc that casts `spellId` at `to`, as UnitAuras::HandleDummyAuraProc ends: FAILED, and an error line,
    /// when the spell store has no `spellId`; otherwise OK when ctx.CastTriggered cast it, FAILED when it refused.
    /// `basePoints`, when given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value. Defined in
    /// Priest.cpp.
    SpellAuraProcResult CastProcSpell(OnProcContext& ctx, Unit& to, uint32 spellId, int32 const* basePoints = NULL);

    /// The end of a proc-trigger aura's proc that casts `spellId`, as UnitAuras::HandleProcTriggerSpellAuraProc ends for a
    /// trigger spell no row of its legacy site of trigger spells names: FAILED when the spell store has no `spellId`
    /// or when it adds extra attacks while the owner has some pending; at `to`, or when `to` is NULL at the owner when
    /// the event is no positive spell and `spellId` is positive, else at the victim, FAILED when there is none; then
    /// OK when ctx.CastTriggered cast it, FAILED when it refused. `basePoints`, when given, holds MAX_EFFECT_INDEX
    /// values; a zero keeps that effect's own value. Defined in Priest.cpp.
    SpellAuraProcResult CastProcTriggerSpell(OnProcContext& ctx, uint32 spellId, Unit* to, int32 const* basePoints = NULL);

    /// Whether `unit` holds an aura of `spellId`. Defined in Priest.cpp.
    bool HoldsAura(Unit const& unit, uint32 spellId);

    /// The first of `ranks` that `unit` holds; 0 when he holds none.
    template <std::size_t N>
    uint32 HeldRank(Unit const& unit, uint32 const (&ranks)[N])
    {
        for (uint32 rank : ranks)
        {
            if (HoldsAura(unit, rank))
            {
                return rank;
            }
        }
        return 0;
    }

    /// The effect `eff` amount of `unit`'s holder of `spellId`; 0 when he holds none (or `spellId` is 0). Defined in
    /// Priest.cpp.
    int32 HeldAmount(Unit const& unit, uint32 spellId, SpellEffectIndex eff);
}

#endif
