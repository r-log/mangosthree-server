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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_GUARDIANOFANCIENTKINGS_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_GUARDIANOFANCIENTKINGS_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file GuardianOfAncientKings.h
 * @brief Guardian of Ancient Kings (86150): the leaves of GuardianOfAncientKings.cpp.
 *
 * GuardianOfAncientKings.cpp registers a cast-check row and a dummy-effect row on 86150. The spell's own effect is a
 * dummy and its client text keys the three forms on the first primary spell of each talent tree: "$?s20473[...]" is
 * Holy's (Holy Shock), "$?s31935[...]" Protection's (Avenger's Shield) and "$?s85256[...]" Retribution's (Templar's
 * Verdict), with "Select a talent specialization in order to activate Guardian of Ancient Kings" for a paladin who
 * knows none; the primary tree choice teaches that spell. The cast is refused for a paladin who knows none of the
 * three, and the dummy effect casts the form of his tree at him, triggered: the Guardian of the Holy tree (86669), of
 * the Protection tree (86659) or of the Retribution tree (86698), each a summon with the aura that keeps its text.
 * What each form does after the summon is the spec ledgers' (CW27).
 */

namespace Paladin
{
    /// Registers Guardian of Ancient Kings' cast-check and dummy-effect rows on `registry`; answers 2, the rows
    /// registered.
    uint32 RegisterGuardianOfAncientKings(SpellHandlerRegistry& registry);

    /// The first primary spell of the three trees, which the primary tree choice teaches.
    inline constexpr uint32 HOLY_SHOCK = 20473;
    inline constexpr uint32 AVENGERS_SHIELD = 31935;
    inline constexpr uint32 TEMPLARS_VERDICT = 85256;

    /// The forms of Guardian of Ancient Kings, by the tree they serve.
    inline constexpr uint32 GUARDIAN_HOLY = 86669;
    inline constexpr uint32 GUARDIAN_PROTECTION = 86659;
    inline constexpr uint32 GUARDIAN_RETRIBUTION = 86698;

    /// The form of Guardian of Ancient Kings a paladin casts, given whether he knows Holy Shock, Avenger's Shield and
    /// Templar's Verdict: Holy's (86669) when he knows the first, else Protection's (86659) when he knows the second,
    /// else Retribution's (86698) when he knows the third; 0 when he knows none (the cast is refused).
    uint32 GuardianOfAncientKingsForm(bool knowsHolyShock, bool knowsAvengersShield, bool knowsTemplarsVerdict);
}

#endif
