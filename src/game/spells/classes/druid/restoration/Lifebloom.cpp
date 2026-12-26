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

#include "spells/classes/druid/restoration/Lifebloom.h"
#include "data/dbc/DBCStructure.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/DummyAuraHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    /// Lifebloom, and the one Tree of Life casts in its place: effect 1 is a dummy aura whose amount is the bloom.
    uint32 const LIFEBLOOMS[] = { 33763, 94447 };

    /// The bloom: the heal the target casts on itself, the caster's in the logs.
    uint32 const BLOOM = 33778;

    /// Effect 1. Applied (and applied again at each change of the stacks or refresh, with the stacks times the base),
    /// the amount takes the caster's spell power at the effect's own coefficient for each stack (the engine reads none
    /// from a dummy effect) and then his done bonus, so the bloom grows with the stacks. The target's healing taken is
    /// not in it: the heal 33778 takes that when it lands. It blooms when it runs out: a refresh and a change of the
    /// stacks take it off with another mode. A dispel's bloom is the dispel's own (Spells::DispelBloomOf). No mana
    /// comes back (the 4.3.4 text).
    Outcome LifebloomBloom(DummyAuraContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1)
        {
            return Outcome::Continue();
        }
        if (ctx.apply)
        {
            // a loaded aura holds the amount it was saved with, bonuses included
            SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(EFFECT_INDEX_1);
            if (ctx.caster && effect && !ctx.target.IsLoading())
            {
                int32 const power = ctx.caster->Combat().SpellBaseHealingBonusDone(GetSpellSchoolMask(&ctx.spell));
                int32 const share = Druid::LifebloomShare(power, effect->EffectBonusCoefficient);
                ctx.amount = ctx.caster->Combat().SpellHealingBonusDone(
                    &ctx.target, &ctx.spell, ctx.amount + share * int32(ctx.aura.Stacks()), SPELL_DIRECT_DAMAGE);
            }
        }
        else if (ctx.mode == AURA_REMOVE_BY_EXPIRE && ctx.target.IsInWorld() && ctx.aura.Stacks() > 0)
        {
            int32 const points[MAX_EFFECT_INDEX] = { ctx.amount, 0, 0 };
            ctx.CastTriggeredByAura(ctx.target, ctx.target, BLOOM, points);
        }
        return Outcome::Return();
    }
}

uint32 Druid::RegisterLifebloom(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DummyAuraHook>(registry, LIFEBLOOMS, &LifebloomBloom);
}

int32 Druid::LifebloomShare(int32 healingPower, float coefficient)
{
    return healingPower > 0 ? int32(healingPower * coefficient) : 0;
}
