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

#include "spells/classes/shaman/totems/ElementalResistanceTotem.h"
#include "entities/Unit.h"

namespace
{
    /// Elemental Resistance (8185): an area aura of the raid, MOD_RESISTANCE_EXCLUSIVE of Fire, Frost and Nature, 30
    /// yards.
    uint32 const ELEMENTAL_RESISTANCE = 8185;
    /// Glyph of Healing Stream Totem: a dummy aura of the shaman that makes his Healing Stream Totem cast 8185.
    uint32 const GLYPH_OF_HEALING_STREAM_TOTEM = 55456;
    /// The creature entry of Healing Stream Totem, whose template carries 8185 as its second spell.
    uint32 const HEALING_STREAM_TOTEM_ENTRY = 3527;
    /// The level the client's text counts at a flat rate up to, and the step it adds above it.
    uint32 const FIRST_STEP_LEVEL = 70;
    uint32 const SECOND_STEP_LEVEL = 80;
    int32 const FIRST_STEP = 5;
    int32 const SECOND_STEP = 7;

    /// 8185 effect 0: the amount is the level formula of the caster (Shaman::ElementalResistanceAmount); the effect's
    /// own 30 stays for an aura with no caster.
    SpellHandlerOutcome<void> ElementalResistanceValue(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0 && ctx.caster)
        {
            ctx.amount = Shaman::ElementalResistanceAmount(ctx.caster->getLevel());
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 8185: a Healing Stream Totem whose owner holds no Glyph of Healing Stream Totem casts nothing; the refusal is
    /// SPELL_FAILED_DONT_REPORT, which no client is told of. Any other caster passes.
    SpellHandlerOutcome<SpellCastResult> ElementalResistanceCheck(CheckCastContext& ctx)
    {
        Unit* owner = ctx.caster.GetOwner();
        if (Shaman::ElementalResistanceRefused(ctx.caster.GetEntry(), owner && owner->HasAura(GLYPH_OF_HEALING_STREAM_TOTEM)))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_DONT_REPORT);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }
}

uint32 Shaman::RegisterElementalResistanceTotem(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraAmountHook>(registry, ELEMENTAL_RESISTANCE, &ElementalResistanceValue) ? 1 : 0;
    rows += RegisterScript<CheckCastHook>(registry, ELEMENTAL_RESISTANCE, &ElementalResistanceCheck) ? 1 : 0;
    return rows;
}

int32 Shaman::ElementalResistanceAmount(uint32 level)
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
    return amount;
}

bool Shaman::ElementalResistanceRefused(uint32 casterEntry, bool ownerHoldsGlyph)
{
    return casterEntry == HEALING_STREAM_TOTEM_ENTRY && !ownerHoldsGlyph;
}
