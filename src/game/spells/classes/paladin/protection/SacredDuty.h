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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_SACREDDUTY_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_SACREDDUTY_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file SacredDuty.h
 * @brief Sacred Duty (53709 and 53710, Protection): the leaves of SacredDuty.cpp.
 *
 * The talent's text reads "Your Judgement and Avenger's Shield have a 25% chance (50% at rank 2) to make your next
 * Shield of the Righteous a guaranteed critical strike". Each rank is a proc trigger of 85433, the buff: a flat
 * modifier of +100 percent critical chance on Shield of the Righteous (53600), one charge, 10 s. Two check rows decide
 * what counts. The talent's: a landed Judgement rolls the chance once, and Avenger's Shield once for each enemy it
 * hits (each target's hit is an event of its own). The buff's: its charge goes with a Shield of the Righteous that
 * landed, after the critical strike was decided, and not with one that missed, was dodged or parried, or with the cast
 * end. With no row in the database for either, each check decides alone, and the client's trigger follows by itself.
 */

namespace Paladin
{
    /// Registers the check-proc rows of both ranks and of the buff on `registry`; answers 3, the rows registered.
    uint32 RegisterSacredDuty(SpellHandlerRegistry& registry);

    /// Whether an event is a hit the talent rolls from: `procSpell` is Judgement (20271) or Avenger's Shield (31935)
    /// and `procEx` holds a normal or a critical hit, which only a target that was not missed gives. The cast-end
    /// event is none.
    bool SacredDutyRolls(uint32 procSpell, uint32 procEx);

    /// Whether an event takes the charge of the buff: `procSpell` is Shield of the Righteous (53600) and `procEx`
    /// holds a normal or a critical hit. A miss, a dodge, a parry and the cast end are none.
    bool SacredDutyChargeGoes(uint32 procSpell, uint32 procEx);
}

#endif
