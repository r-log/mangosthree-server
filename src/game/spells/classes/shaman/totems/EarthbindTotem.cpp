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

#include "spells/classes/shaman/totems/EarthbindTotem.h"
#include "spells/data/SpellMgr.h"
#include "entities/Unit.h"
#include "DBCStores.h"

#include <cstdint>

namespace
{
    /// Earth's Grasp, ranks 1 and 2: effect 1 holds the percent chance that Earthbind Totem roots when it is set down.
    uint32 const EARTHS_GRASP_RANK_ONE = 51483;
    uint32 const EARTHS_GRASP_RANK_TWO = 51485;
    /// The root Earth's Grasp gives the totem (a root of the enemies within 10 yards of the caster), the totem's second
    /// spell, cast once when it is set down.
    uint32 const EARTHS_GRASP_ROOT = 64695;
    /// Earthen Power: the dispel of snares (mechanic 11) at the caster's allies within 10 yards.
    uint32 const EARTHEN_POWER = 59566;
    /// "Every holder": a count no unit holds that many snares to reach (the engine's dispel stops when the target holds
    /// none).
    int32 const EVERY_HOLDER = INT32_MAX;

    /// 59566 effect 0: the dispel takes every snare (Shaman::EarthenPowerDispelCount).
    SpellHandlerOutcome<void> EarthenPowerValue(EffectValueContext& ctx)
    {
        ctx.value = Shaman::EarthenPowerDispelCount(ctx.effIndex, ctx.value);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The percent chance rank 1 of Earth's Grasp holds in its effect 1; 0 when the spell is not in the client's data.
    int32 RankOnePercent()
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(EARTHS_GRASP_RANK_ONE);
        return spell ? spell->CalculateSimpleValue(EFFECT_INDEX_1) : 0;
    }

    /// 64695: the totem's root passes for its owner's rank 2, on the rank 1 chance for his rank 1, and is refused
    /// without a report (no client is told of it) for an owner with neither or a totem with no owner.
    SpellHandlerOutcome<SpellCastResult> EarthsGraspCheck(CheckCastContext& ctx)
    {
        Unit* owner = ctx.caster.GetOwner();
        bool const rankTwo = owner && owner->HasAura(EARTHS_GRASP_RANK_TWO);
        bool const rankOne = owner && owner->HasAura(EARTHS_GRASP_RANK_ONE);
        // only rank 1 without rank 2 rolls: no other drop draws from the random stream
        int32 const roll = rankOne && !rankTwo ? irand(0, 99) : 0;
        if (!Shaman::EarthsGraspRoots(rankOne, rankTwo, roll, RankOnePercent()))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_DONT_REPORT);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }
}

uint32 Shaman::RegisterEarthbindTotem(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<EffectValueHook>(registry, EARTHEN_POWER, &EarthenPowerValue) ? 1 : 0;
    rows += RegisterScript<CheckCastHook>(registry, EARTHS_GRASP_ROOT, &EarthsGraspCheck) ? 1 : 0;
    return rows;
}

bool Shaman::EarthsGraspRoots(bool rankOne, bool rankTwo, int32 roll, int32 rankOnePercent)
{
    if (rankTwo)
    {
        return true;
    }
    return rankOne && roll < rankOnePercent;
}

int32 Shaman::EarthenPowerDispelCount(SpellEffectIndex effIndex, int32 value)
{
    return effIndex == EFFECT_INDEX_0 ? EVERY_HOLDER : value;
}
