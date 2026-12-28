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

#ifndef MANGOSSERVER_SPELLS_DATA_TABLES_TARGETINGTABLES_H
#define MANGOSSERVER_SPELLS_DATA_TABLES_TARGETINGTABLES_H

#include "Platform/Define.h"

#include <vector>

/**
 * @file TargetingTables.h
 * @brief Whom a spell reaches and how many: the most targets an effect hits, the radius rules, who may be
 *        targeted, the limit of targets one caster may keep an aura on, and the jumps of a chain heal.
 */

/// The most targets a spell's effect hits when the spell fixes it: `lo` when `lo` == `hi`, else a draw in [lo, hi].
struct SpellMaxTargetsRange
{
    uint32 lo;
    uint32 hi;
};

/// The most-targets range a generic spell fixes; NULL when it fixes none.
SpellMaxTargetsRange const* FindSpellMaxTargets(uint32 spellId);

/// Whether a generic spell's effect reaches as far as the instance visibility distance, whatever its own radius.
bool HasInstanceVisibilityRadius(uint32 spellId);

/// Whether a druid spell's effect, which has no radius of its own, takes the contact distance.
bool HasContactRadius(uint32 spellId);

/// Whether a spell may target a player on a taxi flight.
bool MayTargetTaxiFlyer(uint32 spellId);

/// Whether a creature a spell summons shows the viewers friendly to its summoner a display of its own
/// (ViewerDisplayId): Ring of Frost's ring (44199).
bool HasViewerDisplay(uint32 creatureEntry);

/// The display a viewer is sent for a creature whose display field holds `display`: for a creature of
/// HasViewerDisplay, its friendly display when the viewer is friendly to its summoner (`friendlyToSummoner`), else
/// `display`; Ring of Frost's ring shows 38203 (the friendly ring) to the mage's friends and its own display (34997,
/// the hostile ring) to the rest. `display` for any other creature.
uint32 ViewerDisplayId(uint32 creatureEntry, uint32 display, bool friendlyToSummoner);

/// How many targets may carry `spellId` from one caster at a time; 0 when the spell has no such limit.
uint32 AuraTargetLimit(uint32 spellId);

/// Whether the units that carry `spellId` from one caster are listed with him, with no limit, so that they can be
/// counted: Rejuvenation (774) and the tier 10 set's jumped one (70691).
bool AuraTargetsCounted(uint32 spellId);

/// The aura that lifts the target limit of `spellId` while its caster holds it; 0 for none.
uint32 AuraTargetLimitLiftedBy(uint32 spellId);

/// The spell whose target limit `spellId` counts under, so that the targets of both count together: 94447, the Tree of
/// Life's Lifebloom, under 33763; any other spell under its own id.
uint32 AuraTargetLimitGroup(uint32 spellId);

/// The area a spell's SPELL_FAILED_REQUIRES_AREA names; 0 for a spell the table does not hold.
uint32 GetSpellRequiredAreaId(uint32 spellId);

namespace Spells
{
    /// One unit a jump of Chain Heal may go to, as the pick reads it.
    struct ChainHealCandidate
    {
        uint32 health;              ///< its health
        uint32 maxHealth;           ///< its maximum health
        bool inGroup;               ///< it may be picked by group: the first target is not in his group, or it is of that group
        bool withinJump;            ///< it is within the jump radius of the unit the jump leaves
        bool inSight;               ///< it is in line of sight of that unit
        float distance;             ///< its distance from that unit, in yards
    };

    /// The index in `candidates` of the unit the next jump of Chain Heal takes, -1 for none: among those in his group
    /// (when the first target is in it), within the jump radius, in sight and not at full health, the one missing the
    /// most health (its maximum less its health); the nearer wins a tie.
    int ChainHealNextJump(std::vector<ChainHealCandidate> const& candidates);

    /// The yards a jump of the chain spell `spellId` reaches from the unit before it: 12.5 for Chain Heal (1064),
    /// CHAIN_SPELL_JUMP_RADIUS (10) for every other spell.
    float ChainJumpRadius(uint32 spellId);

    /// Whether a spell holds the client's "from behind" attributes and may strike from any side all the same: Mutilate
    /// (1329), Throw (2764), Pounce (9005) and Ravage! (81170).
    bool StrikesFromAnySide(uint32 spellId);

    /// Whether a spell that another spell triggered rolls no hit result of its own, because its trigger was the one
    /// roll: Shiv's strike (5940), which follows 5938, and the two hands of Mutilate (5374, 27576), which follow 1329.
    /// Only its effects' immunities are asked: the spell it follows was asked for the rest.
    bool FollowsItsTrigger(uint32 spellId);
}

#endif
