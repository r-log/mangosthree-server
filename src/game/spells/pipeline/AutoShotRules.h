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

#ifndef MANGOSSERVER_SPELLS_PIPELINE_AUTOSHOTRULES_H
#define MANGOSSERVER_SPELLS_PIPELINE_AUTOSHOTRULES_H

#include "Platform/Define.h"

struct SpellEntry;

/**
 * @file AutoShotRules.h
 * @brief What a cast does to the caster's Auto Shot: whether Auto Shot waits for it and whether it turns it off.
 */

namespace Spells
{
    /// The cast time of the spell's SpellCastTimes row in ms, with nothing the server adds and no haste; 0 without one.
    uint32 ClientCastTime(SpellEntry const& spell);

    /// A ranged shot with a cast time, not marked SPELL_ATTR_EX2_KEEPS_RANGED_TIMER: Auto Shot waits for its cast and
    /// starts a new swing when it goes off (the cast Aimed Shot 19434).
    bool HoldsAutoShot(SpellEntry const& spell, uint32 baseCastTime);

    /// Whether an untriggered cast of `spell` turns the caster's Auto Shot off: SPELL_ATTR_STOP_ATTACK_TARGET.
    bool TurnsAutoShotOff(SpellEntry const& spell, bool triggered);
}

#endif
