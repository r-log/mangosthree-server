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

#include "spells/classes/warrior/fury/Execute.h"
#include "spells/classes/warrior/arms/SuddenDeath.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    /// The text's flat 10 and its attack power shares, in thousandths: 0.437 for the base damage, 0.874 for the extra.
    int32 const BASE_DAMAGE = 10;
    int32 const BASE_SHARE_THOUSANDTHS = 437;
    int32 const EXTRA_SHARE_THOUSANDTHS = 874;

    /// A point of rage is ten in the unit's power field.
    int32 const RAGE_UNIT = 10;

    /// Sudden Death: the rage he keeps after the cast, when the take left him less.
    void KeepSuddenDeathRage(Unit& caster)
    {
        uint32 const left = caster.GetPower(POWER_RAGE);
        uint32 const kept = Warrior::ExecuteKeptRage(left, Warrior::SuddenDeathKeptRage(caster));
        if (kept > left)
        {
            caster.SetPower(POWER_RAGE, int32(kept));
        }
    }

    /// 5308 (Execute), its first effect: the base damage and the extra the rage left buys. The rage is taken here, once
    /// the effect runs for a unit it hit.
    SpellHandlerOutcome<void> ExecuteEffect(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellEffectEntry const* damage = ctx.spell.GetSpellEffect(EFFECT_INDEX_0);
        SpellEffectEntry const* extra = ctx.spell.GetSpellEffect(EFFECT_INDEX_1);
        if (!damage || !extra)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const scale = Warrior::ExecuteScale(damage->EffectBasePoints, damage->EffectRealPointsPerLevel,
                                                  ctx.spell.GetBaseLevel(), ctx.spell.GetMaxLevel(), ctx.caster.getLevel());
        int32 const taken = Warrior::ExecuteExtraRage(ctx.caster.GetPower(POWER_RAGE), extra->EffectBasePoints);
        ctx.value = Warrior::ExecuteValue(ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK), scale, taken,
                                          extra->EffectBasePoints * RAGE_UNIT);
        if (taken > 0)
        {
            ctx.caster.ModifyPower(POWER_RAGE, -taken);
        }
        KeepSuddenDeathRage(ctx.caster);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 5308 (Execute), once the cast is over: a strike that was avoided (no enemy hit) never reaches the effect above,
    /// and still spends its extra rage (the retail 4.3.4 sniff, build 15595: the one parried Execute spent the extra
    /// rage and got back only the 80% of the base cost the engine gives back for any avoided rage ability). So the
    /// rage the effect would have taken is taken here, once, and Sudden Death keeps its rage as on a hit.
    SpellHandlerOutcome<void> ExecuteAfterCast(AfterCastContext& ctx)
    {
        if (ctx.enemiesHit != 0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellEffectEntry const* extra = ctx.spell.GetSpellEffect(EFFECT_INDEX_1);
        if (!extra)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const taken = Warrior::ExecuteExtraRage(ctx.caster.GetPower(POWER_RAGE), extra->EffectBasePoints);
        if (taken > 0)
        {
            ctx.caster.ModifyPower(POWER_RAGE, -taken);
        }
        KeepSuddenDeathRage(ctx.caster);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterExecute(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<EffectValueHook>(registry, EXECUTE, &ExecuteEffect) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, EXECUTE, &ExecuteAfterCast) ? 1 : 0;
    return rows;
}

int32 Warrior::ExecuteScale(int32 basePoints, float perLevel, uint32 baseLevel, uint32 maxLevel, uint32 level)
{
    uint32 const held = maxLevel ? std::min(level, maxLevel) : level;
    uint32 const over = held > baseLevel ? held - baseLevel : 0;
    return int32(double(basePoints) + double(perLevel) * double(over));
}

int32 Warrior::ExecuteExtraRage(uint32 rage, int32 extraRage)
{
    int32 const most = std::max<int32>(extraRage, 0) * RAGE_UNIT;
    return int32(std::min<uint64>(rage, uint64(most)));
}

uint32 Warrior::ExecuteKeptRage(uint32 rageLeft, int32 keptRage)
{
    return keptRage > 0 && rageLeft < uint32(keptRage) ? uint32(keptRage) : rageLeft;
}

int32 Warrior::ExecuteValue(float attackPower, int32 scale, int32 taken, int32 maxTaken)
{
    double const ap = double(attackPower);
    double value = double(BASE_DAMAGE) + ap * BASE_SHARE_THOUSANDTHS / 1000.0 * scale / 100.0;
    if (maxTaken > 0 && taken > 0)
    {
        value += (ap * EXTRA_SHARE_THOUSANDTHS / 1000.0 * scale / 100.0 - 1.0) * double(taken) / double(maxTaken);
    }
    return value > 0.0 ? int32(value) : 0;
}
