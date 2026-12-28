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

#include "spells/classes/warlock/demonology/EyeOfKilrogg.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const EYE_OF_KILROGG[] = { 126 };
    uint32 const GLYPH_OF_EYE_OF_KILROGG = 58081;
    uint32 const EYE_PASSIVE_SPEED = 2585;
    uint32 const EYE_PASSIVE_FLIGHT = 58083;

    /// 126: Eye of Kilrogg, when its aura is added to the warlock, the Eye then summoned: with the glyph, its speed
    /// and, where he may fly, its flight.
    SpellHandlerOutcome<void> EyeSummoned(AuraApplyContext& ctx)
    {
        Unit& warlock = ctx.target;
        if (!ctx.real || warlock.IsLoading() || !warlock.Auras().HasAura(GLYPH_OF_EYE_OF_KILROGG))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit* eye = warlock.GetCharm();
        SpellEntry const* glyph = sSpellStore.LookupEntry(GLYPH_OF_EYE_OF_KILROGG);
        if (!eye || !glyph)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const speed = glyph->CalculateSimpleValue(EFFECT_INDEX_0);
        eye->CastCustomSpell(eye, EYE_PASSIVE_SPEED, NULL, NULL, &speed, true);
        eye->Auras().RemoveAura(EYE_PASSIVE_SPEED, EFFECT_INDEX_0);
        eye->Auras().RemoveAura(EYE_PASSIVE_SPEED, EFFECT_INDEX_1);

        if (MayStartFlying(warlock, *eye))
        {
            ctx.CastTriggeredFrom(*eye, *eye, EYE_PASSIVE_FLIGHT);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterEyeOfKilrogg(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraApplyHook>(registry, EYE_OF_KILROGG, &EyeSummoned);
}
