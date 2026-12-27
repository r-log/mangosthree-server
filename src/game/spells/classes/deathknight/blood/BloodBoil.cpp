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

#include "spells/classes/deathknight/blood/BloodBoil.h"
#include "spells/classes/deathknight/unholy/Diseases.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

#include <cmath>

namespace
{
    uint32 const BLOOD_BOIL = 48721;

    /// The flat part at level 85 and the share of attack power, neither of them in the client's data, and the effect's
    /// value at level 85, which the flat part is proportioned against (the client's 0.317 x 1125.2274).
    float const DISEASE_FLAT = 95.0f;
    float const DISEASE_ATTACK_POWER = 0.035f;
    float const VALUE_AT_85 = 356.7f;

    /// The effect's value at `level` by the client's scaling, without the caster's modifiers; 0 without scaling data.
    int32 ScaledValue(SpellEntry const& spell, uint32 level)
    {
        SpellScalingEntry const* scaling = spell.GetSpellScaling();
        if (!scaling || !scaling->IsScalableEffect(EFFECT_INDEX_0))
        {
            return 0;
        }
        uint32 id = level - 1;
        id += (int32(scaling->Class) == -1 ? MAX_CLASSES - 1 : scaling->Class - 1) * GT_MAX_LEVEL;
        GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(id);
        if (!gt)
        {
            return 0;
        }
        return int32(scaling->Coefficient[EFFECT_INDEX_0] * gt->value * SpellScalingMultiplier(scaling, level));
    }

    SpellHandlerOutcome<void> BloodBoilValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0 && ctx.target && DeathKnight::HasOwnPlagueOrFever(ctx.caster, *ctx.target))
        {
            ctx.value += DeathKnight::BloodBoilDiseaseBonus(ScaledValue(ctx.spell, ctx.caster.getLevel()),
                                                            ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 DeathKnight::BloodBoilDiseaseBonus(int32 unmodifiedBase, float attackPower)
{
    return int32(std::lround(float(unmodifiedBase) * DISEASE_FLAT / VALUE_AT_85 + attackPower * DISEASE_ATTACK_POWER));
}

uint32 DeathKnight::RegisterBloodBoil(SpellHandlerRegistry& registry)
{
    return RegisterScript<EffectValueHook>(registry, BLOOD_BOIL, &BloodBoilValue) ? 1 : 0;
}
