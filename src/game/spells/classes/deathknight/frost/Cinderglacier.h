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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_CINDERGLACIER_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_CINDERGLACIER_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file Cinderglacier.h
 * @brief Cinderglacier: the ids and leaves of Cinderglacier.cpp.
 *
 * Rune of Cinderglacier procs the buff 53386: 20 percent more Frost and Shadow damage for the next 2 attacks that
 * deal such damage, so 2 charges. Which events may take a charge is the buff's `spell_proc_event` row (Frost and
 * Shadow, the client's class mask, no periodic event). Cinderglacier.cpp registers one check-proc row on the buff that
 * adds what the row cannot say: the event dealt damage. The mask also names Death Coil's cast, whose damage is a
 * second spell, and Chains of Ice, which deals damage only with its glyph. It does not name Blood Boil, which takes the
 * 20 percent and no charge.
 *
 * A cast that strikes several enemies is one attack: the hits of a Howling Blast leave the charges alone, so that every
 * enemy takes the 20 percent, and one charge goes after the cast (ChillOfTheGrave.cpp holds the spell's after-cast row
 * and calls SpendCinderglacierAfterCast).
 */

struct AfterCastContext;

namespace DeathKnight
{
    /// Registers the buff's check-proc row on `registry`; answers 1, the rows registered.
    uint32 RegisterCinderglacier(SpellHandlerRegistry& registry);

    /// The buff of the runeforge.
    uint32 const CINDERGLACIER_BUFF = 53386;

    /// Whether an event takes a charge: it dealt damage, `damage` landed or `absorbed` by the target.
    bool CinderglacierSpends(uint32 damage, uint32 absorbed);

    /// Whether the charge of a hit of `spellId` goes after the cast that made it: Howling Blast.
    bool CinderglacierSpendsAfterCast(uint32 spellId);

    /// The end of a cast: takes the caster's one charge when a hit of the cast was noted on his buff, the buff with the
    /// last one.
    void SpendCinderglacierAfterCast(AfterCastContext& ctx);
}

#endif
