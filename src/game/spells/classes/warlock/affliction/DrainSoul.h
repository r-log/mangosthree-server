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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DRAINSOUL_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DRAINSOUL_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file DrainSoul.h
 * @brief Drain Soul (1120): the Soul Shards and the mana a kill under its channel gives, and its damage at a low-health
 * victim: the leaves of DrainSoul.cpp.
 *
 * The client's text reads "If the target dies while being drained, and yields experience or honor, the caster gains
 * 3 Soul Shards and 10% of his total mana" (the mana with Glyph of Drain Soul, 58070). DrainSoul.cpp registers two
 * rows. The aura-remove row of 1120: when the removal is the target's death (AURA_REMOVE_BY_DEATH) and the kill
 * yields experience or honor to the player that cast the channel (Warlock::KillPaysAtRemoval), the warlock casts the
 * shards (79264, an energize of 3) at himself, triggered, and with the glyph on him the mana (58068, an energize of
 * 10% of the maximum mana) after them. The 3.3.5 roll that made a Soul Shard item on a tick of the channel is gone
 * with it: the 4.3.4 shards are a power, and nothing about the channel makes an item. The periodic-tick row of 1120:
 * each tick at a victim at or below 25% of its health (the percent is the spell's third effect) deals double the
 * normal damage, where the 3.3.5 code multiplied the whole channel by four at its apply. It is read as the tick is
 * dealt, before the target's damage-taken step and the crit, because the done-side step of a periodic effect is taken
 * once at the aura's apply and could not follow the victim's health. The same row serves two talents that refresh a
 * damage over time of the warlock's on the victim when the tick deals damage: Everlasting Affliction, whose chance
 * (EverlastingChance of the rank he holds) casts 47422 at the victim, and Pandemic, whose chance (PandemicChance of the
 * ranks he knows) casts 92931 at a victim below the percent of the spell's third effect; the two scripts are
 * EverlastingAffliction.cpp's and Pandemic.cpp's. The tick runs before its damage is dealt, so the refresh comes with
 * the tick's own damage and not before it.
 */

namespace Warlock
{
    /// Registers Drain Soul's rows on `registry`: the aura-remove row and the periodic-tick row of 1120; answers 2, the
    /// rows registered.
    uint32 RegisterDrainSoul(SpellHandlerRegistry& registry);

    /// The factor a tick of Drain Soul takes at a victim with `health` of `maxHealth`: 2 when the victim's health is at
    /// or below `percent` (25, the spell's third effect) of its maximum (`health` x 100 <= `maxHealth` x `percent`,
    /// exact: 2500 of 10000 doubles, 2501 does not), else 1; 1 for a maximum of 0 and for a percent below 0.
    uint32 DrainSoulExecuteFactor(uint32 health, uint32 maxHealth, int32 percent);

    /// A tick of `amount` at a victim with `health` of `maxHealth`: `amount` x DrainSoulExecuteFactor, held to the
    /// largest uint32.
    uint32 DrainSoulTick(uint32 amount, uint32 health, uint32 maxHealth, int32 percent);

    /// Whether a tick of `amount` lets the warlock's refreshes roll: it deals damage (`amount` above 0) and the
    /// channel's caster is found (`casterFound`).
    bool DrainSoulTickRefreshes(uint32 amount, bool casterFound);

    /// Whether a refresh talent of `percent` chance rolls: never for 0 or less and always for 100 or more, neither
    /// drawing a number; otherwise a draw of 0 to 99 below it.
    bool RefreshRolls(int32 percent);
}

#endif
