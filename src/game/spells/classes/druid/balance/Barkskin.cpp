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


#include "spells/classes/druid/balance/Barkskin.h"
#include "spells/classes/druid/feral/FeralSets.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const BARKSKIN = 22812;
    uint32 const GLYPH_OF_BARKSKIN = 63057;
    uint32 const GLYPH_PROTECTION = 63058;
    /// A shaman's Hex.
    uint32 const HEX = 51514;

    /// 22812 is refused while the druid is hexed, though the client's data lets him cast it.
    SpellHandlerOutcome<SpellCastResult> BarkskinCheckCast(CheckCastContext& ctx)
    {
        if (ctx.caster.Auras().HasAura(HEX))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_PACIFIED);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    SpellHandlerOutcome<void> BarkskinApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.target.Auras().HasAura(GLYPH_OF_BARKSKIN))
        {
            ctx.CastTriggered(ctx.target, GLYPH_PROTECTION);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> BarkskinRemoved(AuraRemoveContext& ctx)
    {
        ctx.RemoveAura(ctx.target, GLYPH_PROTECTION);
        Druid::BarkskinRanOut(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::RegisterBarkskin(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, BARKSKIN, &BarkskinApplied) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, BARKSKIN, &BarkskinRemoved) ? 1 : 0;
    rows += RegisterScript<CheckCastHook>(registry, BARKSKIN, &BarkskinCheckCast) ? 1 : 0;
    return rows;
}
