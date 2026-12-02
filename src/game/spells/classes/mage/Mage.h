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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_MAGE_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_MAGE_H

#include "spells/classes/ClassScripts.h"
#include "spells/SpellScriptHooks.h"

#include <cstddef>
#include <vector>

/**
 * @file Mage.h
 * @brief The mage's spell scripts, registered by spell id in the spell handler registry.
 *
 * Mage.cpp holds the class-wide bodies: the rows of the spells that no mage skill line teaches (Polymorph Cast Visual
 * 32826, Blink 38194, the Scarab Brooch's Persistent Shield 26467 and Blessing of Ancient Kings 64411), the mage sites'
 * defaults, and ProcEffectIs, CastProcSpell, EffectTriggerSpell and CastProcTriggerSpell, which the proc scripts of
 * every file share. Every other .cpp under the folder is a mechanic file in a spec folder, arcane/, fire/ or frost/:
 * the talent tree a talent sits in, the skill line a baseline spell is taught by (Talent.dbc and TalentTab.dbc,
 * SkillLineAbility.dbc and SkillLine.dbc). <Mechanic>.cpp, its name unique within the class, holds one mechanic's
 * bodies and the leaves its own header, <Mechanic>.h beside it, declares, and registers its rows through
 * Mage::Register<Mechanic>: a table per legacy site of SpellHandlerRegistry.h, and RegisterRanks per script hook.
 * src/game/CMakeLists.txt lists the mechanic files at configure time, in file-name order (ScriptFiles; the list is
 * generated from ClassScriptFiles.inc.in, see ClassScripts.h), and RegisterMageScripts calls each of them after the
 * class-wide rows, so a new mechanic file needs no line in any other file. One rule says where a leaf is declared: a
 * leaf that the mechanic files of one spec folder call is declared in that folder's header (arcane/ArcaneShared.h,
 * fire/FireShared.h, frost/FrostShared.h), and one that the mechanic files of more than one spec folder call is
 * declared here. Three mechanic files hold a summoned creature's AI besides its scripts: fire/Orb.cpp the orbs a
 * mage's Flame Orb and Frostfire Orb summon, frost/Ring.cpp the ring his Ring of Frost summons, and arcane/Images.cpp
 * the images his Mirror Image summons.
 */

/// Registers every mage row: the class-wide bodies (Mage::RegisterClassWide), then those of each mechanic file, in
/// file-name order (Mage::ScriptFiles).
/// Returns the rows and defaults registered; a row whose key was taken does not change the table, so a caller that
/// finds fewer keys than rows has a duplicate.
uint32 RegisterMageScripts(SpellHandlerRegistry& registry);

namespace Mage
{
    using ClassScripts::Row;
    using ClassScripts::RegisterRows;
    using ClassScripts::ScriptFile;
    using ClassScripts::RegisterFiles;

    /// Registers the class-wide rows and the defaults of the mage trigger-spell, periodic dummy tick and boost sites.
    /// Returns the rows and defaults registered.
    uint32 RegisterClassWide(SpellHandlerRegistry& registry);

    /// Every mechanic file, by file name: each .cpp under spells/classes/mage but Mage.cpp, as src/game/CMakeLists.txt
    /// found them at configure time.
    std::vector<ScriptFile> const& ScriptFiles();

    /// Whether the aura effect a proc runs for is of `auraType`. A proc script runs for every effect of its spell that
    /// passed the proc's class-mask checks; it acts for the effects of the aura type whose proc handler it stands for,
    /// and lets the handler of any other run. Defined in Mage.cpp.
    bool ProcEffectIs(OnProcContext const& ctx, uint32 auraType);

    /// The end of a proc that casts `spellId` at `to`, as Unit::HandleDummyAuraProc ends: FAILED, and an error line,
    /// when the spell store has no `spellId`; otherwise OK when ctx.CastTriggered cast it, FAILED when it refused.
    /// `basePoints`, when given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value. Defined in
    /// Mage.cpp.
    SpellAuraProcResult CastProcSpell(OnProcContext& ctx, Unit& to, uint32 spellId, int32 const* basePoints = NULL);

    /// The trigger spell the client's data names for the effect a proc runs for; 0 when it names none. Defined in
    /// Mage.cpp.
    uint32 EffectTriggerSpell(OnProcContext const& ctx);

    /// The end of a proc-trigger aura's proc that casts `spellId`, as Unit::HandleProcTriggerSpellAuraProc ends for a
    /// trigger spell no row of its legacy site of trigger spells names: FAILED when the spell store has no `spellId`
    /// or when it adds extra attacks while the owner has some pending; at `to`, or when `to` is NULL at the owner when
    /// the event is no positive spell and `spellId` is positive, else at the victim, FAILED when there is none; then
    /// OK when ctx.CastTriggered cast it, FAILED when it refused. `basePoints`, when given, holds MAX_EFFECT_INDEX
    /// values; a zero keeps that effect's own value. Defined in Mage.cpp.
    SpellAuraProcResult CastProcTriggerSpell(OnProcContext& ctx, uint32 spellId, Unit* to, int32 const* basePoints = NULL);
}

#endif
