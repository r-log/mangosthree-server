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

#ifndef MANGOSSERVER_SPELLS_PIPELINE_TARGETINGRULES_H
#define MANGOSSERVER_SPELLS_PIPELINE_TARGETINGRULES_H

#include "Platform/Define.h"

class Map;
class Unit;
struct SpellEntry;
struct SpellEffectEntry;

/**
 * @file TargetingRules.h
 * @brief Who may not be aimed at: the units under SPELL_AURA_INTERFERE_TARGETING (Camouflage, Smoke Bomb), and who
 * may not aim out of such a cloud.
 */

namespace Spells
{
    /// Whether one such holder of the target refuses the caster: the caster is hostile to the one who made the aura,
    /// is out of melee reach of the target, and does not stand under that spell of the same aura caster (the same
    /// cloud of smoke).
    bool TargetingInterfered(bool holds, bool hostile, bool inMeleeReach, bool sharesSpell);

    /// Whether a cloud around the caster keeps him from aiming out of it: the one who made it is hostile to him, the
    /// target is out of his melee reach and does not stand in the same cloud.
    bool AimingOutInterfered(bool cloudIsHostile, bool inMeleeReach, bool sharesSpell);

    /// Whether a triggered cast of `spellId` keeps the point it was given, where the engine would move it to its
    /// caster, and its targets are seen from that point: Smoke Bomb's pulse stays where the bomb fell, and Healing
    /// Rain's heal reaches every ally in the rain whether or not the shaman sees him (era wiki, October 2011).
    bool KeepsGivenPoint(uint32 spellId);

    /// Whether an area around the spell's destination (first target 87, second 8) lies around the caster instead: the
    /// cast has no point, or it is a triggered one aimed at a unit, whose point is only that unit's place. A triggered
    /// cast given a bare point (a boulder's or a cannon's impact) keeps it, as does one KeepsGivenPoint names.
    bool AreaFallsOnCaster(bool hasPoint, bool triggered, bool aimedAtUnit, uint32 spellId);

    /// Whether the spell that `effect` triggers is cast at the destination of the triggering cast, not at a unit: the
    /// effect's only target is that destination (87), as in Summon Infernal's Infernal Awakening.
    bool TriggersAtDestination(SpellEffectEntry const& effect);

    /// Whether the units of `effect` are seen from the point the cast was given, not from its caster: a `triggered` cast
    /// whose area lies on a placed point (its first target is the place of the caster's own area, 76, or the given
    /// destination, 87, and its second the units around it). A pulse of Blizzard, Solar Beam or Consecration is one; an
    /// area a player aims and casts himself, or one around a unit (`aimedAtAnother`: the cast aims at a unit other than
    /// its caster, as Atonement's heal does), keeps the sight from its caster. It asks for no particular spell; the cast
    /// still has to carry a destination.
    bool SeesFromPlacedPoint(bool triggered, bool aimedAtAnother, SpellEffectEntry const& effect);

    /// Whether a spell whose first effect takes `implicitTarget` is aimed at a member of its caster's own group, as
    /// the 4.3.4 client asks before it sends the cast (Leap of Faith, Misdirection, Focus Magic).
    bool TargetsOwnGroup(uint32 implicitTarget);

    /// Whether a triggered cast of `made` would take the missile speed of `trigger` for its own, having none: a cast
    /// made as `trigger` hits, or at a point, names no trigger then, its missile having flown.
    bool BorrowsMissileSpeed(SpellEntry const& trigger, SpellEntry const& made);

    /// Whether `effect` of `spell` is a jump the caster starts at the cast: the spell's speed is the jump's own, not a
    /// missile's to wait for (retail 4.3.4 sends the jump with the cast: 19 of 19 Heroic Leaps, 5 of 5 Leaps of Faith
    /// and a ghoul's Leap). Not for a jump whose target another effect shares: that effect still waits for the spell's
    /// travel, and Spell::StartCasterJumps starts the jump of the caster's own.
    bool JumpsAtTheCast(SpellEntry const& spell, SpellEffectEntry const& effect);

    /// The missile speed a cast of `made`, triggered by `trigger` (NULL for none), is timed by: its own, or, having
    /// none, its trigger's. None for the spell a missile launches as it arrives (the trigger's effect
    /// SPELL_EFFECT_TRIGGER_MISSILE names it), the flight being over, unless it jumps at its cast, a jump that waits.
    float FlightSpeed(SpellEntry const& made, SpellEntry const* trigger);

    /// Whether the unit a force cast hits casts `made` at the force cast's original caster instead of at itself: `made`
    /// puts the ride aura (236) on a unit it is given (implicit target 25 or 6), so the unit hit is the rider and the
    /// original caster the vehicle (Wyrmrest Defender, Constrict). Every other spell goes on the unit hit (Grip's
    /// immunity on the hooked player, items, parachutes, teleports).
    bool AimsAtTheForceCaster(SpellEntry const& made);

    /// Whether `made`, forced on a unit, keeps the force cast's original caster; any other is the cast of the unit hit
    /// alone (retail 4.3.4 sends the aura a force cast leaves as cast by its target: 5 of 5 Leaps of Faith; a kept
    /// caster boards the rider's vehicle on itself and judges a friendly area by the boss's side). Our judgement, no
    /// capture: a summon (the original caster's AI hears of it), an area aura on the ground (a boss's Mojo Puddle) and
    /// a spell aimed at the enemies of an area (15, 16), itself or through a spell it goes on to trigger (the debuff that
    /// bursts on the raid), keep it.
    bool KeepsTheForceCaster(SpellEntry const& made);

    /// How many combat resurrections a raid of `raidSize` takes in one attempt at a boss: 1 of 10, 3 of 25, and 0
    /// (no limit) for any other size.
    uint32 BattleResurrectionLimit(uint32 raidSize);

    /// Whether the encounter running on `map` has had its raid's limit of combat resurrections.
    bool BattleResurrectionsSpent(Map& map);

    /// Counts one accepted combat resurrection against the encounter running on `map`, if one is.
    void CountBattleResurrection(Map& map);

    /// Whether an aura of `auraType` procs at a cast's end: any aura does, except at the end of a cast that an aura
    /// triggered and that starts no procs (`modifiersOnly`), where a spell modifier alone spends its charge.
    bool ProcsAtCastEnd(uint32 auraType, bool modifiersOnly);

    /// Whether the other targets of `spellId` are seen from the unit it was aimed at, not from its caster: Impact's
    /// spread from the stunned target.
    bool SeesFromAimedUnit(uint32 spellId);

    /// Whether the players behind the two units duel each other.
    bool Duelling(Unit const& one, Unit const& other);

    /// Both rules over the holders of the two units: whether `caster` may not aim a spell or a ranged attack at
    /// `target`.
    bool TargetingInterfered(Unit const& caster, Unit const& target);
}

#endif
