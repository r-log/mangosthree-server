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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PALADIN_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PALADIN_H

#include "spells/classes/ClassScripts.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <vector>

class Unit;
struct AfterCastContext;
struct LaunchContext;
struct PreHitContext;
struct SpellEntry;

/**
 * @file Paladin.h
 * @brief The paladin's spell scripts, registered by spell id in the spell handler registry.
 *
 * Paladin.cpp holds RegisterPaladinScripts, the list of the folder's mechanic files and the class-wide helpers the
 * mechanic files share. ItemSpells.cpp at the class root holds the rows of the item auras no paladin skill line
 * teaches. Every other .cpp under this
 * folder, in a spec folder below it (holy/, protection/, retribution/: the talent tree a talent sits in, the skill
 * line a baseline spell is taught by), is a mechanic file: <Mechanic>.cpp, its name unique within the class, defines
 * Paladin::Register<Mechanic>, which registers the file's rows (a Row table per legacy site of SpellHandlerRegistry.h
 * through RegisterRows, and RegisterScript or RegisterRanks per script hook of spells/hooks/) and answers the rows
 * and defaults it registered. src/game/CMakeLists.txt lists the folder's mechanic files at configure time, in file-name
 * order (from ClassScriptFiles.inc.in, see ClassScripts.h), and RegisterPaladinScripts calls each of them, so a new
 * mechanic file needs no line in any other file. A mechanic file declares its leaves in a header of its own,
 * <Mechanic>.h, and includes this one for the helpers below.
 */

/// Registers every paladin row: those of each mechanic file under the folder, in file-name order
/// (Paladin::ScriptFiles). Returns the rows and defaults registered; a row whose key was taken does not change the
/// table, so a caller that finds fewer keys than rows has a duplicate.
uint32 RegisterPaladinScripts(SpellHandlerRegistry& registry);

namespace Paladin
{
    using ClassScripts::Row;
    using ClassScripts::RegisterRows;
    using ClassScripts::ScriptFile;
    using ClassScripts::RegisterFiles;

    /// Every mechanic file under the folder, by file name: each .cpp under spells/classes/paladin but Paladin.cpp, as
    /// src/game/CMakeLists.txt found them at configure time.
    std::vector<ScriptFile> const& ScriptFiles();

    /// Whether the aura effect a proc runs for is of `auraType`. A proc script runs for every effect of its spell that
    /// passed the proc's class-mask checks; it acts for the effects of the aura type whose proc handler it stands for,
    /// and lets the handler of any other run.
    bool ProcEffectIs(OnProcContext const& ctx, uint32 auraType);

    /// The end of a proc that casts `spellId` at `to`, as UnitAuras::HandleDummyAuraProc ends: FAILED, and an error
    /// line, when the spell store has no `spellId`; otherwise OK when ctx.CastTriggered cast it, FAILED when it
    /// refused. `basePoints`, when given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    SpellAuraProcResult CastProcSpell(OnProcContext& ctx, Unit& to, uint32 spellId, int32 const* basePoints = NULL);

    /// The end of a proc-trigger aura's proc that casts `spellId`, as UnitAuras::HandleProcTriggerSpellAuraProc ends
    /// for a trigger spell no row of its legacy site of trigger spells names: FAILED when the spell store has no
    /// `spellId` or when it adds extra attacks while the owner has some pending; at `to`, or when `to` is NULL at the
    /// owner when the event is no positive spell and `spellId` is positive, else at the victim, FAILED when there is
    /// none; then OK when ctx.CastTriggered cast it, FAILED when it refused.
    SpellAuraProcResult CastProcTriggerSpell(OnProcContext& ctx, uint32 spellId, Unit* to);

    /// Whether an event is an attack a seal strikes with: a white swing (no spell, PROC_FLAG_SUCCESSFUL_MELEE_HIT) or a
    /// hit of Crusader Strike (35395), Templar's Verdict (85256), Hammer of Wrath (24275), Exorcism (879), Judgement
    /// of Truth (31804), Judgement (54158), Judgement of Righteousness (20187), Hammer of the Righteous (53595) or
    /// Shield of the Righteous (53600). Avenger's Shield is no trigger: it is thrown. An area attack (Holy Wrath,
    /// Consecration's tick) and every other spell is none. The seals of Truth, Righteousness and Justice read it at
    /// their on-proc rows; `procSpell` is the spell of the event, NULL for a swing, and `procFlag` its PROC_FLAG_*
    /// mask.
    bool IsSealTriggerAttack(SpellEntry const* procSpell, uint32 procFlag);

    /// Forbearance: the aura Divine Shield, Hand of Protection and Lay on Hands leave on their target for 60 s.
    inline constexpr uint32 FORBEARANCE = 25771;

    /// The aura beside Forbearance that those three spells name in the client data as the one that refuses them
    /// (the spell's ExcludeCasterAuraSpell or ExcludeTargetAuraSpell). The client data holds no record of it: the
    /// server's spell_template does (Rel22_16_045_Paladin_Class_Rows).
    inline constexpr uint32 FORBEARANCE_MARKER = 61988;

