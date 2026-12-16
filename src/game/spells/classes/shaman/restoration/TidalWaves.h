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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_TIDALWAVES_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_TIDALWAVES_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file TidalWaves.h
 * @brief Tidal Waves (51562, 51563, 51564): the proc that grants the healer of a Riptide or a Chain Heal two charges of
 * 53390: the leaves of TidalWaves.cpp.
 *
 * Effect 0 of each rank holds the percent (10, 20, 30) and procs on a hit of Chain Heal or Riptide (the proc row's
 * masks). The proc casts 53390 at the shaman with the percent in its two modifier effects: effect 0 shortens Healing
 * Wave and Greater Healing Wave, effect 1 raises Healing Surge's critical chance. 53390 holds 2 charges for 15
 * seconds; a recast refreshes it. The charges fall through the engine's cast-end rule for a modifier aura, one for each
 * cast end of Healing Wave, Healing Surge or Greater Healing Wave, so this file spends none; its check-proc row on 53390
 * refuses every other spell (the engine lets a spell with no class options through, which would spend the charges at
 * a potion or at Ancestral Awakening's own casts).
 */

namespace Shaman
{
    /// Registers Tidal Waves' on-proc rows (51562, 51563, 51564) on `registry`; answers 4, the rows registered.
    uint32 RegisterTidalWaves(SpellHandlerRegistry& registry);

    /// The base point 53390's effect `effect` takes for a rank of `percent`: the cast-time cut, `-percent`, for effect
    /// 0; the critical chance, `percent`, for effect 1; 0 for effect 2 and for a percent of 0 or less.
    int32 TidalWavesPoints(int32 percent, uint32 effect);

    /// Whether a cast end of `spellId` may spend a charge of 53390: the spells its two masks name, Healing Wave (331),
    /// Healing Surge (8004) and Greater Healing Wave (77472).
    bool TidalWavesSpends(uint32 spellId);

    /// Whether a cast end of `spellId` whose final cast time is `castTimeMs` may spend a charge: TidalWavesSpends, but
    /// not a Healing Wave (331) or a Greater Healing Wave (77472) made instant (a cast time of 0 or less), as Nature's
    /// Swiftness makes it.
    bool TidalWavesSpendsAt(uint32 spellId, int32 castTimeMs);
}

#endif
