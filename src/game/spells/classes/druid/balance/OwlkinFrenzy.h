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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_OWLKINFRENZY_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_OWLKINFRENZY_H

#include "spells/classes/druid/Druid.h"

/**
 * @file OwlkinFrenzy.h
 * @brief Owlkin Frenzy (48389, 48392, 48393): what OwlkinFrenzy.cpp registers and its leaf.
 *
 * A direct hit against the druid in Moonkin Form, of any spell or swing, has the talent's chance to start the Frenzy
 * (48391). The talent's own class mask is a mage's in the client data, so the script answers for the event.
 */

namespace Druid
{
    /// Registers the three ranks' check-proc rows on `registry`; answers 3, the rows registered.
    uint32 RegisterOwlkinFrenzy(SpellHandlerRegistry& registry);

    /// Whether a hit that dealt `damage` and had `absorbed` taken by his absorbs starts the Frenzy of a druid who is in
    /// Moonkin Form when `moonkin`.
    bool StartsFrenzy(bool moonkin, uint32 damage, uint32 absorbed);
}

#endif
