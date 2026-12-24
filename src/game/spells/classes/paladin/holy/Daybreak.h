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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_DAYBREAK_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_DAYBREAK_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file Daybreak.h
 * @brief Daybreak (88820 and 88821, the Holy talent), its aura (88819) and the leaf of Daybreak.cpp.
 *
 * The client's text: "Your Flash of Light, Holy Light and Divine Light have a chance to make your next Holy Shock not
 * trigger a cooldown." The talent's two ranks are proc auras (aura 42, 10 and 20 percent) that cast 88819 on the
 * paladin: an aura of 12 s whose one effect lowers the cooldown of the spells it names by 100 percent (aura 108, misc
 * 11). The gain is the database's: spell_proc_event rows give the two ranks the heals that can start it (Flash of
 * Light, Holy Light and Divine Light), which the client's own mask does not. The spend is the script's: the cast of
 * Holy Shock works out its cooldown with the aura's -100 percent on it, and HolyShock.cpp's after-cast row calls
 * SpendDaybreak, which takes the aura off, so the Holy Shock after it starts a cooldown again. A cooldown that is
 * already running is not cleared by the gain.
 */

namespace Paladin
{
    /// Daybreak's aura: the next Holy Shock starts no cooldown.
    inline constexpr uint32 DAYBREAK_AURA = 88819;

    /// Registers Daybreak's rows on `registry`; answers 0, the rows registered: the gain is the database's, and the
    /// spend is called by Holy Shock's after-cast row.
    uint32 RegisterDaybreak(SpellHandlerRegistry& registry);

    /// The after-cast body of Holy Shock for Daybreak: the caster loses 88819 if he holds it, whether the Holy Shock
    /// healed or hurt.
    void SpendDaybreak(AfterCastContext& ctx);
}

#endif
