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
 * @brief Drain Soul (1120): the Soul Shards and the mana a kill under its channel gives: the leaves of DrainSoul.cpp.
 *
 * The client's text reads "If the target dies while being drained, and yields experience or honor, the caster gains
 * 3 Soul Shards and 10% of his total mana" (the mana with Glyph of Drain Soul, 58070). DrainSoul.cpp registers one
 * row, the aura-remove row of 1120: when the removal is the target's death (AURA_REMOVE_BY_DEATH) and the kill
 * yields experience or honor to the player that cast the channel (Warlock::KillPaysAtRemoval), the warlock casts the
 * shards (79264, an energize of 3) at himself, triggered, and with the glyph on him the mana (58068, an energize of
 * 10% of the maximum mana) after them. The 3.3.5 roll that made a Soul Shard item on a tick of the channel is gone
 * with it: the 4.3.4 shards are a power, and nothing about the channel makes an item.
 */

namespace Warlock
{
    /// Registers Drain Soul's row on `registry`: the aura-remove row of 1120; answers 1, the rows registered.
    uint32 RegisterDrainSoul(SpellHandlerRegistry& registry);

    /// Whether a kill that pays (Warlock::KillPaysAtRemoval) also restores the mana of Glyph of Drain Soul: the
    /// warlock holds the glyph (`glyphHeld`).
    bool DrainSoulGivesMana(bool killPays, bool glyphHeld);
}

#endif
