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

/**
 * @file MarkedForDeath.cpp
 * @brief Marked for Death: an Arcane Shot or Chimera Shot that hits may mark its target.
 *
 * The mark (88691) stands beside Hunter's Mark: of the two only the higher ranged attack power bonus counts
 * (UnitCombat's done side), and another hunter's Hunter's Mark does not keep it off.
 */

#include "spells/classes/hunter/marksmanship/MarkedForDeath.h"
#include "spells/classes/hunter/Hunter.h"
#include "combat/ForcedProcRoll.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const ARCANE_SHOT = 3044;
    uint32 const CHIMERA_SHOT = 53209;
    uint32 const HUNTERS_MARK = 1130;
    uint32 const MARK_OF_DEATH = 88691;
    uint32 const TALENT_RANK_2 = 53243;
    uint32 const TALENT_RANK_1 = 53241;

    /// The mark is its hunter's own cast, not one triggered by the shot: that one would take the shot's speed and land
    /// a flight later.
    SpellHandlerOutcome<void> MarkOnShot(AfterHitContext& ctx)
    {
        uint32 const rank = Hunter::HeldRank(ctx.caster, { TALENT_RANK_2, TALENT_RANK_1 });
        if (rank && !ctx.heal && ctx.target.IsAlive() &&
            !ctx.target.Auras().GetSpellAuraHolder(HUNTERS_MARK, ctx.caster.GetObjectGuid()) &&
            Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), rank,
                                    float(Hunter::HeldRankAmount(ctx.caster, { rank }, EFFECT_INDEX_0))))
        {
            ctx.CastTriggeredAsOwn(ctx.caster, ctx.target, MARK_OF_DEATH);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::RegisterMarkedForDeath(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    for (uint32 shot : { ARCANE_SHOT, CHIMERA_SHOT })
    {
        rows += RegisterScript<AfterHitHook>(registry, shot, &MarkOnShot) ? 1 : 0;
    }
    return rows;
}
