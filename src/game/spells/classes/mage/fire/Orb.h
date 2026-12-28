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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_ORB_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_ORB_H

#include "spells/classes/mage/Mage.h"

#include <functional>
#include <list>
#include <optional>

class WorldObject;

/**
 * @file Orb.h
 * @brief The leaves Orb.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// Registers the orb's scripts and its creature AI, whose factory is added to the creature AI registry once.
    /// Returns the rows registered.
    uint32 RegisterOrb(SpellHandlerRegistry& registry);

    /// The spells and the creature an orb is made of, by the spell that created it.
    struct OrbSpells
    {
        uint32 castSpell;           ///< the mage's spell (82731), whose cost the orb's hits share
        uint32 summonSpell;         ///< the summon the mage's spell casts (84765)
        uint32 creature;            ///< the creature the summon makes (44214)
        uint32 orbAura;             ///< the orb's own aura (82690): it casts the scan, and its script words are the orb's
        uint32 scanSpell;           ///< the dummy the orb's own aura casts every half second (82734)
        uint32 hitSpell;            ///< the hit the orb casts at the closest enemy (82739, 95969)
        uint32 snareSpell;          ///< the slow the orb puts on itself when it finds its first enemy (82736)
        uint32 explosionSpell;      ///< the explosion at the orb's end; 0 for none (83619)
        uint32 explosionTalents[3]; ///< the owner's talents whose proc chance is the explosion's; 0 pads (18459, 18460,
                                    ///< 54734)
        uint32 rankHitSpell;        ///< the hit cast in hitSpell's place for an owner who knows rankHitTalent; 0 for
                                    ///< none (84721)
        uint32 rankHitTalent;       ///< the owner's talent that switches the hit; 0 for none (84727)
    };

    /// The orb row of the mage's spell (82731, 92283) or of the orb's created-by spell (84765, 84714); NULL for any
    /// other id. Defined in Orb.cpp.
    OrbSpells const* OrbSpellsFor(uint32 spellId);

    /// Whether `creatureEntry` is an orb of the table. Defined in Orb.cpp.
    bool IsOrbCreature(uint32 creatureEntry);

    /// The hit an orb of `spells` casts for `owner`: the row's rankHitSpell when it names one and the owner holds the
    /// row's rankHitTalent, its hitSpell otherwise. Defined in Orb.cpp.
    uint32 OrbHitSpellFor(OrbSpells const& spells, Unit const& owner);

    /// Whether an orb of `owner` may go after `target`: not a PvP-flagged one while `owner` is not flagged himself,
    /// unless the two duel or both stand in free-for-all PvP; anyone with no owner. Defined in Orb.cpp.
    bool OrbMayEngage(Unit const* owner, Unit const& target);

    /// The closest of `candidates` to `from` that an orb may strike: alive, not a critter, not polymorphed, and one
    /// `sees` accepts; NULL when none. Defined in Orb.cpp.
    Unit* ClosestOrbTarget(WorldObject const& from, std::list<Unit*> const& candidates,
                           std::function<bool(Unit const&)> const& sees);

    /// Leaves in `targets` the closest of them to `from` that an orb may strike (ClosestOrbTarget), or none. Defined in
    /// Orb.cpp.
    void KeepClosestOrbTarget(WorldObject const& from, std::list<Unit*>& targets,
                              std::function<bool(Unit const&)> const& sees);

    /// The cadence of an orb's hits, in scans of its own aura.
    struct OrbCadence
    {
        uint32 scansPerHit;         ///< a hit on every this many scans: the scan's value over the aura's period (2)
        uint32 window;              ///< the scans the snare lasts: its duration over the aura's period (30)
    };

    /// The cadence the client's data gives the orb of `spells`: the scan's value (1000 ms) and the snare's duration
    /// (15000 ms), each over the period of the orb's own aura (500 ms); 0 and 0 when a spell, the period, the value
    /// or the duration is missing. Defined in Orb.cpp.
    OrbCadence OrbCadenceFor(OrbSpells const& spells);

    /// Whether the orb's hit is due at scan `scan`, counted from the scan that found its first enemy (0): on that scan
    /// and every `scansPerHit`-th one after it, while `scan` is below `window`. Defined in Orb.cpp.
    bool OrbHitDue(uint32 scan, OrbCadence const& cadence);

    /// A point of the orb's glide: x, y and z in yards.
    struct OrbGlidePoint
    {
        float x;
        float y;
        float z;
    };

    /// The yards ahead a glide of `drop` yards on the slow-fall curve carries an orb flying at `speed`: the speed over
    /// the time that fall takes; 0 for a drop of nothing or less. Defined in Orb.cpp.
    float OrbGlideDistance(float speed, float drop);

    /// The floor an orb glides to under a point: `floor` (Map::Floor, solid ground only), or, for an orb that walks on
    /// water (`walksOnWater`), the higher of it and the water's surface `water` when there is one; the water alone when
    /// there is no floor. Defined in Orb.cpp.
    std::optional<float> OrbGlideFloor(std::optional<float> floor, std::optional<float> water, bool walksOnWater);

    /// The point an orb at `start` facing `facing` (radians), flying at `speed`, glides to on the slow-fall curve: the
    /// floor plus `hover` at the end of a glide of OrbGlideDistance yards ahead. `floorAt(x, y, z)` is the floor under
    /// (x, y) seen from `z`. Nothing when the orb is less than `hover` above its hover line (it is on its line), when the
    /// floor ahead is at or above `start.z - hover` (a rise or a wall: the level flight goes on) or when there is no
    /// floor under the start; a missing floor ahead keeps the previous estimate. The landing is refined up to three
    /// times, to within 0.1 yd. Defined in Orb.cpp.
    std::optional<OrbGlidePoint> OrbGlideLanding(OrbGlidePoint start, float facing, float speed, float hover,
                                                 std::function<std::optional<float>(float, float, float)> const& floorAt);

    /// How far ahead of itself an orb flying at `speed` reads the floor for its climb, in yards: half a second of its
    /// flight, at least 1 yd. Defined in Orb.cpp.
    float OrbLookAhead(float speed);

    /// The height an orb at `z` climbs to when the floor `lookAhead` yards ahead of it is `floorAhead`: the floor plus
    /// `hover`, when that line is more than a quarter of a yard over `z` and no more than `lookAhead` over it (up to
    /// 45 degrees). Nothing for a line at or within a quarter yard of `z`, below it, more than `lookAhead` over it (a
    /// wall: the orb flies on) or when there is no floor ahead. Defined in Orb.cpp.
    std::optional<float> OrbClimbTo(float z, std::optional<float> floorAhead, float hover, float lookAhead);

    /// Whether the orb's end (its explosion) is due: its snare has run out after it held it (`wasSnared` and not
    /// `snaredNow`: its firing is over), or its life has (`lifeMs` at or below 0). Defined in Orb.cpp.
    bool OrbEndDue(bool wasSnared, bool snaredNow, int32 lifeMs);

    /// Whether the orb's owner may have it act for him: he is found, alive, in the world and on the orb's map. The
    /// orb's hits and its explosion are cast only then. Defined in Orb.cpp.
    bool OrbOwnerActs(bool found, bool alive, bool inWorld, bool onOrbsMap);

    /// The percent chance the orb explodes at its end for an owner who knows `talentSpell`: that spell's proc chance
    /// when it is one of the table's explosion talents; 0 for any other spell. Defined in Orb.cpp.
    uint32 OrbExplosionChance(uint32 talentSpell);
}

#endif
