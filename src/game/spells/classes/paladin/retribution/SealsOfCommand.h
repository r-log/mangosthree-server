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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_SEALSOFCOMMAND_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_SEALSOFCOMMAND_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file SealsOfCommand.h
 * @brief Seals of Command (85126, the Retribution talent): the leaf of SealsOfCommand.cpp.
 *
 * The talent adds a weapon-percent strike (20424, 7% of the weapon's damage as Holy damage) to every strike of Seal
 * of Truth, Seal of Righteousness and Seal of Justice, and makes Seal of Righteousness hit every enemy within melee
 * range. The strikes are cast by the seals' own on-proc rows (SealOfTruth.cpp, SealOfJustice.cpp,
 * SealOfRighteousness.cpp, through Paladin::StrikeSealsOfCommand) at the one victim, and for the area strike of Seal of
 * Righteousness (101423) by the after-hit row of SealOfRighteousness.cpp at each enemy it hits, so a seal's judgement
 * strikes too and Seal of Insight never does. The talent's own aura (a proc-trigger-spell aura of 20424 on the class
 * mask [8,0,0], and a dummy) casts nothing itself: SealsOfCommand.cpp registers an on-proc row on 85126 that fails
 * the proc of every effect, so that the aura's own trigger never casts a second strike beside the seals'. The mask is
 * no seal's or attack's: in the 15595 data word 0 bit 3 of family 10 is held by Retribution Aura (7294), Battle Aura
 * (41106) and the Retribution Aura overflow (63531) alone, whose damage shield starts no proc, so the row is a
 * safeguard.
 */

namespace Paladin
{
    /// Registers Seals of Command's on-proc row on `registry`; answers 1, the rows registered.
    uint32 RegisterSealsOfCommand(SpellHandlerRegistry& registry);
}

#endif
