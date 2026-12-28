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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PRIEST_SHADOWFIEND_H
#define MANGOSSERVER_SPELLS_CLASSES_PRIEST_SHADOWFIEND_H

#include "spells/classes/priest/Priest.h"

/**
 * @file Shadowfiend.h
 * @brief The Shadowfiend's scaling passive: the fiend takes its priest's crit, not his haste.
 *
 * Shadowfiend.cpp registers two rows. After the cast of Shadowfiend (34433), the fiend casts at itself Priest Pet
 * Scaling 05 (89962) and Avoidance (65220, the client's text: "Damage taken by area of effect attacks is reduced"). At the aura-amount hook of 89962, effect 0 (the chance to crit) takes its priest's shadow spell
 * crit as a whole percent and effect 1 (spell penetration) his own; effect 2 keeps the data's +33 crit damage. The
 * passive holds no haste effect, so the fiend's swings keep their 1500 ms.
 */

namespace Priest
{
    /// Registers the Shadowfiend's rows on `registry`; answers 2, the rows registered.
    uint32 RegisterShadowfiend(SpellHandlerRegistry& registry);
}

#endif
