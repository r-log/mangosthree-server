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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_PRESENCES_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_PRESENCES_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file Presences.h
 * @brief The three presences and the talents that improve them: the ids and leaves of Presences.cpp.
 *
 * A death knight has one presence at a time: entering one takes the other two off before the stacking checks see it,
 * and empties his runic power unless it is the one he holds. Blood Presence also gives him the defense aura state for
 * as long as it stands (Spells::HolderAuraState), so Rune Strike is usable in it without a dodge or a parry.
 * Beside the presence stand up to four hidden auras, which Presences.cpp puts on him again whenever the presence or
 * an Improved Presence talent changes:
 *  - 61261, damage and critical strike taken: Blood's own (-8 percent) and, with Improved Blood Presence, its crit
 *    reduction in Blood and its damage reduction in Frost and Unholy;
 *  - 63611, rune speed: Improved Blood Presence in Blood;
 *  - 63621, more runic power gained: Improved Frost Presence in Blood and Unholy;
 *  - 63622, movement speed: Improved Unholy Presence in Blood and Frost.
 * The other half of Improved Frost and Improved Unholy Presence (damage in Frost, haste in Unholy) is a client modifier
 * on the presence itself; a rank learned or lost while he wears that presence gives it the new amount at once.
 */

namespace DeathKnight
{
    /// Registers the rows of the three presences and the six talent ranks; answers 18, the rows registered.
    uint32 RegisterPresences(SpellHandlerRegistry& registry);

    /// The presences, the ranks of the three talents, and the hidden auras beside a presence.
    uint32 const BLOOD_PRESENCE = 48263;
    uint32 const UNHOLY_PRESENCE = 48265;
    uint32 const FROST_PRESENCE = 48266;
    uint32 const PRESENCES[] = { BLOOD_PRESENCE, UNHOLY_PRESENCE, FROST_PRESENCE };
    uint32 const IMPROVED_BLOOD_PRESENCE[] = { 50365, 50371 };
    uint32 const IMPROVED_FROST_PRESENCE[] = { 50384, 50385 };
    uint32 const IMPROVED_UNHOLY_PRESENCE[] = { 50391, 50392 };
    uint32 const PRESENCE_DAMAGE_TAKEN = 61261;
    uint32 const PRESENCE_RUNE_SPEED = 63611;
    uint32 const PRESENCE_RUNIC_POWER = 63621;
    uint32 const PRESENCE_MOVEMENT = 63622;

    /// The effect values of the hidden auras beside a presence, a 0 keeping what the client's data holds. All zero: the
    /// aura is not cast, except 61261 in Blood Presence, which stands there with the client's values.
    struct Companions
    {
        int32 taken[3];         ///< 61261: damage taken, critical strike taken
        int32 runeSpeed[3];     ///< 63611
        int32 power[3];         ///< 63621: runic power from spending runes, flat on the energizes
        int32 speed[3];         ///< 63622
    };

    /// What stands beside `presence`. `improvedBlood` holds the three effect values of his rank of Improved Blood
    /// Presence (damage reduction kept, crit reduction, rune speed), `improvedFrost` and `improvedUnholy` the first
    /// effect of his rank of the other two; 0 for a talent he lacks.
    Companions CompanionsOf(uint32 presence, int32 const (&improvedBlood)[3], int32 improvedFrost,
                            int32 improvedUnholy);
}

#endif
