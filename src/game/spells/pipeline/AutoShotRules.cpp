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

#include "spells/pipeline/AutoShotRules.h"

#include "data/dbc/DBCStores.h"

#include <algorithm>

uint32 Spells::ClientCastTime(SpellEntry const& spell)
{
    SpellCastTimesEntry const* row = sSpellCastTimesStore.LookupEntry(spell.CastingTimeIndex);
    // signed: rows 18 and 194 hold a time of -1000000
    return row ? uint32(std::max({ row->CastTime, row->MinCastTime, int32(0) })) : 0;
}

bool Spells::HoldsAutoShot(SpellEntry const& spell, uint32 baseCastTime)
{
    return baseCastTime > 0 && spell.HasAttribute(SPELL_ATTR_RANGED) &&
           !spell.HasAttribute(SPELL_ATTR_EX2_KEEPS_RANGED_TIMER);
}

bool Spells::TurnsAutoShotOff(SpellEntry const& spell, bool triggered)
{
    return !triggered && spell.HasAttribute(SPELL_ATTR_STOP_ATTACK_TARGET);
}
