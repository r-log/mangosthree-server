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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_PROTECTOROFTHEINNOCENT_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_PROTECTOROFTHEINNOCENT_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file ProtectorOfTheInnocent.h
 * @brief Protector of the Innocent (20138, 20139 and 20140, the Holy talent): the leaves of
 * ProtectorOfTheInnocent.cpp.
 *
 * The client's text: "Casting a targeted heal on any target, except yourself, also heals you for ..." (94286, 94288
 * and 94289 by rank). Each rank holds a proc trigger of its heal on the paladin's successful heals (flag 0x4000, chance
 * 100) and no class mask, so the engine would hand it every heal, the ticks of a heal over time and the copies of
 * Beacon of Light. ProtectorOfTheInnocent.cpp registers a check-proc row on the three ranks that keeps the events the
 * talent's text names: one direct heal on another unit that lands (a miss, the cast end of the heal and a tick are not
 * one). Flash of Light, Holy Light, Divine Light, Holy Shock's heal, Word of Glory, Lay on Hands and Holy Radiance on
 * the unit it names count; Light of Dawn, Beacon's copies and Holy Radiance's pulses do not. An overheal counts: the
 * text names the cast and not its amount. The talent's aura stays the trigger of the heal, so the heal keeps its
 * triggered-by link, and the heal (94289) names the caster as its own target. The mastery's refusal of this heal is
 * IlluminatedHealing.cpp's.
 */

namespace Paladin
{
    /// Registers the check-proc rows of Protector of the Innocent's three ranks on `registry`; answers 3, the rows
    /// registered.
    uint32 RegisterProtectorOfTheInnocent(SpellHandlerRegistry& registry);

    /// Whether a heal event of the paladin gives him Protector of the Innocent's heal: `procSpell` is the spell that
    /// healed, `onOther` is true when the unit it healed is not the paladin himself, `hit` when the heal landed (a
    /// normal or a critical hit), `periodic` when the event is a tick of a heal over time, `named` (read for Holy
    /// Radiance alone) when the unit healed is the one the cast named, the only one that takes the cast's periodic
    /// effect. True for Holy Light (635), Flash of Light (19750), Divine Light (82326), Holy Shock's heal (25914), Word
    /// of Glory (85673), Lay on Hands (633) and Holy Radiance (82327) with `named`; false for every other spell and for
    /// 0, and whenever `onOther` or `hit` is false or `periodic` is true.
    bool ProtectorAnswers(uint32 procSpell, bool onOther, bool hit, bool periodic, bool named);
}

#endif
