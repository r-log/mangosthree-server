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

/**
 * @file Gouge.cpp
 * @brief Gouge: the target must face the rogue, unless he has Glyph of Gouge.
 */

#include "spells/classes/rogue/combat/Gouge.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const GOUGE = 1776;
    uint32 const GLYPH_OF_GOUGE = 56809;

    /// The core's own facing test reads an attribute word that Gouge does not have (the creature Gouges do).
    SpellHandlerOutcome<SpellCastResult> GougeCheck(CheckCastContext& ctx)
    {
        if (ctx.target && !ctx.caster.Auras().HasAura(GLYPH_OF_GOUGE) &&
            !ctx.target->Where().HasInArc(ctx.caster.Where(), M_PI_F))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_NOT_INFRONT);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }
}

uint32 Rogue::RegisterGouge(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckCastHook>(registry, GOUGE, &GougeCheck) ? 1 : 0;
}
