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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_SUMMONFIREELEMENTAL_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_SUMMONFIREELEMENTAL_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file SummonFireElemental.h
 * @brief Fire Elemental Totem (2894) calls the Greater Fire Elemental: the leaves of SummonFireElemental.cpp.
 *
 * The totem spell summons the totem (creature 15439) and nothing else; the Greater Fire Elemental (creature 15438) is
 * made by 32982 (effect 2: summon, summon properties 61, a guardian, 180 s), which the client's data gives no caster. The
 * shaman casts it himself, at himself and triggered, at the end of his totem spell's cast: DoSummonGuardian makes the
 * guardian its caster's (its owner, its creator, a guardian of his), so the elemental is the shaman's, with his hit
 * snapshot, his kill credit and his threat, and no rule of the engine hands a totem's summon to its owner. The totem's
 * own creature_template_spells row (3.3.5's spell 8985, which summoned a level 35 elemental) is gone (DB-SW1). 32982's
 * first effect triggers 32186, which the client's data lacks: each summon logs an unknown-spell line, as the totem's
 * old summon did. The elemental stays with the totem and leaves with it (FireElemental.h).
 */

namespace Shaman
{
    /// Fire Elemental Totem: 120 s, a 600 s cooldown; effect 0 summons creature 15439 in the fire slot.
    uint32 const FIRE_ELEMENTAL_TOTEM_SPELL = 2894;

    /// The summon of the Greater Fire Elemental: creature 15438, for 180 s.
    uint32 const SUMMON_FIRE_ELEMENTAL_SPELL = 32982;

    /// Registers the after-cast row of Fire Elemental Totem (2894) on `registry`: the shaman casts 32982 at himself,
    /// triggered. Answers 1, the rows registered.
    uint32 RegisterSummonFireElemental(SpellHandlerRegistry& registry);
}

#endif
