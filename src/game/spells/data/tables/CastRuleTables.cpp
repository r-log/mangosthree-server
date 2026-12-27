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

#include "spells/data/tables/CastRuleTables.h"
#include "spells/data/tables/TableSupport.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/SharedDefines.h"

namespace
{
    /// The overload spells: zero-cost triggered copies of a spell that carry its cast time, which the triggering
    /// spell has already spent, or whose scaling row repeats the copied spell's cast time. 54114 is such a copy of
    /// Revive Pet for Heart of the Phoenix, which returns the pet at once.
    constexpr uint32 OVERLOAD_SPELLS[] =
    {
        45284,  // Lightning Bolt overload
        45297,  // Chain Lightning overload
        54114,  // Heart of the Phoenix's revive
        77451,  // Lava Burst overload
        88148,  // Flamestrike, the free one
    };

    static_assert(SortedBySpellId(OVERLOAD_SPELLS), "overload ids are sorted, each once");

    /// Run Speed Marker: the hidden aura a speed buff's aura restrictions row excludes its caster on.
    constexpr uint32 SPEED_BUFF_MARKER = 96223;

    /// The speed buffs that carry the marker though the client's data gives them no restrictions row naming it: Body
    /// and Soul's second rank (65081), whose every holder takes 96223 with it in the retail capture, 11 of 11.
    constexpr uint32 MARKER_CARRIERS_WITHOUT_A_ROW[] =
    {
        65081,  // Body and Soul, rank 2
    };
}

bool IsOverloadIgnoringCastTime(uint32 spellId)
{
    return Holds(OVERLOAD_SPELLS, spellId);
}

bool Spells::InterruptStopsCast(uint32 preventionType, uint32 attributesEx7)
{
    return (preventionType & SPELL_PREVENTION_TYPE_SILENCE) != 0 || (attributesEx7 & SPELL_ATTR_EX7_UNK13) != 0;
}

uint32 SpeedBuffMarker()
{
    return SPEED_BUFF_MARKER;
}

bool CarriesSpeedBuffMarker(SpellEntry const& spell)
{
    if (Holds(MARKER_CARRIERS_WITHOUT_A_ROW, spell.ID))
    {
        return true;
    }
    SpellAuraRestrictionsEntry const* restrictions = spell.GetSpellAuraRestrictions();
    return restrictions && restrictions->ExcludeCasterAuraSpell == SPEED_BUFF_MARKER;
}
