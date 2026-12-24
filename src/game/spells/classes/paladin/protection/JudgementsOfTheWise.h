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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_JUDGEMENTSOFTHEWISE_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_JUDGEMENTSOFTHEWISE_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file JudgementsOfTheWise.h
 * @brief Judgements of the Wise (31878, Protection): the leaves of JudgementsOfTheWise.cpp.
 *
 * The talent's text reads "Your Judgement returns 15% of your base mana". The mana is 31930, a periodic energize of 3%
 * of the base mana a second for 10 s. The talent pays for a Judgement used, whether it landed or not: Judgement's
 * cast-end row calls Paladin::JudgementsOfTheWiseAfter before its test for a landed cast (the official 4.2.0 note
 * names this talent, "now procs on attempt rather than on strike"). The raid's Replenishment (57669) is Communion's
 * and not this talent's.
 */

namespace Paladin
{
    /// Judgements of the Wise has no row of its own: Judgement's cast-end row calls Paladin::JudgementsOfTheWiseAfter.
    /// Answers 0, the rows registered.
    uint32 RegisterJudgementsOfTheWise(SpellHandlerRegistry& registry);

    /// The cast-end body of a Judgement used, landed or not: with Judgements of the Wise (31878) on the caster, the
    /// caster casts 31930, the mana he regains over 10 s, at himself.
    void JudgementsOfTheWiseAfter(AfterCastContext& ctx);
}

#endif
