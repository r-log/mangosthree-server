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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_EARTHLIVINGWEAPON_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_EARTHLIVINGWEAPON_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file EarthlivingWeapon.h
 * @brief Earthliving Weapon (51730, equip spell 52007): which heals roll its proc: the leaves of EarthlivingWeapon.cpp.
 *
 * EarthlivingWeapon.cpp registers a check-proc row on 52007. The aura's own proc (spell_proc_event: a 20 percent chance
 * on a successful heal) carries no class mask, so every heal his spells make would roll it; the row lets only his direct
 * heals roll. The 4.3.4 client's text of 51730 reads "each heal has a 20% chance to trigger the Earthliving effect on the
 * target"; patch 4.0.3a gave a single hop of Chain Heal a quarter of the chance, and the Healing Rain's ticks a greatly
 * reduced one (taken as the same quarter); the heals of Ancestral Awakening and Cleansing Waters never proc it, and
 * neither do the Earthliving heal itself (51945) and a totem's heals. Which other heals roll the full chance is not
 * settled by any source: Healing Wave, Healing Surge, Greater Healing Wave and Riptide's direct heal do here.
 */

namespace Shaman
{
    /// Registers Earthliving Weapon's check-proc row on `registry`; answers 1, the rows registered.
    uint32 RegisterEarthlivingWeapon(SpellHandlerRegistry& registry);

    /// The percent of the proc's own chance that a heal of the spell `healSpellId` keeps: 100 for Healing Wave (331),
    /// Healing Surge (8004), Greater Healing Wave (77472) and Riptide (61295); 25 for Chain Heal (1064) and Healing
    /// Rain (73921); 0 for every other spell.
    uint32 EarthlivingShare(uint32 healSpellId);

    /// Whether the proc of a heal of the spell `healSpellId` stays: a heal that keeps no share is dropped, one that
    /// keeps all of it stays, and one that keeps a part of it stays when `roll` (a chance in percent, as roll_chance_i
    /// takes it) passes that part; the aura's own chance (20 percent) is rolled before the row, as for every heal, so a
    /// part of 25 gives one heal in twenty.
    template <typename Roll>
    bool EarthlivingKeeps(uint32 healSpellId, Roll roll)
    {
        uint32 const share = EarthlivingShare(healSpellId);
        return share == 100 || (share != 0 && roll(int32(share)));
    }
}

#endif
