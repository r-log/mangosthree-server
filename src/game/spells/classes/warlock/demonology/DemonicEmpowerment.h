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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DEMONICEMPOWERMENT_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DEMONICEMPOWERMENT_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file DemonicEmpowerment.h
 * @brief Demonic Empowerment (47193): the leaf of DemonicEmpowerment.cpp.
 *
 * The spell's one effect is a script effect on the warlock's demon (the target is the pet), and the buff a demon takes
 * is a spell of its own: the Imp's heals it, the Felhunter's dispels, the Voidwalker's gives health and threat, the
 * Succubus' is invisibility and the Felguard's is immunity to two mechanics (the client's data: 54444, 54509, 54443,
 * 54435 and 54508). DemonicEmpowerment.cpp registers the dummy-effect row of 47193: the demon casts its buff at itself,
 * triggered; a creature that is none of the five demons gets nothing.
 */

namespace Warlock
{
    /// Registers Demonic Empowerment's row on `registry`: the dummy-effect row of 47193; answers 1, the rows registered.
    uint32 RegisterDemonicEmpowerment(SpellHandlerRegistry& registry);

    /// The buff of the demon whose creature entry is `demonEntry`: 54444 for the Imp (416), 54509 for the Felhunter (417),
    /// 54443 for the Voidwalker (1860), 54435 for the Succubus (1863) and 54508 for the Felguard (17252); 0 for any other
    /// entry.
    uint32 DemonicEmpowermentBuff(uint32 demonEntry);
}

#endif
