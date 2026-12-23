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

#include "spells/classes/shaman/elemental/LavaFlows.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Flame Shock: the aura whose dispel gives the haste.
    uint32 const FLAME_SHOCK = 8050;

    /// Lava Flows, ranks 1 to 3: the talent's passives; the amount of the first effect is the haste.
    uint32 const LAVA_FLOWS_RANK_ONE = 51480;
    uint32 const LAVA_FLOWS_RANK_TWO = 51481;
    uint32 const LAVA_FLOWS_RANK_THREE = 51482;

    /// The haste aura the shaman casts at himself: its first effect holds 10, the rank's amount replaces it.
    uint32 const LAVA_FLOWS_HASTE = 65264;

    /// The percent the rank `rank` holds in its first effect; 0 when the spell is not in the client's data.
    int32 RankPoints(uint32 rank)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(rank);
        return spell ? spell->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
    }

    /// 8050: a dispelled Flame Shock makes its living caster cast the haste at himself with the amount of the Lava Flows
    /// rank he holds; any other removal, a dead or lost caster and a shaman with no rank cast nothing. The removal's
    /// boosts still run.
    SpellHandlerOutcome<void> FlameShockRemove(AuraRemoveContext& ctx)
    {
        if (ctx.mode != AURA_REMOVE_BY_DISPEL || !ctx.caster || ctx.caster->IsDead())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit& shaman = *ctx.caster;
        int32 const haste = Shaman::LavaFlowsHaste(shaman.Auras().GetSpellAuraHolder(LAVA_FLOWS_RANK_ONE) != NULL,
                                                   shaman.Auras().GetSpellAuraHolder(LAVA_FLOWS_RANK_TWO) != NULL,
                                                   shaman.Auras().GetSpellAuraHolder(LAVA_FLOWS_RANK_THREE) != NULL,
                                                   RankPoints(LAVA_FLOWS_RANK_ONE), RankPoints(LAVA_FLOWS_RANK_TWO),
                                                   RankPoints(LAVA_FLOWS_RANK_THREE));
        if (haste > 0)
        {
            int32 const points[MAX_EFFECT_INDEX] = { haste, 0, 0 };
            ctx.CastTriggeredFrom(shaman, shaman, LAVA_FLOWS_HASTE, points);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterLavaFlows(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraRemoveHook>(registry, FLAME_SHOCK, &FlameShockRemove) ? 1 : 0;
}

int32 Shaman::LavaFlowsHaste(bool r1, bool r2, bool r3, int32 points1, int32 points2, int32 points3)
{
    return r3 ? points3 : r2 ? points2 : r1 ? points1 : 0;
}
