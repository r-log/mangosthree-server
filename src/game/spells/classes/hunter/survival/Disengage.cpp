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
 * @file Disengage.cpp
 * @brief The dummy effect of the creature spells named Disengage.
 */

#include "spells/classes/hunter/survival/Disengage.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/handlers/SpellEffectDummyHandlers.h"

namespace
{
    uint32 const DISENGAGE_57635 = 57635;
    uint32 const DISENGAGE_61507 = 61507;

    /// The caster casts the leap on a living unit target; the family's later steps still run.
    SpellHandlerOutcome<void> Leap(SpellEffectDummyHunterContext& ctx)
    {
        if (!ctx.unitTarget || !ctx.unitTarget->IsAlive())
        {
            return SpellHandlerOutcome<void>::Return();
        }
        // The row is keyed by the two ids alone, so the dummy effect's spell is one of them.
        ctx.m_caster->CastSpell(ctx.unitTarget, Hunter::DisengageLeapOf(ctx.effect->SpellID), true);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::DisengageLeapOf(uint32 spellId)
{
    return spellId == DISENGAGE_57635 ? 57636 : spellId == DISENGAGE_61507 ? 61508 : 0;
}

uint32 Hunter::RegisterDisengage(SpellHandlerRegistry& registry)
{
    static Row<SpellEffectDummyHunterSite> const rows[] =
    {
        { DISENGAGE_57635, &Leap },
        { DISENGAGE_61507, &Leap },
    };
    return RegisterRows(registry, rows);
}
