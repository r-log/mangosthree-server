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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_ETERNALGLORY_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_ETERNALGLORY_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file EternalGlory.h
 * @brief Eternal Glory (the Protection talent, ranks 87163 and 87164): the leaves Word of Glory calls.
 *
 * The client's text reads "Your Word of Glory has a $s1% chance not to consume Holy Power" (15 and 30), and the refund
 * spell (88676, an energize of Holy Power on the caster, with a 15 s cooldown of its own) restores what the cast spent.
 * Each rank holds its chance as the amount of its one dummy effect. One roll is made for a cast, at the chance of the
 * rank the paladin holds, and only when the refund is not on cooldown, so a roll is never spent by a cast that could
 * not refund.
 *
 * Word of Glory's launch row calls EternalGloryLaunch, which sees whether Divine Purpose (90174) made the cast free
 * (the engine counts 3 Holy Power for it, though nothing was taken, so the free cast is known only while the aura
 * still stands) and writes that in the talent's own holder. A free cast whose roll lands keeps the Divine Purpose
 * aura and starts the refund's cooldown by hand, and gives no Holy Power. The after-cast row calls
 * EternalGloryAfterCast: it reads and clears the word and, for a cast that was paid, rolls and casts the refund for
 * the Holy Power it spent. The refund's own cast starts its 15 s cooldown.
 */

namespace Paladin
{
    /// Eternal Glory, rank 1 (87163, 15 percent) and rank 2 (87164, 30 percent), the higher first.
    inline constexpr uint32 ETERNAL_GLORY_RANKS[] = { 87164, 87163 };

    /// The refund: an energize of Holy Power (power 9) on the caster, base points 0, the cast's spent power given as
    /// its amount.
    inline constexpr uint32 ETERNAL_GLORY_REFUND = 88676;

    /// The refund's own cooldown in seconds: its recovery time in the client data (15000 ms).
    inline constexpr uint32 ETERNAL_GLORY_COOLDOWN_SECONDS = 15;

    /// What the roll of one cast of Word of Glory gives.
    enum class EternalGloryEffect
    {
        NOTHING,                                    ///< no roll was made, or it failed
        KEEPS_PURPOSE,                              ///< the cast was free: Divine Purpose stays, no Holy Power
        REFUNDS_POWER,                              ///< the cast was paid: the Holy Power it spent comes back
    };

    /// Registers nothing: the talent's rows are Word of Glory's, which calls the leaves below; answers 0.
    uint32 RegisterEternalGlory(SpellHandlerRegistry& registry);

    /// What a cast gives: nothing when the refund is `onCooldown` or the roll did not land (`rollLands`); else the
    /// Divine Purpose it keeps when the cast was `free`, or the Holy Power it spent.
    EternalGloryEffect EternalGloryOutcome(bool free, bool onCooldown, bool rollLands);

    /// Word of Glory's launch row: answers true when the cast was free through Divine Purpose and the roll landed, so
    /// the aura is kept (and the refund's cooldown started); false when the caller must spend Divine Purpose as it does
    /// without the talent (also for a caster with neither rank).
    bool EternalGloryLaunch(LaunchContext& ctx);

    /// Word of Glory's after-cast row, before it leaves for a cast with no other target: clears the word the launch row
    /// wrote and, for a paid cast that spent Holy Power, rolls and casts the refund at the caster for what it spent.
    void EternalGloryAfterCast(AfterCastContext& ctx);
}

#endif
