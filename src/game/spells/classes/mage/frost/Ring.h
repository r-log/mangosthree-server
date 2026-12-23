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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_FROST_RING_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_FROST_RING_H

#include "spells/classes/mage/Mage.h"
#include "spells/hooks/AuraHandle.h"

/**
 * @file Ring.h
 * @brief The leaves Ring.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// Registers the ring's scripts and its creature AI, whose factory is added to the creature AI registry once.
    /// Returns the rows registered.
    uint32 RegisterRing(SpellHandlerRegistry& registry);

    /// The spells and the creature a ring is made of, by the mage's spell.
    struct RingSpells
    {
        uint32 castSpell;           ///< the mage's spell (82676): its summon makes the ring, its aura on him ticks it
        uint32 creature;            ///< the creature the summon makes (44199)
        uint32 freezeSpell;         ///< the freeze the ring casts at the units in its band (82691)
        uint32 markerSpell;         ///< the marker a unit whose freeze was dispelled holds while the ring leaves it
                                    ///< alone (91264); its duration is also the time the ring takes to form
        float innerRadius;          ///< the band's inner edge, in yards (4.7)
    };

    /// The ring row of the mage's spell (82676); NULL for any other id. Defined in Ring.cpp.
    RingSpells const* RingSpellsFor(uint32 spellId);

    /// Whether `creatureEntry` is a ring of the table. Defined in Ring.cpp.
    bool IsRingCreature(uint32 creatureEntry);

    /// Whether a unit `distance` yards from the ring's centre stands in its band: at or beyond `inner` and within
    /// `outer`. Defined in Ring.cpp.
    bool RingInBand(float distance, float inner, float outer);

    /// The time a ring takes to form, in milliseconds: the duration of the row's marker spell (3000); 0 when the spell
    /// store lacks it. Defined in Ring.cpp.
    int32 RingFormingMs(RingSpells const& spells);

    /// Whether a ring whose mage's aura has run `elapsedMs` has formed: at or past `formingMs`; never for a forming
    /// time of 0 or less. Defined in Ring.cpp.
    bool RingFormed(int32 elapsedMs, int32 formingMs);

    /// The band's outer edge, in yards: the radius of the summon effect of the row's cast spell (8); 0 when the spell
    /// store lacks it. Defined in Ring.cpp.
    float RingOuterRadius(RingSpells const& spells);

    /// What a ring does with a unit its freeze's area found.
    enum RingTake
    {
        RING_SKIP,                                  ///< the unit is left out of the freeze
        RING_FREEZE,                                ///< the freeze is cast at the unit
        RING_SHOW_IMMUNE                            ///< the freeze is cast at the unit, which is immune to it, so that
                                                    ///< it shows Immune; the ring then marks it as shown
    };

    /// What a ring does with a unit: RING_SKIP when it stands outside the band (`inBand` false) or holds the freeze or
    /// the marker (`held`); for a unit immune to the freeze, RING_SHOW_IMMUNE while the ring has not shown it Immune
    /// (`shownImmune` false) and RING_SKIP after; RING_FREEZE otherwise. Defined in Ring.cpp.
    RingTake RingTakeFor(bool inBand, bool held, bool immune, bool shownImmune);

    /// Whether a freeze removed in `mode` leaves the marker on its unit: only a dispel (AURA_REMOVE_BY_DISPEL).
    /// Defined in Ring.cpp.
    bool RingMarkerOnRemove(AuraRemoveMode mode);
}

#endif
