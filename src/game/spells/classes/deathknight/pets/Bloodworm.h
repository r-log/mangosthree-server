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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BLOODWORM_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BLOODWORM_H

#include "spells/classes/deathknight/DeathKnight.h"
#include "spells/classes/shared/GuardianAI.h"

/**
 * @file Bloodworm.h
 * @brief Blood Parasite's bloodworm: the leaves of Bloodworm.cpp.
 *
 * Blood Parasite (49027, 49542) summons a bloodworm (50452, creature 28017) for 20 s on a landed melee attack, white
 * swing or strike, at most one every 5 s. The worm takes a share of the knight's maximum health and attack power, gains
 * a stack of Blood Gorged (81277) at each swing of its that lands, and at each such gain may burst (81280): every ally
 * within 15 yards is healed for 5% of the worm's maximum health per stack, and the worm dies. The worm is no target of
 * that heal.
 */

namespace DeathKnight
{
    /// Registers the bloodworm's AI (once), the CheckProc rows of 49027 and 49542 and the SelectTargets row of 81280,
    /// which takes the worm out of its burst's heal; answers 3, the rows.
    uint32 RegisterBloodworm(SpellHandlerRegistry& registry);

    /// What a worm takes at its summon from a knight of `ownerMaxHealth` and `ownerAttackPower`: 24.5% of his health
    /// (the retail worms measured 24.1% to 24.8%), a weapon that hits for 5% of his attack power, the swing `swingMs`
    /// of its template, no attack power of its own.
    Shared::GuardianNumbers BloodwormNumbers(uint32 ownerMaxHealth, float ownerAttackPower, uint32 swingMs);

    /// The chance in percent that a worm of `stacks` bursts at a landed hit when the most wounded ally misses `missing`
    /// percent of his health (assumed).
    float BloodwormBurstChance(uint32 stacks, float missing);

    /// What the burst of a worm of `maxHealth` with `stacks` heals each ally for.
    int32 BloodwormBurstHeal(uint32 maxHealth, uint32 stacks);

    /// The creature Blood Parasite's summon makes.
    uint32 const BLOODWORM_ENTRY = 28017;

    /// The name the bloodworm's AI is registered under.
    char const* const BLOODWORM_AI = "DeathKnightBloodwormAI";
}

#endif
