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

#include "spells/classes/shaman/restoration/ChainHeal.h"
#include "spells/classes/shaman/restoration/NaturesBlessing.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Chain Heal.
    uint32 const CHAIN_HEAL = 1064;

    /// Riptide: the heal over time Chain Heal consumes; its effect 2 holds the percent Chain Heal gains (25).
    uint32 const RIPTIDE = 61295;

    /// The cast's word: 0 until the first hit of the chain (the primary's) sets it.
    int32 const WORD_RIPTIDE_CONSUMED = 1;
    int32 const WORD_NO_RIPTIDE = 2;

    /// The percent Riptide's effect 2 adds to a Chain Heal that consumes it, 0 when the spell is not in the data.
    int32 RiptidePercent()
    {
        SpellEntry const* riptide = sSpellStore.LookupEntry(RIPTIDE);
        return riptide ? riptide->CalculateSimpleValue(EFFECT_INDEX_2) : 0;
    }

    /// Each hit of the chain, the primary's and each jump's: the first hit of the cast finds whether its target held
    /// the shaman's Riptide and, when it did, consumes it; every hit of that cast then heals Riptide's percent more on
    /// the whole done amount. A hit on a unit holding the shaman's Earth Shield takes Nature's Blessing's percent.
    SpellHandlerOutcome<void> ChainHealDone(DamageDoneContext& ctx)
    {
        if (ctx.CastWord() == 0)
        {
            ObjectGuid const caster = ctx.caster.GetObjectGuid();
            bool const held = ctx.victim.Auras().GetSpellAuraHolder(RIPTIDE, caster) != NULL;
            ctx.SetCastWord(held ? WORD_RIPTIDE_CONSUMED : WORD_NO_RIPTIDE);
            // a call that has no cast keeps the word at 0 and consumes nothing
            if (held && ctx.CastWord() == WORD_RIPTIDE_CONSUMED)
            {
                ctx.victim.Auras().RemoveAurasByCasterSpell(RIPTIDE, caster);
            }
        }
        ctx.doneTotalMod *= Shaman::RiptideChainHealMultiplier(ctx.CastWord() == WORD_RIPTIDE_CONSUMED, RiptidePercent());
        ctx.doneTotalMod *= Shaman::NaturesBlessingMultiplier(ctx.caster, ctx.victim);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterChainHeal(SpellHandlerRegistry& registry)
{
    return RegisterScript<DamageDoneHook>(registry, CHAIN_HEAL, &ChainHealDone) ? 1 : 0;
}

float Shaman::RiptideChainHealMultiplier(bool consumed, int32 percent)
{
    return consumed && percent > 0 ? (100.0f + percent) / 100.0f : 1.0f;
}
