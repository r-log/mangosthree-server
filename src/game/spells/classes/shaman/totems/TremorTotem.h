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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_TREMORTOTEM_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_TREMORTOTEM_H

#include "spells/classes/shaman/Shaman.h"
#include "data/dbc/DBCEnums.h"

/**
 * @file TremorTotem.h
 * @brief Tremor Totem's pulse (8146): the number of holders each of its three dispels takes: the leaves of
 * TremorTotem.cpp.
 *
 * Tremor Totem Passive (8145) triggers Tremor Totem Effect (8146) every second at the party and raid members within 30
 * yards. 8146 holds three dispel-mechanic effects, Charm (effect 0), Fear (effect 1) and Sleep (effect 2), each of value
 * 1, which Spell::EffectDispelMechanic reads as the number of holders it takes: one fear, one charm and one sleep a
 * pulse. The client's text of Tremor Totem (8143) says the totem removes "Fear, Charm and Sleep effects" and no text
 * names one effect a pulse; the retail count is not measured, and by the wording of Earthen Power ("all snare
 * effects") "every holder" is the reading (web answer A4, medium-low). TremorTotem.cpp registers an effect-value row on
 * 8146 that makes each of the three effects take every holder with its mechanic.
 */

namespace Shaman
{
    /// Registers Tremor Totem's effect-value row on `registry`; answers 1, the rows registered.
    uint32 RegisterTremorTotem(SpellHandlerRegistry& registry);

    /// The number of holders effect `effIndex` of Tremor Totem Effect (8146) takes: every holder (INT32_MAX) for each of
    /// its three effects; `value` (the effect's own) for any other index.
    int32 TremorDispelCount(SpellEffectIndex effIndex, int32 value);
}

#endif
