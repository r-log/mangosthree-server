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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_SHIELDOFTHERIGHTEOUS_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_SHIELDOFTHERIGHTEOUS_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file ShieldOfTheRighteous.h
 * @brief Shield of the Righteous (53600, Protection): the leaves of ShieldOfTheRighteous.cpp.
 *
 * The spell's one effect is a Holy damage effect whose text reads "$m1-1", "$m1*3-3" and "$m1*6-6" for 1, 2 and 3
 * Holy Power spent (609, 1827 and 3654 at level 85; the attack-power share rides along). An effect-value row writes the
 * Holy Power the cast spent into the cast's word, a damage-done row multiplies the done total by the count's factor
 * (the engine ends the damage in (value + done bonus) x done multiplier, so the factor covers the attack-power share),
 * and a launch row takes the caster's Divine Purpose off as the cast goes off, which made it free and counted as 3.
 */

namespace Paladin
{
    /// Registers Shield of the Righteous's effect-value, damage-done and launch rows (all on 53600) on `registry`;
    /// answers 3, the rows registered.
    uint32 RegisterShieldOfTheRighteous(SpellHandlerRegistry& registry);

    /// The multiple of its damage Shield of the Righteous deals after spending `usedHolyPower`: 1, 3 or 6 for 1, 2 or
    /// 3 (the spell text's $m1-1, $m1*3-3, $m1*6-6). Any other count, which a read outside a cast reports, gives 1.
    float ShieldOfTheRighteousMultiplier(int32 usedHolyPower);
}

#endif
