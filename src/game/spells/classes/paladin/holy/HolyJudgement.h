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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_HOLYJUDGEMENT_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_HOLYJUDGEMENT_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file HolyJudgement.h
 * @brief The two Holy talents that answer a Judgement, Enlightened Judgements (53556, 53557) and Judgements of the
 * Pure (53671, 53673, 54151): the leaf of HolyJudgement.cpp.
 *
 * Enlightened Judgements heals the paladin (87188, 87189) and Judgements of the Pure gives him haste (53655, 53656,
 * 53657) "when you Judge". Each talent's aura is a proc trigger on the paladin's successful spell hits, and the
 * Judgement (20271) is followed by the damage spell of his seal (54158, 31804 or 20187), which starts procs of its own:
 * the engine hands the talent both events. HolyJudgement.cpp registers one
 * check-proc row on the five ranks that accepts the event of the Judgement itself when it hit and refuses every other:
 * one heal and one haste for each Judgement that lands, none for a miss. The talents' auras stay the trigger, so the
 * heal and the haste keep their triggered-by link and the cast starts no other procs.
 */

namespace Paladin
{
    /// Registers the check-proc rows of the five ranks on `registry`; answers 5, the rows registered.
    uint32 RegisterHolyJudgement(SpellHandlerRegistry& registry);

    /// Whether a spell hit of the paladin is a Judgement that landed: `procSpell` is 20271 and `hit` (a normal or a
    /// critical hit). False for the seals' damage spells (54158, 31804, 20187), for any other spell and for 0.
    bool JudgementLanded(uint32 procSpell, bool hit);
}

#endif
