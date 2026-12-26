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

#include "spells/classes/druid/balance/Starfire.h"
#include "spells/classes/druid/balance/Eclipse.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    uint32 const STARFIRE = 2912;
    uint32 const GLYPH_OF_STARFIRE = 54845;

    /// Moonfire and Sunfire.
    uint32 const MOONFIRES[] = { 8921, 93402 };

    SpellEffectIndex const APPLIED = EFFECT_INDEX_0;     ///< the glyph holder's word: the applications counted
    SpellEffectIndex const ADDED = EFFECT_INDEX_0;       ///< an application's word: the milliseconds added to it
    SpellEffectIndex const NUMBER = EFFECT_INDEX_1;      ///< an application's word: its number, 0 for one not counted

    /// A new Moonfire or Sunfire of a druid with the glyph takes the next number.
    SpellHandlerOutcome<void> MoonfireApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.caster)
        {
            if (SpellAuraHolder* glyph = ctx.caster->Auras().GetSpellAuraHolder(GLYPH_OF_STARFIRE))
            {
                int32& applied = AuraHandle(*glyph).ScriptWord(APPLIED);
                ctx.aura.ScriptWord(NUMBER) = ++applied;
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Starfire's energy toward solar, then Glyph of Starfire.
    SpellHandlerOutcome<void> StarfireHit(AfterHitContext& ctx)
    {
        Druid::NukeEnergy(ctx, 1);
        SpellAuraHolder* glyph = ctx.caster.Auras().GetSpellAuraHolder(GLYPH_OF_STARFIRE);
        SpellEntry const* glyphSpell = sSpellStore.LookupEntry(GLYPH_OF_STARFIRE);
        if (!glyph || !glyphSpell)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        AuraHandle held(*glyph);
        int32 const newest = held.ScriptWord(APPLIED);
        for (uint32 spellId : MOONFIRES)
        {
            SpellAuraHolder* holder = ctx.target.Auras().GetSpellAuraHolder(spellId, ctx.caster.GetObjectGuid());
            if (!holder)
            {
                continue;
            }
            AuraHandle dot(*holder);
            if (!newest || dot.ScriptWord(NUMBER) != newest)
            {
                continue;
            }
            // the most is the glyph's second effect, which has no aura to hold it
            int32 const most = ctx.caster.Combat().CalculateSpellDamage(&ctx.caster, glyphSpell, EFFECT_INDEX_1);
            int32& added = dot.ScriptWord(ADDED);
            int32 const ms = Druid::StarfireMs(added, held.Amount(EFFECT_INDEX_0), most);
            added += ms;
            dot.Lengthen(ms);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Druid::StarfireMs(int32 alreadyMs, int32 stepSeconds, int32 mostSeconds)
{
    int32 const room = mostSeconds * int32(IN_MILLISECONDS) - alreadyMs;
    return std::max(0, std::min(stepSeconds * int32(IN_MILLISECONDS), room));
}

uint32 Druid::RegisterStarfire(SpellHandlerRegistry& registry)
{
    uint32 const rows = RegisterRanks<AuraApplyHook>(registry, MOONFIRES, &MoonfireApplied);
    return rows + (RegisterScript<AfterHitHook>(registry, STARFIRE, &StarfireHit) ? 1 : 0);
}
