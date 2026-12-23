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

#include "spells/classes/priest/shadow/ImprovedMindBlast.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/Util.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const MIND_BLAST[] = { 8092 };

    /// The talent's ranks, the highest first: a priest holds one.
    uint32 const IMPROVED_MIND_BLAST[] = { 15313, 15312, 15273 };

    /// Mind Trauma, which a pass of the roll casts at the target.
    uint32 const MIND_TRAUMA = 48301;

    /// 8092: Mind Blast: at the first effect, for a living target and a caster in Shadowform who holds a rank of
    /// Improved Mind Blast, the chance of the rank's effect 1 (33, 66, 100) casts Mind Trauma at the target,
    /// triggered, before the damage is dealt.
    SpellHandlerOutcome<void> MindBlastValue(EffectValueContext& ctx)
    {
        // One roll, and only when a rank is held (the chance is above 0): as the cast always did.
        int32 const chance = Priest::MindTraumaChance(ctx.caster, ctx.target, ctx.effIndex);
        if (chance > 0 && roll_chance_i(chance))
        {
            ctx.caster.CastSpell(ctx.target, MIND_TRAUMA, true);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Priest::MindTraumaChance(Unit const& caster, Unit const* target, SpellEffectIndex index)
{
    if (index != EFFECT_INDEX_0 || !target || !target->IsAlive())
    {
        return 0;
    }
    if (caster.GetShapeshiftForm() != FORM_SHADOW)
    {
        return 0;
    }
    uint32 const rank = HeldRank(caster, IMPROVED_MIND_BLAST);
    if (!rank)
    {
        return 0;
    }
    SpellEntry const* talent = sSpellStore.LookupEntry(rank);
    return talent ? talent->CalculateSimpleValue(EFFECT_INDEX_1) : 0;
}

uint32 Priest::RegisterImprovedMindBlast(SpellHandlerRegistry& registry)
{
    return RegisterRanks<EffectValueHook>(registry, MIND_BLAST, &MindBlastValue);
}