    /// What PlaceForbearance casts at the unit, in the order it casts them.
    inline constexpr uint32 FORBEARANCE_CASTS[] = { FORBEARANCE, FORBEARANCE_MARKER };

    /// The pre-hit body of Divine Shield, Hand of Protection and Lay on Hands: the caster casts Forbearance and then
    /// its companion aura at the unit the spell hits, as the cast's precast spells are cast
    /// (PreHitContext::CastTriggered).
    /// The three spells' rows each call it.
    void PlaceForbearance(PreHitContext& ctx);

    /// The cast-end bodies of Judgement's talents, each in its mechanic file and called by the one cast-end row on
    /// Judgement (20271, retribution/Judgement.cpp), in this order. A body reads its talent on the caster and does
    /// nothing for a caster that holds none.
    /// Judgements of the Bold (89901): the caster casts 89906, the mana he regains over 10 s.
    void JudgementsOfTheBoldAfter(AfterCastContext& ctx);
    /// Communion (31876): the caster casts Replenishment (57669), which fills his party or raid.
    void CommunionAfter(AfterCastContext& ctx);
    /// Long Arm of the Law (87168, 87172): at the talent's chance, for a target 15 yards or more from the caster, the
    /// caster casts 87173, the speed it gives.
    void LongArmOfTheLawAfter(AfterCastContext& ctx);

    /// Whether `unit` is one of the units an area spell of `caster` divides its damage among: it is alive, it is not a
    /// critter, and the caster sees it (he is always his own), unless the spell ignores line of sight (its attribute,
    /// or a disables row for it). The rule of Holy Wrath's count, with the critters left out; Ancient Fury
    /// (retribution/AncientKings.cpp) keeps exactly these units and divides by their number.
    bool CountsInSplit(Unit const& caster, Unit const& unit, SpellEntry const& spell);

    /// Divine Purpose, the Retribution talent: rank 2 (86172, 15 percent) and rank 1 (85117, 7 percent), the higher
    /// first. Each holds its chance as the amount of its one dummy effect and no proc data of its own.
    inline constexpr uint32 DIVINE_PURPOSE_RANKS[] = { 86172, 85117 };

    /// The aura a landed roll gives the caster: his next Holy Power spender costs no Holy Power and casts as if 3 were
    /// spent (8 s, a cost modifier of -100 percent on the spenders, and the engine's own read of it when the cost is
    /// taken: Spell::TakePower).
    inline constexpr uint32 DIVINE_PURPOSE_AURA = 90174;

    /// The rank of Divine Purpose the caster holds: 86172 when he holds rank 2, else 85117, else 0.
    uint32 DivinePurposeRank(Unit const& caster);

    /// Whether Divine Purpose's roll is made for a cast that hit `enemiesHit` enemies: always when `needsEnemy` is
    /// false (Inquisition, which has no target), and else only when the cast hit at least one.
    bool DivinePurposeRolls(uint32 enemiesHit, bool needsEnemy);

    /// The roll the seven attacks the talent's text names make at their cast's end (Judgement, Exorcism, Templar's
    /// Verdict, Divine Storm, Inquisition, Holy Wrath and Hammer of Wrath): once for the cast, at the chance of the
    /// rank the caster holds, he casts the aura DIVINE_PURPOSE_AURA at himself. No roll for a caster with neither rank,
    /// and none (no draw taken) when DivinePurposeRolls answers false.
    void RollDivinePurpose(AfterCastContext& ctx, bool needsEnemy);

    /// The spend a Holy Power spender's cast makes as it goes off (the launch row of Templar's Verdict, Inquisition and
    /// Word of Glory): the caster loses the aura DIVINE_PURPOSE_AURA. The cost is taken before the launch, so the cast
    /// went free and counts 3 Holy Power; a Divine Purpose the same cast rolls at its end comes after the spend and
    /// stands.
    void SpendDivinePurpose(LaunchContext& ctx);

    /// Seals of Command (the talent, 85126) and the strike it adds to a seal's: the weapon-percent hit of 7% (20424).
    inline constexpr uint32 SEALS_OF_COMMAND = 85126;
    inline constexpr uint32 SEALS_OF_COMMAND_STRIKE = 20424;

    /// The extra strike of Seals of Command, called once by the on-proc row of each single-victim seal strike (Truth
    /// and Justice, and Righteousness for a hit of Divine Storm; Righteousness' area strike casts it in an after-hit
    /// row on each enemy it hits) as it strikes, whatever the attack it strikes for, a judgement included: with the
    /// talent on the seal's holder and a live victim, the holder casts the strike (20424) at the victim, triggered by
    /// the seal's aura, so that its hit starts no procs. Answers whether the strike was cast; false, and nothing cast,
    /// with no talent, no victim, a dead one, or a cast the proc refuses.
    bool StrikeSealsOfCommand(OnProcContext& ctx);
}

#endif
