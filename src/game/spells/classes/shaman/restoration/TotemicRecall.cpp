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

#include "spells/classes/shaman/restoration/TotemicRecall.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    /// Totemic Recall: effect 0 destroys the caster's totems, its value the percent of their cost given back (25).
    uint32 const TOTEMIC_RECALL = 36936;
    /// Glyph of Totemic Recall: a flat spell modifier (aura 107) of the shaman, on the second effect of 39104; its
    /// effect 0 is the percent it adds (50).
    uint32 const GLYPH_OF_TOTEMIC_RECALL = 55438;

    /// 36936 effect 0: the share is the effect's own value plus the glyph's amount when the caster holds the glyph
    /// (Shaman::TotemicRecallShare).
    SpellHandlerOutcome<void> TotemicRecallValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 glyphAmount = 0;
        if (SpellAuraHolder* glyph = ctx.caster.Auras().GetSpellAuraHolder(GLYPH_OF_TOTEMIC_RECALL))
        {
            glyphAmount = AuraHandle(*glyph).Amount(EFFECT_INDEX_0);
        }
        ctx.value = Shaman::TotemicRecallShare(ctx.value, glyphAmount);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterTotemicRecall(SpellHandlerRegistry& registry)
{
    return RegisterScript<EffectValueHook>(registry, TOTEMIC_RECALL, &TotemicRecallValue) ? 1 : 0;
}

int32 Shaman::TotemicRecallShare(int32 baseShare, int32 glyphAmount)
{
    int64_t const share = int64_t(baseShare) + int64_t(glyphAmount);
    if (share > INT32_MAX)
    {
        return INT32_MAX;
    }
    return share < INT32_MIN ? INT32_MIN : int32(share);
}
