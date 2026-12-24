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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_GHOULSCALING_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_GHOULSCALING_H

#include "spells/classes/deathknight/pets/Ghoul.h"
#include "spells/classes/shared/GuardianAI.h"

class Pet;
class Unit;

/**
 * @file GhoulScaling.h
 * @brief The numbers a death knight's ghoul takes from him: the leaves of GhoulScaling.cpp.
 *
 * The ghoul has a share of its owner's strength and stamina (Glyph of Raise Dead adds to both), his melee crit, his
 * melee haste and his hit (Combat::OwnerShareOf). The permanent ghoul carries the scaling passives 54566 and 110474,
 * whose amounts follow him (Pet::UpdateOwnerScaling). A guardian ghoul does not modify its stats: its AI writes them
 * once, at its summon (GhoulSnapshotNumbers, GhoulSnapshotCrit). The stamina share is derived
 * from the retail 4.3.4 sniff (build 15595): its
 * health stood at 65447 and 65629 over a base of 14921, at 14 health a point of stamina.
 */

namespace DeathKnight
{
    /// Registers the AuraAmount rows of 54566 and 110474; answers 2.
    uint32 RegisterGhoulScaling(SpellHandlerRegistry& registry);

    /// The ghoul's share of `ownerStat`, truncated: int(stat * (share + glyphPercent / 100)).
    int32 GhoulShare(int32 ownerStat, double share, int32 glyphPercent);

    /// A guardian ghoul's numbers: health is `baseHealth` and 14 for each point of its share of `stamina`, attack power
    /// 2 x (`baseStrength` + its share of `strength`) - 20, the weapon as given, the swing `swingMs` by `haste`, the
    /// attack power's share of a swing by `swingMs` whatever the haste.
    Shared::GuardianNumbers GhoulNumbers(int32 strength, int32 stamina, int32 glyphPercent, uint32 baseHealth,
                                         int32 baseStrength, float weaponMin, float weaponMax, uint32 swingMs,
                                         float haste);

    /// The percent Glyph of Raise Dead adds to the ghoul's shares; 0 when `knight` does not hold it.
    int32 GhoulGlyphPercent(Unit const& knight);

    /// The numbers `ghoul` takes from `knight` as he is now: the base health and strength of the Risen Ghoul at the
    /// ghoul's level, its own weapon, the Risen Ghoul's swing time, his melee haste, the glyph's `glyphPercent`.
    Shared::GuardianNumbers GhoulSnapshotNumbers(Unit const& knight, Pet& ghoul, int32 glyphPercent);

    /// What a guardian ghoul takes beside its numbers: its cast haste field (`knight`'s melee haste, the factor of its
    /// swing) and his melee crit, by 110474.
    void GhoulSnapshotCrit(Unit const& knight, Pet& ghoul);
}

#endif
