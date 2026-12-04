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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_UNLEASHELEMENTS_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_UNLEASHELEMENTS_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file UnleashElements.h
 * @brief Unleash Elements (73680): the unleash of each weapon's imbue: the leaves of UnleashElements.cpp.
 *
 * UnleashElements.cpp registers a dummy-effect row on 73680 effect 0. The 4.3.4 client's text reads "Focuses the
 * elemental force imbued in the Shaman's weaponry ... If the same enchantment is present on both weapons, only one will
 * be unleashed": each imbue has its own spell, Unleash Wind (73681) for Windfury, Unleash Frost (73682) for Frostbrand,
 * Unleash Flame (73683) for Flametongue, Unleash Earth (73684) for Rockbiter and Unleash Life (73685) for Earthliving.
 * The imbue is read from the temporary enchantment of the weapon in each hand (the enchantment ids of the imbue spells'
 * enchant effects: 283, 2, 5, 3021 and 3345), the main hand first, and each distinct imbue unleashes once.
 */

namespace Shaman
{
    /// Registers Unleash Elements' dummy-effect row and the check-proc rows of Unleash Flame (73683) and Unleash Life
    /// (73685) on `registry`; answers 3, the rows registered.
    uint32 RegisterUnleashElements(SpellHandlerRegistry& registry);

    /// Whether Unleash Flame's charge is spent by the event of `spell`: the cast end (`castEnd`) of Flame Shock (8050),
    /// Fire Nova's hit (8349) or Lava Burst (51505); never a hit, never another spell.
    bool UnleashFlameSpends(uint32 spell, bool castEnd);

    /// Whether Unleash Life's charge is spent by the event of `spell`: the hit (`hit`, a normal or critical one) of Healing
    /// Wave (331), Chain Heal (1064), Healing Surge (8004), Riptide (61295) or Greater Healing Wave (77472); never a cast
    /// end (the engine takes a heal's cast end for no damage modifier: IsCastEndProcModifierAura), never another spell
    /// (Earthquake, 77478, shares a bit of the buff's mask and is refused).
    bool UnleashLifeSpends(uint32 spell, bool hit);

    /// The unleash spell of the weapon enchantment `enchantment` (Windfury 283, Frostbrand 2, Flametongue 5, Rockbiter
    /// 3021, Earthliving 3345); 0 for any other enchantment, none included.
    uint32 UnleashSpellOf(uint32 enchantment);

    /// Whether the unleash spell `spell` is cast at a friend: Unleash Life (73685), which heals. Every other unleash
    /// strikes (UnleashStrikes).
    bool UnleashIsFriendly(uint32 spell);

    /// Whether an unleash that strikes (every one but Unleash Life) goes to the unit Unleash Elements was cast at: a
    /// unit he may attack (`attackable`: Unit::IsTargetableForAttack, not himself) that, when a player controls it
    /// (`playerControlled`), is hostile to him (`hostile`: a duel, PvP), and otherwise is not his friend
    /// (`friendly`), as the cast checks read an enemy target; so a neutral creature is struck.
    bool UnleashStrikes(bool attackable, bool playerControlled, bool hostile, bool friendly);

    /// The unleash spells of a shaman whose main hand and off hand hold the temporary enchantments `mainHand` and
    /// `offHand` (0 for none), main hand first, written to `spells`: one for each distinct imbue, so the same imbue in
    /// both hands gives one and an enchantment that is no imbue gives none. Answers how many.
    uint32 UnleashSpellsFor(uint32 mainHand, uint32 offHand, uint32 (&spells)[2]);
}

#endif
