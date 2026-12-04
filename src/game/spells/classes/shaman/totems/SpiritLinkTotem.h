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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_SPIRITLINKTOTEM_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_SPIRITLINKTOTEM_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file SpiritLinkTotem.h
 * @brief Spirit Link Totem (creature entry 53006): the health it shares among the players around it: the leaves of
 * SpiritLinkTotem.cpp.
 *
 * The totem casts two spells (creature_template_spells): 98007, the raid area aura that takes 10 percent off the damage
 * its members take, and 98017, a 10 second aura that casts the pulse 98020 every second. The pulse is a dummy effect on
 * the raid area within 10 yards of the totem. The client's text of the totem names what it does: every second the
 * health of all affected players is redistributed so that each stands at the same percent of his own maximum.
 * SpiritLinkTotem.cpp registers a select-targets row on the pulse (it keeps the living players and writes the share of
 * health they hold into the 98017 holder's script word) and a dummy-effect row (it takes health from a player above the
 * share and gives it to a player below). The loss and the gain are dealt straight, as the retail spell does (its client
 * data sets "no done bonus" and "fixed damage"): a hit of 98021 would take the 10 percent of 98007 off the loss
 * (Spells::DamageTakenMultiplier) and a heal of it the owner's healing-done percents and a crit.
 */

namespace Shaman
{
    /// Registers Spirit Link Totem's rows on `registry`: a select-targets row and a dummy-effect row on 98020; answers 2,
    /// the rows registered.
    uint32 RegisterSpiritLinkTotem(SpellHandlerRegistry& registry);

    /// The share of health the players hold together, in millionths of their maximum: `health` over `maxHealth`, rounded down;
    /// 0 for a `maxHealth` of 0. At most 1000000 for a `health` not above `maxHealth`.
    int32 SpiritLinkAverage(uint64 health, uint64 maxHealth);

    /// What the player of `health` and `maxHealth` health gains or loses to stand at `share` millionths of his maximum: the
    /// share of `maxHealth`, less `health`. Below 0 he loses that much, above 0 he gains it, 0 for no change. A share above 0
    /// leaves him at 1 health at the least. 0 for a `maxHealth` of 0 or a `share` of 0 or less.
    int64 SpiritLinkDelta(int32 share, uint64 health, uint64 maxHealth);
}

#endif
