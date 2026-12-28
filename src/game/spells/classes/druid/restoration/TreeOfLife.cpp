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

#include "spells/classes/druid/restoration/TreeOfLife.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    /// Lifebloom, and the one Tree of Life casts in its place.
    uint32 const LIFEBLOOM = 33763;
    uint32 const TREE_LIFEBLOOM = 94447;
    uint32 const LIFEBLOOMS[] = { LIFEBLOOM, TREE_LIFEBLOOM };

    /// The form's passives: 81097 (Regrowth and Entangling Roots instant, Wrath's damage) and 81098 (Wrath's cast
    /// time, and the Lifebloom cast in place of Lifebloom).
    uint32 const TREE_PASSIVES[] = { 81097, 81098 };

    /// One Lifebloom cast over the caster's other one keeps its stacks and its running tick, as a refresh of one does:
    /// before the stacking checks both are read off the one still held, and once the new holder is on, that holder
    /// takes the stacks and one more. The old one goes by the caster's slot the two share (Spells::SharesCastersSlot),
    /// with no bloom.
    Outcome LifebloomMoves(AuraApplyContext& ctx)
    {
        int32& word = ctx.aura.ScriptWord(EFFECT_INDEX_0);
        if (!ctx.real)
        {
            uint32 const other = ctx.spell.ID == LIFEBLOOM ? TREE_LIFEBLOOM : LIFEBLOOM;
            word = int32(Spells::AuraStacksOf(ctx.target, other, ctx.aura.CasterGuid()));
            if (word)
            {
                ctx.aura.CarryTickTimersOf(other);
            }
        }
        else if (word && !ctx.target.IsLoading())
        {
            ctx.aura.SetStacks(Druid::MovedStacks(uint32(word), ctx.spell.GetStackAmount()));
            word = 0;
        }
        return Outcome::Continue();
    }
}

uint32 Druid::RegisterTreeOfLife(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraApplyHook>(registry, LIFEBLOOMS, &LifebloomMoves);
}

void Druid::TreeEntered(AuraApplyContext& ctx, ShapeshiftForm form)
{
    if (form == FORM_TREE)
    {
        for (uint32 passive : TREE_PASSIVES)
        {
            ctx.CastTriggered(ctx.target, passive);
        }
    }
}

void Druid::TreeLeft(AuraRemoveContext& ctx, ShapeshiftForm form)
{
    if (form == FORM_TREE)
    {
        for (uint32 passive : TREE_PASSIVES)
        {
            ctx.RemoveAura(ctx.target, passive);
        }
    }
}

uint32 Druid::MovedStacks(uint32 held, uint32 limit)
{
    return held ? std::min(held + 1, limit) : 0;
}
