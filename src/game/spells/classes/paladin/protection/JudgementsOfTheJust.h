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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_JUDGEMENTSOFTHEJUST_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_JUDGEMENTSOFTHEJUST_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file JudgementsOfTheJust.h
 * @brief Judgements of the Just (53695 and 53696, Protection): the leaves of JudgementsOfTheJust.cpp.
 *
 * The talent's text reads "Your Judgement also slows the target's melee and ranged attack speed". Its first effect is
 * a flat modifier of the slow 68055 (-10 or -20 percent), its second lengthens the seals' judgements. 68055 holds no
 * amount of its own in the data, so the talent's modifier gives the slow and the cast carries no custom amount. The
 * talent procs from a Judgement that landed, once for the cast, and from nothing else: not from the seal's own
 * judgement (20187, 31804, 54158) and not from the cast-end event of the Judgement. The check row says so, and with
 * no row in the database the check decides alone; the proc row casts the slow at the Judgement's target.
 */

namespace Paladin
{
    /// Registers the check-proc and on-proc rows of both ranks on `registry`; answers 4, the rows registered.
    uint32 RegisterJudgementsOfTheJust(SpellHandlerRegistry& registry);

    /// Whether an event is the Judgement's own landed hit, which the talent procs from: `procSpell` is Judgement
    /// (20271) and `procEx` holds a normal or a critical hit, which only a target that was not missed gives. The
    /// cast-end event and the judgements of the seals are none.
    bool JudgementsOfTheJustProcs(uint32 procSpell, uint32 procEx);
}

#endif
