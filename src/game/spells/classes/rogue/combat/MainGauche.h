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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_MAINGAUCHE_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_MAINGAUCHE_H

#include "spells/classes/rogue/Rogue.h"

struct SpellEntry;

/**
 * @file MainGauche.h
 * @brief Main Gauche, the Combat mastery: the leaves of MainGauche.cpp.
 *
 * The 4.3.4 client's text of the mastery (76806) reads "Your main-hand attacks have a chance to grant you an attack
 * that deals damage equal to 100% of a main-hand attack". The chance is the first effect's bonus coefficient (2.0)
 * times the rogue's mastery points; the second effect's 200 is not read. MainGauche.cpp registers a check-proc and an
 * on-proc row of 76806 and an after-hit row of the strike (86392), which rolls the main hand's poison: an aura casts
 * it, so the client's enchantment is never asked for it.
 */

namespace Rogue
{
    /// Main Gauche, the mastery's aura.
    uint32 const MAIN_GAUCHE = 76806;

    /// The extra strike a proc casts.
    uint32 const MAIN_GAUCHE_STRIKE = 86392;

    /// Whether a landed event starts Main Gauche: a white main-hand swing (`spell` NULL), or an ability the client
    /// marks for the main hand (SPELL_ATTR_EX3_MAIN_HAND) that does not end the attack (Gouge: patch 4.3.0) and is not
    /// its own strike.
    bool StartsMainGauche(SpellEntry const* spell, bool offHand);

    /// The chance in percent: the coefficient times the mastery points; 0 without mastery.
    float MainGaucheChance(float coefficient, float masteryPoints);

    /// Registers the mastery's two rows and the strike's one on `registry`; answers 3, the rows registered.
    uint32 RegisterMainGauche(SpellHandlerRegistry& registry);
}

#endif
