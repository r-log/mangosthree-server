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

#include "spells/classes/druid/feral/FerociousBite.h"
#include "spells/classes/druid/feral/FeralSets.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "data/dbc/DBCStores.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    uint32 const FEROCIOUS_BITE = 22568;
    uint32 const GLYPH_OF_FEROCIOUS_BITE = 67598;
    uint32 const GLYPH_OF_FEROCIOUS_BITE_HEAL = 101024;

    /// The share of attack power each combo point adds: only the spell's text holds it.
    float const BITE_ATTACK_POWER_PER_POINT = 0.109f;

    /// Effect 0 takes the attack power of the combo points, then up to effect 1's value of energy beyond the cost,
    /// which is taken from the druid and grows the whole bite; the cast's word keeps what was taken. The effect runs
    /// for a hit alone, so an avoided bite keeps the energy. The done bonuses multiply the whole afterwards.
    SpellHandlerOutcome<void> BiteValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.target || ctx.caster.GetTypeId() != TYPEID_PLAYER)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.value += Druid::BiteAttackPowerPart(ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK),
                                               Spells::ComboPointsOf(ctx.caster));

        int32 const most = ctx.caster.Combat().CalculateSpellDamage(ctx.target, &ctx.spell, EFFECT_INDEX_1);
        if (most > 0)
        {
            uint32 const energy = ctx.caster.GetPower(POWER_ENERGY);
            uint32 const extra = std::min(energy, uint32(most));
            ctx.caster.SetPower(POWER_ENERGY, energy - extra);
            ctx.value = Druid::BiteWithExtraEnergy(ctx.value, extra, uint32(most));
            ctx.SetCastWord(int32(extra));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Glyph of Ferocious Bite: a bite that hit heals the druid for the energy it used, its cost included (a free bite
    /// counts only the extra energy). The glyph's two effects hold the percent and the energy it takes.
    SpellHandlerOutcome<void> BiteGlyphHeal(AfterCastContext& ctx)
    {
        Druid::FinisherLanded(ctx);     // the bite's one after-cast row: tier 12 counts the finisher here
        if (!ctx.enemiesHit)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellAuraHolder* glyph = ctx.caster.Auras().GetSpellAuraHolder(GLYPH_OF_FEROCIOUS_BITE);
        if (!glyph)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        AuraHandle const held(*glyph);
        int32 const percent[MAX_EFFECT_INDEX] =
        {
            Druid::BiteHealPercent(ctx.PowerCost() + uint32(ctx.CastWord()), held.Amount(EFFECT_INDEX_0),
                                   held.Amount(EFFECT_INDEX_1)), 0, 0
        };
        if (percent[EFFECT_INDEX_0] > 0)
        {
            ctx.CastTriggered(ctx.caster, GLYPH_OF_FEROCIOUS_BITE_HEAL, percent);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Druid::BiteAttackPowerPart(float attackPower, uint32 comboPoints)
{
    return int32(BITE_ATTACK_POWER_PER_POINT * attackPower * float(comboPoints) + 0.5f);
}

int32 Druid::BiteWithExtraEnergy(int32 value, uint32 extra, uint32 most)
{
    if (!most)
    {
        return value;
    }
    return int32(float(value) * float(most + std::min(extra, most)) / float(most) + 0.5f);
}

int32 Druid::BiteHealPercent(uint32 energyUsed, int32 percent, int32 step)
{
    return step > 0 ? percent * (int32(energyUsed) / step) : 0;
}

uint32 Druid::RegisterFerociousBite(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<EffectValueHook>(registry, FEROCIOUS_BITE, &BiteValue) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, FEROCIOUS_BITE, &BiteGlyphHeal) ? 1 : 0;
    return rows;
}
