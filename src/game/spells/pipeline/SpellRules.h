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

#ifndef MANGOS_H_SPELLRULES
#define MANGOS_H_SPELLRULES

#include "spells/data/SpellMgr.h"

class Player;
class Spell;
class Unit;

/// The spell rules that read a caster, a player or a cast in progress, over the spell tables.

/// A cast's cast time: the record's, with the caster's level, scaling, mods and haste.
uint32 GetSpellCastTime(SpellEntry const* spellInfo, Spell const* spell);

/// A spell's duration after the caster's combo points and mods, and his haste for a spell whose periodic effect it
/// shortens.
int32 CalculateSpellDuration(SpellEntry const* spellInfo, Unit const* caster);

/// True where `drinker` is a player who knows how to brew the flask or elixir `spell` (Mixology): it lasts twice as
/// long for them.
bool DrinksOwnMixture(Unit const& drinker, SpellEntry const& spell);

/// A spell's duration after the caster's combo points and mods, before his haste.
int32 UnhastedSpellDuration(SpellEntry const* spellInfo, Unit const* caster);

/// The same as if the caster had `comboPoints` on his target; -1 for a spell that does not run out.
int32 UnhastedSpellDuration(SpellEntry const* spellInfo, Unit const* caster, uint32 comboPoints);

/// Whether the spell may be cast here: its area group, continent, raid instance, spell-area rows,
/// arena and battleground rules and its own location handler.
SpellCastResult GetSpellAllowedInLocationError(SpellEntry const* spellInfo, uint32 map_id, uint32 zone_id, uint32 area_id, Player const* player,
                                               SpellAreaConditionCheck const& meetsCondition);

/// The spell-area condition check for `player`: whether it meets a condition of the conditions table.
SpellAreaConditionCheck SpellAreaConditionCheckFor(Player const* player);

/// Whether the player meets a spell-area row in the zone and area.
bool IsFitToRequirements(SpellArea const& spellArea, Player const* player, uint32 newZone, uint32 newArea, SpellAreaConditionCheck const& meetsCondition);

/// Casts the row's spell on the player when the row fits and autocasts it, or removes it when it no
/// longer fits and `onlyApply` is false.
void ApplyOrRemoveSpellIfCan(SpellArea const& spellArea, Player* player, uint32 newZone, uint32 newArea, bool onlyApply, SpellAreaConditionCheck const& meetsCondition);

namespace Spells
{
    /// The start recovery category (SpellCategories.dbc) whose global cooldown the caster's haste shortens.
    constexpr uint32 kHastedGlobalCooldownCategory = 133;

    /// Whether the 4.3.4 client counts a spell as a physical attack (SpellIsPhysicalAttack): its damage class
    /// `dmgClass` is melee or ranged, or its `attributes` hold SPELL_ATTR_RANGED or SPELL_ATTR_ABILITY.
    bool IsPhysicalAttack(uint32 dmgClass, uint32 attributes);

    /// Whether the caster's haste shortens a global cooldown of `modified` ms, the spell's start recovery time after
    /// its modifiers: the spell's start recovery category is kHastedGlobalCooldownCategory, it is no physical attack
    /// and `modified` is above 1000.
    bool GlobalCooldownHasted(uint32 startRecoveryCategory, bool physicalAttack, int32 modified);

    /// The global cooldown in ms from `modified`, the spell's start recovery time after its modifiers: when
    /// `hasteApplies`, `modified * castHaste` truncated and held to 1000..1500; otherwise `modified` as it is.
    int32 GlobalCooldown(int32 modified, bool hasteApplies, float castHaste);

    /// Whether a caster's entering combat interrupts his current spell: the spell may not be used in combat
    /// (`nonCombatSpell`) and it still waits for its cast time. A spell that is running its own cast
    /// (`executingNow`: its checks passed, its cast packet is out and its effects are being handled) is not
    /// interrupted by the combat its own effects cause, such as a Charge that begins the attack.
    bool CombatEntryInterrupts(bool nonCombatSpell, bool executingNow);

