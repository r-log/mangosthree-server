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
#include "spells/classes/druid/restoration/GiftOfTheEarthmother.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellModMgr.h"
#include "spells/SpellScriptQueries.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/DummyAuraHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    /// Lifebloom, and the one Tree of Life casts in its place: effect 1 is a dummy aura whose amount is the bloom.
    uint32 const LIFEBLOOMS[] = { 33763, 94447 };

    /// The bloom: the heal the target casts on itself, the caster's in the logs.
    uint32 const BLOOM = 33778;

    /// Gift of Nature, whose effect 1 is in the held amount, and Glyph of Lifebloom.
    uint32 const GIFT_OF_NATURE = 87305;
    uint32 const GLYPH_OF_LIFEBLOOM = 54826;

    /// The bloom of `held` at this moment (the retail 4.3.4 sniff, build 15595, 2012-05-28): Lifebloom's periodic
    /// percents of now without Gift of Nature, which the held amount has, and Gift of the Earthmother, summed, and
    /// then the druid's healing-done percent auras.
    int32 BloomNow(Unit& druid, int32 held)
    {
        float const percents = Druid::LifebloomPeriodicPercent(druid) -
                               float(Druid::HeldRankAmount(druid, { GIFT_OF_NATURE }, EFFECT_INDEX_1)) +
                               float(Druid::EarthmotherPercent(druid, EFFECT_INDEX_0));
        return Druid::BloomHeal(held, percents,
                                druid.Auras().GetTotalAuraMultiplier(SPELL_AURA_MOD_HEALING_DONE_PERCENT));
    }

    /// The bloom can be a critical strike, with Glyph of Lifebloom's percent: no class mask names the heal, so no
    /// modifier reaches it by itself. Tier 11's chance is the periodic portion's alone.
    SpellHandlerOutcome<void> BloomCrit(CritChanceContext& ctx)
    {
        ctx.critChance += float(Druid::HeldRankAmount(ctx.caster, { GLYPH_OF_LIFEBLOOM }, EFFECT_INDEX_0));
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Effect 1. Applied (and applied again at each change of the stacks or refresh, with the stacks times the base),
    /// the amount takes the caster's spell power at the effect's own coefficient for each stack (the engine reads none
    /// from a dummy effect) and Gift of Nature (Druid::HeldBloom), so the bloom grows with the stacks. Every other
    /// bonus of his comes at the bloom (BloomNow), and the target's healing taken and the critical strike when the
    /// heal 33778 lands. It blooms when it runs out: a refresh and a change of the stacks take it off with another
    /// mode. A dispel's bloom is the dispel's own (Spells::DispelBloomOf). No mana comes back (the 4.3.4 text).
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
            uint32 const stacks = ctx.aura.Stacks();
            if (ctx.caster && effect && stacks && !ctx.target.IsLoading())
            {
                int32 const power = ctx.caster->Combat().SpellBaseHealingBonusDone(GetSpellSchoolMask(&ctx.spell));
                ctx.amount = Druid::HeldBloom(ctx.amount / int32(stacks), power, effect->EffectBonusCoefficient, stacks,
                    Druid::HeldRankAmount(*ctx.caster, { GIFT_OF_NATURE }, EFFECT_INDEX_1));
            }
        }
        else if (ctx.mode == AURA_REMOVE_BY_EXPIRE && ctx.target.IsInWorld() && ctx.aura.Stacks() > 0)
        {
            int32 const heal = ctx.caster ? BloomNow(*ctx.caster, ctx.amount) : ctx.amount;
            int32 const points[MAX_EFFECT_INDEX] = { heal, 0, 0 };
            ctx.CastTriggeredByAura(ctx.target, ctx.target, BLOOM, points);
        }
        return Outcome::Return();
    }
}

uint32 Druid::RegisterLifebloom(SpellHandlerRegistry& registry)
{
    uint32 const rows = RegisterRanks<DummyAuraHook>(registry, LIFEBLOOMS, &LifebloomBloom);
    return rows + (RegisterScript<CritChanceHook>(registry, BLOOM, &BloomCrit) ? 1 : 0);
}

int32 Druid::LifebloomShare(int32 healingPower, float coefficient)
{
    return healingPower > 0 ? int32(healingPower * coefficient) : 0;
}

int32 Druid::HeldBloom(int32 base, int32 power, float coefficient, uint32 stacks, int32 giftOfNature)
{
    int64 const sum = int64(base + LifebloomShare(power, coefficient)) * int64(stacks) * (100 + giftOfNature);
    return int32((sum + 50) / 100);
}

int32 Druid::BloomHeal(int32 held, float percents, float multiplier)
{
    return int32(std::lround(double(held) * (100.0 + double(percents)) / 100.0 * double(multiplier)));
}

float Druid::LifebloomPeriodicPercent(Unit& druid)
{
    SpellModMgr* const mods = druid.GetSpellMods();
    if (!mods)
    {
        return 0.0f;
    }
    // on 200 and on 100: the flat modifiers drop out of the difference, which is 100 and the percents
    float twice = 200.0f;
    float once = 100.0f;
    mods->ApplySpellMod(LIFEBLOOMS[0], SPELLMOD_DOT, twice);
    mods->ApplySpellMod(LIFEBLOOMS[0], SPELLMOD_DOT, once);
    return twice - once - 100.0f;
}

int32 Spells::BloomAmount(Unit& caster, uint32 spellId, int32 held)
{
    bool const lifebloom = std::find(std::begin(LIFEBLOOMS), std::end(LIFEBLOOMS), spellId) != std::end(LIFEBLOOMS);
    return lifebloom ? BloomNow(caster, held) : held;
}
