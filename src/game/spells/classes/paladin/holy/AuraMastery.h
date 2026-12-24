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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_AURAMASTERY_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_AURAMASTERY_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file AuraMastery.h
 * @brief The paladin's auras and Aura Mastery: the leaves of AuraMastery.cpp.
 *
 * AuraMastery.cpp registers an aura-apply row and an aura-remove row on each of the five paladin auras (Devotion Aura
 * 465, Retribution Aura 7294, Concentration Aura 19746, Resistance Aura 19891 and Crusader Aura 32223) and on Aura
 * Mastery (31821). A paladin aura, when the paladin puts it on himself, casts three placeholders at himself for the
 * talents' spell modifiers to reach the aura's area through (Retribution Aura's overflow 63531, whose second effect
 * carries Communion's 3 percent damage, Improved Concentration Aura 63510 and Improved Devotion Aura 63514), and the
 * aura's removal takes them off. Aura Mastery makes Concentration Aura's raid immune to silence and interrupt for the
 * 6 seconds it lasts: while both are on the paladin, the aura 64364 is on him, a raid area aura of 40 yards whose three
 * effects are a pushback reduction and the immunity to the mechanics 26 (interrupt) and 9 (silence). 64364 has no
 * duration of its own and follows the two: it goes when Aura Mastery ends or when Concentration Aura is taken off, and
 * it comes again when Concentration Aura is put back on inside the 6 seconds.
 */

namespace Paladin
{
    /// The five paladin auras, one at a time on a paladin: Devotion Aura, Retribution Aura, Concentration Aura,
    /// Resistance Aura and Crusader Aura.
    inline constexpr uint32 PALADIN_AURAS[] = { 465, 7294, 19746, 19891, 32223 };

    /// Concentration Aura, and Aura Mastery whose 6 seconds make its raid immune to silence and interrupt.
    inline constexpr uint32 CONCENTRATION_AURA = 19746;
    inline constexpr uint32 AURA_MASTERY = 31821;

    /// The raid area aura of 40 yards the pair makes: pushback reduction and the immunity to interrupt (mechanic 26) and
    /// silence (mechanic 9).
    inline constexpr uint32 AURA_MASTERY_IMMUNITY = 64364;

    /// The placeholders a paladin aura casts at its paladin, in the order they are cast: Retribution Aura Overflow,
    /// Improved Concentration Aura and Improved Devotion Aura.
    inline constexpr uint32 AURA_OVERFLOWS[] = { 63531, 63510, 63514 };

    /// Registers the rows of the five auras (apply and remove each, 10) and of Aura Mastery (apply and remove, 2) on
    /// `registry`; answers 12, the rows registered.
    uint32 RegisterAuraMastery(SpellHandlerRegistry& registry);

    /// Whether the immunity aura is on its paladin: Aura Mastery and Concentration Aura are both up.
    bool AuraMasteryImmunityHolds(bool auraMasteryUp, bool concentrationAuraUp);
}

#endif