    /// Whether a cast is refused because its target is too close to shoot at, as the 4.3.4 client refuses its own
    /// player: the spell's range row holds SPELL_RANGE_FLAG_RANGED (`rangeFlags`), the caster is a `player`, the check
    /// is the `strict` one of the cast's start and the target stands `inMeleeReach`. The landing check is not strict: a
    /// target that runs in during the cast is still hit.
    bool ShotTooClose(uint32 rangeFlags, bool player, bool strict, bool inMeleeReach);

    /// The cast time in ms of a SpellCastTimes row at `level` levels above the spell's base level: the row's time with
    /// its per-level part, no less than its minimum and never below 0 (rows 18 and 194 hold -1000000).
    uint32 LevelledCastTime(SpellCastTimesEntry const& row, uint32 level);

    /// Whether a dead unit is no target for `spell`: it aims at a unit, and neither its AttributesEx2 0x1 (the client
    /// offers a dead unit to no other), nor a cast on the dead, nor a raising or skinning effect says it is for one.
    bool IsForTheLiving(SpellEntry const& spell);

    /// Whether `spell` is a harmful one whose first effect takes an enemy, so that its own caster is no target of it.
    bool NeedsAnEnemy(SpellEntry const& spell);

    /// Whether `earlier`, an effect before the weapon damage effect `effect` of the same spell, reckons the hit for both:
    /// the first weapon damage effect takes them all. One without targets never runs, so the next takes its place.
    bool EarlierWeaponEffectReckons(SpellEffectEntry const& earlier, SpellEffectEntry const& effect);

    /// The effects of `spell`, as a mask, whose damage the area cap holds when a player deals it: direct damage (school
    /// or weapon damage) on an area's targets, without a jump chain. 0 for a spell with its own target limit
    /// (MaxAffectedTargets below 255, which the client's data uses for no limit) and for Holy Wrath (2812) and Ancient
    /// Fury (86704), which divide their damage themselves.
    uint32 CappedAreaDamageEffects(SpellEntry const& spell);

    /// The share of its own damage every enemy takes when a capped area holds `enemies`: all of it up to 10, above that
    /// 10 divided by `enemies`, so that the whole stays at 10 enemies' worth.
    float AreaDamageShare(uint32 enemies);

    /// What the clients are told of a cast.
    enum class CastNotice : uint8
    {
        Shown,              ///< SPELL_START and SPELL_GO, as for any cast the client can draw
        Unannounced,        ///< neither
        HiddenGo,           ///< a SPELL_GO the client draws nothing for
        HiddenStartAndGo    ///< a SPELL_START and a SPELL_GO the client draws nothing for
    };

    /// What the clients are told of a cast of `spell` with the effects `effects`. A cast that is not `triggered`, or of
    /// a spell with a visual, a missile speed or a channel, is Shown. Any other triggered cast is HiddenStartAndGo. A
    /// passive spell is cast as triggered when it is learned or worn and is Unannounced, but HiddenGo when all of its
    /// effects are instant work a proc does (energize or script effect).
    CastNotice CastNoticeFor(SpellEntry const& spell, bool triggered, uint32 const (&effects)[MAX_EFFECT_INDEX]);

    /// CastNoticeFor with the effects of `spell`.
    CastNotice CastNoticeOf(SpellEntry const& spell, bool triggered);

    /// How many holders the dispel of a mechanic, effect `effIndex` of `spellId` with the value `value`, takes off.
    /// It is the value, but for the charm effect of Empower Will (16171, effect 1), which holds 0 where its text names
    /// charm beside polymorph and knockout: it takes one.
    int32 DispelMechanicCount(uint32 spellId, uint32 effIndex, int32 value);

    /// Whether Empower Will (16171), whose dispels go to allies, reaches a unit in its area that a charm turned
    /// against its caster: one that is charmed (`charmed`), by a charmer the caster is not friendly to
    /// (`charmerFriendly` false: a charm the caster's own side put on stays), and that without the charm would be
    /// friendly to the caster (`friendlyUncharmed`).
    bool CharmTookAlly(bool charmed, bool charmerFriendly, bool friendlyUncharmed);
}

#endif
