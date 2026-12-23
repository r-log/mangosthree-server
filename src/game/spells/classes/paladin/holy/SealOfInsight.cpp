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

#include "spells/classes/paladin/holy/SealOfInsight.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Seal of Insight's aura, whose proc these rows check, and the proc it casts: a heal and an energize of mana.
    uint32 const SEAL_OF_INSIGHT = 20165;
    uint32 const SEAL_OF_INSIGHT_PROC = 20167;

    /// The hits of the three judgements (Judgement of Truth, Judgement, Judgement of Righteousness). They are
    /// melee-class spells in the 4.3.4 client data, so the seal's client proc flags (a melee hit or a melee spell hit)
    /// would let them through; the retail 4.3.4 sniff shows Seal of Insight proc on melee only, none from 17
    /// Judgement hits.
    uint32 const JUDGEMENT_OF_TRUTH_HIT = 31804;
    uint32 const JUDGEMENT_HIT = 54158;
    uint32 const JUDGEMENT_OF_RIGHTEOUSNESS_HIT = 20187;

    /// 20165: the proc is refused for the hit of a judgement; a white swing and every other melee hit (Crusader Strike,
    /// Templar's Verdict) go on to the proc row's own checks.
    SpellHandlerOutcome<bool> SealOfInsightCheckProc(CheckProcContext& ctx)
    {
        if (ctx.procSpell && (ctx.procSpell->ID == JUDGEMENT_OF_TRUTH_HIT || ctx.procSpell->ID == JUDGEMENT_HIT ||
                              ctx.procSpell->ID == JUDGEMENT_OF_RIGHTEOUSNESS_HIT))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    /// 20167 effect 1, the energize: the percent it holds, taken of the caster's base mana.
    SpellHandlerOutcome<void> SealOfInsightValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.value = Paladin::SealOfInsightMana(ctx.caster.GetCreateMana(), ctx.value);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterSealOfInsight(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<EffectValueHook>(registry, SEAL_OF_INSIGHT_PROC, &SealOfInsightValue) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, SEAL_OF_INSIGHT, &SealOfInsightCheckProc) ? 1 : 0;
    return rows;
}

int32 Paladin::SealOfInsightMana(uint32 baseMana, int32 percent)
{
    return int32((int64(baseMana) * percent + 50) / 100);
}
