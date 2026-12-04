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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_FEEDBACK_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_FEEDBACK_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file Feedback.h
 * @brief Feedback (86183, 86184, 86185): the Elemental Mastery cooldown a Lightning Bolt or Chain Lightning cut: the
 * leaves of Feedback.cpp.
 *
 * The talent's text: "Your Lightning Bolt and Chain Lightning spells reduce the remaining cooldown on your Elemental
 * Mastery ability by 1 (2, 3) sec." Each rank is a dummy aura whose first effect holds the cut, minus 1000, 2000 or 3000
 * in the client's data. Feedback.cpp registers an after-cast row on Lightning Bolt (403) and Chain Lightning (421): a
 * cast takes the held rank's cut off Elemental Mastery's (16166) running cooldown, once for the cast, not for each target
 * a Chain Lightning hits.
 */

namespace Shaman
{
    /// Registers the after-cast row of Lightning Bolt (403) and of Chain Lightning (421) on `registry`; answers 2, the
    /// rows registered.
    uint32 RegisterFeedback(SpellHandlerRegistry& registry);

    /// The milliseconds of cut for the ranks a shaman holds: that of the third (`r3`), else the second (`r2`), else the
    /// first (`r1`), else 0. Each rank's points are its own first effect from the client's data, a negative number of
    /// milliseconds (`points1`, `points2`, `points3`); a rank whose points are not negative cuts nothing.
    uint32 FeedbackCut(bool r1, bool r2, bool r3, int32 points1, int32 points2, int32 points3);
}

#endif
