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

#include "spells/classes/paladin/protection/HandOfSalvation.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Hand of Salvation: its first effect is the 2% a second, its second the threat reduction the text reads.
    uint32 const HAND_OF_SALVATION = 1038;
    SpellEffectIndex const PERIODIC_EFFECT = EFFECT_INDEX_0;
    SpellEffectIndex const REDUCTION_EFFECT = EFFECT_INDEX_1;

    /// Whether the caster of the holder holds Glyph of Salvation.
    bool GlyphHeld(Unit const* caster)
    {
        return caster && caster->Auras().HasAura(Paladin::GLYPH_OF_SALVATION);
    }

    /// 1038: Hand of Salvation: at the call before the holder is added to its target, when its paladin holds Glyph of
    /// Salvation, the periodic effect is taken off the holder, so that the target never loses 2% of its threat a
    /// second. The call after the add does nothing.
    SpellHandlerOutcome<void> SalvationApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real && GlyphHeld(ctx.caster))
        {
            ctx.aura.RemoveEffect(PERIODIC_EFFECT);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 1038: Hand of Salvation: the amount of the second effect, a total-threat modifier, is the reduction of all
    /// threat when its paladin holds Glyph of Salvation.
    SpellHandlerOutcome<void> SalvationAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == REDUCTION_EFFECT)
        {
            ctx.amount = Paladin::SalvationThreatAmount(GlyphHeld(ctx.caster), ctx.amount);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterHandOfSalvation(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, HAND_OF_SALVATION, &SalvationApplied) ? 1 : 0;
    rows += RegisterScript<AuraAmountHook>(registry, HAND_OF_SALVATION, &SalvationAmount) ? 1 : 0;
    return rows;
}

int32 Paladin::SalvationThreatAmount(bool glyph, int32 amount)
{
    return glyph ? -THREAT_ALL : amount;
}
