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

#include "spells/classes/shared/ResistanceBuffs.h"
#include "entities/unit/Unit.h"
#include "spells/handlers/SpellEffectDummyHandlers.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <iterator>

namespace
{
    /// The level the client's text counts at a flat rate up to, and the step it adds above it: the text of Resistance
    /// Aura (19891) reads $cond($lte($PL,70),$PL,$cond($lte($PL,80),$PL+($PL-70)*5,$PL+($PL-70)*5+($PL-80)*7)).
    uint32 const FIRST_STEP_LEVEL = 70;
    uint32 const SECOND_STEP_LEVEL = 80;
    int32 const FIRST_STEP = 5;
    int32 const SECOND_STEP = 7;

    /// Mark of the Wild as cast: its dummy effect casts the single-target or the raid-wide aura (RaidBuffEffect).
    uint32 const MARK_OF_THE_WILD_CAST = 1126;

    /// The spells whose resistance effect the formula sets, by spell id: Elemental Resistance (8185), Resistance Aura
    /// (19891), Aspect of the Wild (20043), Mark of the Wild (79060 the single, 79061 the raid), Blessing of Kings
    /// (79062, 79063), Shadow Protection (79106, 79107) and Embrace of the Shale Spider (90363). The effect is the one
    /// the 15595 data gives aura 143; the five halved print the formula over two in their text.
    Shared::ResistanceBuffRow const ROWS[] =
    {
        { 8185,  EFFECT_INDEX_0, false },
        { 19891, EFFECT_INDEX_0, false },
        { 20043, EFFECT_INDEX_0, false },
        { 79060, EFFECT_INDEX_1, true },
        { 79061, EFFECT_INDEX_1, true },
        { 79062, EFFECT_INDEX_1, true },
        { 79063, EFFECT_INDEX_1, true },
        { 79106, EFFECT_INDEX_0, false },
        { 79107, EFFECT_INDEX_0, false },
        { 90363, EFFECT_INDEX_1, true },
    };

    /// Every spell of ROWS: the resistance effect's amount is the formula at the lower of the caster's and the buffed
    /// unit's level (halved for a Blessing of Kings, a Mark of the Wild and an Embrace of the Shale Spider); any other
    /// effect, and an aura with no caster, keeps the amount the data gives.
    SpellHandlerOutcome<void> ResistanceBuffValue(AuraAmountContext& ctx)
    {
        Shared::ResistanceBuffRow const* row = Shared::FindResistanceBuff(ctx.spell.ID);
        if (row && ctx.caster && ctx.effIndex == row->effect)
        {
            uint32 const level = std::min(ctx.caster->getLevel(), ctx.target.getLevel());
            ctx.amount = Shared::ResistanceBuffAmount(level, row->halved);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shared::RegisterResistanceBuffs(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<DummyEffectHook>(registry, MARK_OF_THE_WILD_CAST, &RaidBuffEffect) ? 1 : 0;
    for (ResistanceBuffRow const& row : ROWS)
    {
        rows += RegisterScript<AuraAmountHook>(registry, row.spellId, &ResistanceBuffValue) ? 1 : 0;
    }
    return rows;
}

Shared::ResistanceBuffRow const* Shared::FindResistanceBuff(uint32 spellId)
{
    ResistanceBuffRow const* const end = std::end(ROWS);
    ResistanceBuffRow const* const row =
        std::find_if(std::begin(ROWS), end, [spellId](ResistanceBuffRow const& r) { return r.spellId == spellId; });
    return row != end ? row : NULL;
}

int32 Shared::ResistanceBuffAmount(uint32 level, bool halved)
{
    int32 amount = int32(level);
    if (level > FIRST_STEP_LEVEL)
    {
        amount += int32(level - FIRST_STEP_LEVEL) * FIRST_STEP;
    }
    if (level > SECOND_STEP_LEVEL)
    {
        amount += int32(level - SECOND_STEP_LEVEL) * SECOND_STEP;
    }
    return halved ? amount / 2 : amount;
}
