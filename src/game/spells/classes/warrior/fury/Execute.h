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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_EXECUTE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_EXECUTE_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Execute.h
 * @brief Execute's damage and the extra rage it takes: the leaves of Execute.cpp.
 *
 * The 4.3.4 client's text of Execute (5308) reads "causing ${10+$AP*0.437*$m1/100} physical damage and consumes up to
 * $m2 additional Rage to deal up to ${$ap*0.874*$m1/100-1} additional damage". Its 10, 0.437 and 0.874 are typed here
 * from the text. $m1 is the first effect's value as the client reckons it (57 and 0.672 a level from the spell's level
 * 16, held at its maximum level 80: 100 for a level 80 or 85 warrior) and $m2 the second effect's 20, both read from
 * the spell. Execute.cpp registers two rows. The effect-value row of 5308 at its first effect takes the rage the
 * caster has left after the spell's cost, up to $m2, and the value is the base damage and that share of the extra.
 * The after-cast row takes the same extra rage when the strike was avoided and no effect ran (the retail 4.3.4 sniff,
 * build 15595: its one parried Execute spent the extra rage). A warrior with Sudden Death (29723,
 * 29725) keeps at least the rank's rage (5 or 10) after the cast (arms/SuddenDeath.h).
 */

namespace Warrior
{
    /// Registers Execute's two rows on `registry`; answers 2, the rows registered.
    uint32 RegisterExecute(SpellHandlerRegistry& registry);

    /// Execute.
    uint32 const EXECUTE = 5308;

    /// $m1 of the text for a caster of `level`: `basePoints` plus `perLevel` for each level over `baseLevel`, the level
    /// held at `maxLevel` when that is not 0; the fraction cut off.
    int32 ExecuteScale(int32 basePoints, float perLevel, uint32 baseLevel, uint32 maxLevel, uint32 level);

    /// The extra rage Execute takes, in tenths of a point: all of the caster's `rage` (tenths) left after the cost, up
    /// to `extraRage` (the $m2 of the text, whole points).
    int32 ExecuteExtraRage(uint32 rage, int32 extraRage);

    /// The rage he holds once the cast is over, in tenths of a point: `rageLeft`, raised to `keptRage` (Sudden Death's
    /// kept rage, 50 or 100; 0 for a warrior without the talent) when it is below it.
    uint32 ExecuteKeptRage(uint32 rageLeft, int32 keptRage);

    /// The first effect's value at `attackPower`: 10 plus 43.7 percent of it times `scale` percent, and the extra
    /// damage ($ap*0.874*$m1/100-1) in the share `taken` is of `maxTaken` (both tenths of rage); the fraction cut off,
    /// never below 0.
    int32 ExecuteValue(float attackPower, int32 scale, int32 taken, int32 maxTaken);
}

#endif
