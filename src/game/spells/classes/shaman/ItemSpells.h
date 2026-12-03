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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ITEMSPELLS_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ITEMSPELLS_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file ItemSpells.h
 * @brief The set spells of old shaman armor, Lightning Shield (28820) and Totemic Mastery (38443): the leaves of
 * ItemSpells.cpp.
 *
 * Both are auras whose periodic trigger names a spell the 4.3.4 data lacks (18350), so the engine's periodic-trigger path
 * runs their hook rows first and ends the tick there. They moved here unchanged from the engine's trigger-spell switch.
 * 28820 (put on by 28821, ticking every 5 s) takes itself off its holder when he holds no Lightning Shield (324). 38443
 * (ticking every 3 s) casts Totemic Mastery (38437) on its holder while all four of his totem slots hold a totem, and
 * takes it off him when they do not.
 */

namespace Shaman
{
    /// Registers the two periodic-tick rows (28820 and 38443) on `registry`; answers 2, the rows registered.
    uint32 RegisterItemSpells(SpellHandlerRegistry& registry);

    /// Whether the tick of 28820 leaves the aura on its holder: he holds a Lightning Shield.
    bool LightningShieldSetKeeps(bool holdsLightningShield);

    /// Whether the tick of 38443 casts Totemic Mastery (38437) at its holder: all four of his totem slots hold a totem.
    /// Otherwise the tick takes it off him.
    bool TotemicMasteryCasts(bool allTotemSlotsUsed);
}

#endif
