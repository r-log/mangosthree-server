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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_RESILIENTINFECTION_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_RESILIENTINFECTION_H

#include "spells/classes/deathknight/DeathKnight.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/UnitDefines.h"

struct AuraRemoveContext;

/**
 * @file ResilientInfection.h
 * @brief Resilient Infection: the ids, leaf and rows of ResilientInfection.cpp.
 *
 * When a unit hostile to the death knight dispels his Frost Fever or Blood Plague, a Frost or an Unholy rune of his
 * becomes ready, at the rank's chance (81338 half of the time, 81339 always), each disease on its own. The victim's
 * own dispel counts. He casts 90721 for it, which readies a rune of that type: a place that holds a death rune is not
 * readied. The Frost Fever half is called by the file that owns its removal (BrittleBones.cpp).
 */

namespace DeathKnight
{
    /// Registers Blood Plague's removal row; answers 1.
    uint32 RegisterResilientInfection(SpellHandlerRegistry& registry);

    /// Whether a disease taken off in `mode` by a unit that is `hostile` to its death knight is answered.
    bool DispelAnswers(AuraRemoveMode mode, bool hostile);
    /// The answer to the removal of a disease of the death knight: a rune of type `rune` is readied, at his rank's
    /// chance, when a hostile unit dispelled it.
    void AnswerDispel(AuraRemoveContext& ctx, RuneType rune);

    uint32 const RESILIENT_INFECTION_RANK_1 = 81338;
    uint32 const RESILIENT_INFECTION_RANK_2 = 81339;
    uint32 const RESILIENT_INFECTION_RUNE = 90721;         ///< effect 0 readies Frost, effect 1 Unholy
    uint32 const RESILIENT_INFECTION_DISEASE = 55078;      ///< Blood Plague
}

#endif
