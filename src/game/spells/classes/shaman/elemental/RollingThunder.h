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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_ROLLINGTHUNDER_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_ROLLINGTHUNDER_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file RollingThunder.h
 * @brief Rolling Thunder (88756, 88764): the Lightning Shield charge a Lightning Bolt or Chain Lightning hit gives: the
 * leaves of RollingThunder.cpp.
 *
 * The talent's aura (proc type 0x10000, a chance of 30 or 60 percent) triggers 88765, which restores 2 percent of the
 * shaman's mana; the 4.3.4 text adds "and adds a charge to your Lightning Shield, up to 9". RollingThunder.cpp registers
 * a check-proc row and an on-proc row on both ranks. The check-proc row admits a hit of Lightning Bolt (403), Chain
 * Lightning (421) or one of their overload copies (45284, 45297) while the shaman holds Lightning Shield (324), and
 * refuses every other event, so that the aura gives neither mana nor a charge without the shield; it answers Return(true)
 * for what it admits, since the aura's own mask names only the two spells and would refuse the copies. The on-proc row
 * adds the charge, to the cap the aura's first effect holds, and lets the engine's proc-trigger handler cast the mana.
 */

namespace Shaman
{
    /// Registers the two rows of each rank (88756, 88764) on `registry`; answers 4, the rows registered.
    uint32 RegisterRollingThunder(SpellHandlerRegistry& registry);

    /// The charges a Lightning Shield of `charges` holds after a Rolling Thunder proc whose cap is `cap`: one more below
    /// the cap, else `charges`.
    uint32 RollingThunderCharges(uint32 charges, uint32 cap);

    /// Whether Rolling Thunder takes an event whose spell is `procSpell` (0 for none): a hit (`hit`, not the cast's end)
    /// of Lightning Bolt (403), Chain Lightning (421) or an overload copy of either (45284, 45297) while the shaman holds
    /// a Lightning Shield (`shield`).
    bool RollingThunderProcs(uint32 procSpell, bool hit, bool shield);
}

#endif
