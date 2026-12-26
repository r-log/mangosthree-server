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

#ifndef MANGOSSERVER_SPELLS_DATA_TABLES_CLASSSPELLTABLES_H
#define MANGOSSERVER_SPELLS_DATA_TABLES_CLASSSPELLTABLES_H

#include "Platform/Define.h"

/**
 * @file ClassSpellTables.h
 * @brief The lookups of one class spell or one item rule that fit no other area: Starfall, Disengage, Wyvern Sting,
 *        Blazing Speed, the haste spells' lockouts, Titan Grip and the zero dispel.
 */

/// Whether a spell is a rank of Blazing Speed.
bool IsBlazingSpeedRank(uint32 spellId);

/// The lockout a haste spell puts on each unit it hastes: Temporal Displacement 80354 for Time Warp 80353, Sated 57724
/// for Bloodlust 2825, Exhaustion 57723 for Heroism 32182, Insanity 95809 for Ancient Hysteria 90355; 0 otherwise.
uint32 LustLockoutOf(uint32 spellId);

/// The haste spell at `index` of LustLockoutOf's table, by ascending id: 2825, 32182, 80353 and 90355 at 0 to 3; 0 at
/// any later index.
uint32 LustSpellAt(uint32 index);

/// Whether `spellId` is the lockout of a haste spell of LustLockoutOf's table: 57724, 57723, 80354 or 95809.
bool IsLustLockout(uint32 spellId);

/// The spell a spell casts for its effect; 0 for a spell the table does not hold.
uint32 GetStarfallStarSpell(uint32 spellId);
uint32 GetDisengageSpell(uint32 spellId);
uint32 GetWyvernStingDotSpell(uint32 spellId);

namespace Spells
{
    /// Whether a dispel of `spellId` whose effect value is 0 takes nothing (Spell::EffectDispel reads a 0 as 1 for every
    /// other spell). Four spells are named:
    ///  - Cleanse Spirit (51886): its second effect, the Magic dispel, holds 0 until Improved Cleanse Spirit (77130)
    ///    adds one;
    ///  - Shamanistic Rage (30823): its third effect holds 0 until Glyph of Shamanistic Rage (63280) adds 100;
    ///  - Cleanse (4987): its third effect, the Magic dispel, holds 0 until Sacred Cleansing (53551) adds 1;
    ///  - Remove Corruption (2782): its first effect, the Magic dispel, holds 0 until Nature's Cure (88423) adds 1.
    bool ZeroDispelTakesNone(uint32 spellId);

    /// Whether the weapon subclass `itemSubclass` (ITEM_SUBCLASS_WEAPON_*) is one of the item subclasses of the mask
    /// `mask` (bit n for subclass n, as a spell's equipped item subclass holds it).
    bool ItemSubclassInMask(int32 mask, uint32 itemSubclass);

    /// Whether Titan's Grip (46917) lets a two-handed weapon of the subclass `itemSubclass` into one hand: the
    /// subclasses of its own weapon mask in the client data, the one-handed and two-handed axes, maces and swords, the
    /// fist weapons and the daggers. A polearm and a staff are two-handed weapons it does not hold; they take both
    /// hands as without it (Player::CanEquipItem).
    bool TitanGripHolds(uint32 itemSubclass);

    /// The mechanic mask `spellId` counts as beside its client data, for the bonuses its target's mechanic auras give:
    /// Shred (5221) and Maul (6807) count as bleeds, as their texts say ("Effects which increase Bleed damage also
    /// increase" them); 0 for any other spell.
    uint32 AddedMechanicMask(uint32 spellId);

    /// The spell a dispel of `spellId` casts for the stacks it takes, with their share of the amount of the holder's
    /// effect 1: Lifebloom's bloom; 0 for none.
    uint32 DispelBloomOf(uint32 spellId);
}

#endif
