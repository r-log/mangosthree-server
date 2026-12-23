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

/// Tests of the interrupt rule (Spells::InterruptStopsCast), the 4.3.4 client's own test: a cast is stopped when its
/// prevention type is silence or it holds attribute Ex7 0x2000, and no interrupt flag of the spell is read. Scenario 1672
/// runs Wind Shear at creature casts.

#include "support/TestHarness.h"
#include "data/dbc/SharedDefines.h"
#include "spells/data/tables/CastRuleTables.h"

namespace
{
    /// A cast as the client data holds it: its interrupt flags (kept to show they decide nothing), its prevention type and
    /// its Ex7 word.
    struct CastKind
    {
        char const* name;
        uint32 interruptFlags;
        uint32 preventionType;
        uint32 attributesEx7;
        bool stopped;
    };

    CastKind const KINDS[] =
    {
        { "Lizard Bolt (flags 0x9, silence)", 0x9, SPELL_PREVENTION_TYPE_SILENCE, 0, true },
        { "Spark (flags 15, silence)", 15, SPELL_PREVENTION_TYPE_SILENCE, 0, true },
        { "a flags-4 cast with silence", 4, SPELL_PREVENTION_TYPE_SILENCE, 0, true },
        { "a flagless cast with silence", 0, SPELL_PREVENTION_TYPE_SILENCE, 0, true },
        { "a cast of another prevention type, flags 15", 15, SPELL_PREVENTION_TYPE_PACIFY, 0, false },
        { "a cast of no prevention type, flags 0x9", 0x9, SPELL_PREVENTION_TYPE_NONE, 0, false },
        { "a cast of another prevention type holding Ex7 0x2000", 0, SPELL_PREVENTION_TYPE_PACIFY, 0x2000, true },
        { "a silence cast holding Ex7 0x2000", 0, SPELL_PREVENTION_TYPE_SILENCE, 0x2000, true },
        { "a cast holding other Ex7 bits only", 15, SPELL_PREVENTION_TYPE_NONE, 0xFFFFDFFF, false },
        { "a cast of silence and pacify prevention (3), flags 9", 0x9, SPELL_PREVENTION_TYPE_SILENCE | SPELL_PREVENTION_TYPE_PACIFY, 0, true },
        { "a cast of prevention 4 (no silence bit), flags 15", 15, 4, 0, false },
    };
}

TEST(ShamanWindShear_AnInterruptStopsACastBySilencePreventionAndNotByAFlag)
{
    for (CastKind const& kind : KINDS)
    {
        CHECK_EQ(Spells::InterruptStopsCast(kind.preventionType, kind.attributesEx7), kind.stopped);
    }
}
