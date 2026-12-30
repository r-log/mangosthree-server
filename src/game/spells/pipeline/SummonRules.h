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

#ifndef MANGOS_H_SUMMONRULES
#define MANGOS_H_SUMMONRULES

#include "Platform/Define.h"

/// The summon rules Spell::EffectSummonType reads, as leaves over the summon's own numbers.

namespace Spells
{
    /// The summon properties (SummonProperties.dbc) of Anti-Magic Zone's and the battlestands' totems: a summon with no
    /// title whose effect value is the totem's health.
    constexpr uint32 kTotemSummonPropertiesBattlestand = 121;
    constexpr uint32 kTotemSummonPropertiesAntiMagicZone = 647;

    /// How far from the shaman a totem stands, in yards, when its effect's radius is 0: the retail 4.3.4 sniff (build
    /// 15595) shows 19 of 21 totems at 3.000 yards, at bearings of +45 (fire), -45 (earth), -135 (water) and +135
    /// degrees (air) from his facing. Most totem spells' "Self Only" range gives their targets 41-44 a radius of 0, so
    /// this stands in for it. A totem effect whose client data gives a radius keeps it: Fire Elemental Totem 2894 and
    /// Earth Elemental Totem 2062 stand at 5 yards, and 18 creature totem spells at 2 to 7 yards.
    constexpr float kTotemPlacementDistance = 3.0f;

    /// How far a totem may stand above or below the shaman, in yards, before it stands on his own spot instead.
    constexpr float kTotemMaxHeightDifference = 5.0f;

    /// Whether a totem's point may stand: the shaman sees it and its ground is within kTotemMaxHeightDifference of his.
    /// Otherwise the totem stands on his own spot (the retail 4.3.4 sniff, build 15595: 2 of 12 fire totems stood on
    /// the shaman's spot after a landing).
    inline bool TotemPointUsable(bool inLineOfSight, float pointZ, float casterZ)
    {
        float const dz = pointZ - casterZ;
        return inLineOfSight && dz <= kTotemMaxHeightDifference && dz >= -kTotemMaxHeightDifference;
    }

    /// How far from the shaman a summon that makes a totem without a destination stands, in yards (today's value;
    /// Anti-Magic Zone and the battle standards come through here, and no evidence moves them).
    constexpr float kTotemFallbackDistance = 2.0f;

    /// Whether the summon effect `effIndex` of `spellId` with implicit target `target` has a spot of its own around its
    /// caster; `bearing` is that spot's angle from the caster's facing, in radians. The targets 41 to 44 are the four
    /// totem spots: front right (41), back right (42), back left (43) and front left (44). Summon Embers (10869) summons
    /// a third helper on the caster's own spot (its effect 2, target 18), which stands front center instead, between the
    /// two others, so that none of the three stands in another or in the caster. A helper whose effect holds no distance
    /// stands on its spot as far out as a totem (kTotemPlacementDistance).
    bool SummonSpotBearing(uint32 spellId, uint32 effIndex, uint32 target, float& bearing);

    /// The summon title (SummonProperties.dbc `Title`) of a totem summon: UNITNAME_SUMMON_TITLE_TOTEM.
    constexpr uint32 kTotemSummonTitle = 4;

    /// How many positions a summon lays out: the value of its effect, one at least, except for a totem. A totem is one
    /// creature whatever its effect says: a summon of the totem title, and of summon properties 121 and 647 (title
    /// none), carries the totem's health in its value, 3,888 for Fire Elemental Totem and 7,400 for Earth Elemental Totem, not
    /// a count. Properties 61 (guardians, totems and statues mixed) keep the value: the engine reads that summon's
    /// creature to tell a totem from a guardian after the list is laid out.
    /// Nor is a value that grows with the caster's level or with the spell's scaling row (`grows`: Summon Infernal,
    /// the dragonlings, Power Word: Barrier), nor the value of properties 3140, 1381, 3003 and 3141, which is a health
    /// or a spell id: those summon one.
    /// `value` is the effect's value, `title` the properties' title and `propertiesId` their id.
    uint32 SummonPositionCount(int32 value, uint32 title, uint32 propertiesId, bool grows = false);

    /// Whether a summon effect makes a totem, the way Spell::EffectSummonType routes it to Spell::DoSummonTotem: a
    /// wild or friendly summon of the totem title, of properties 121 and 647 (title none), or of properties 61 (title
    /// guardian) whose spell icon is 2056 or whose creature is of the totem type. A pet, vehicle or controllable group
    /// is never a totem. `control` and `title` are the properties' group and title, `propertiesId` their id,
    /// `spellIconId` the spell's icon and `creatureType` the summoned creature template's type (0 when it has none).
    bool SummonMakesTotem(uint32 control, uint32 title, uint32 propertiesId, uint32 spellIconId, uint32 creatureType);
}

#endif
