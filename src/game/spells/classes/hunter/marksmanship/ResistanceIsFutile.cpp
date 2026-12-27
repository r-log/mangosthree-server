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
 * @file ResistanceIsFutile.cpp
 * @brief Resistance is Futile: while a target with his Hunter's Mark or Marked for Death moves, a chance once a second
 * to make the next Kill Command free of focus.
 *
 * A hidden periodic aura (83676) stays on the marked target. The rate, one roll a second, rests on that aura's period
 * alone: the evidence for it is weak.
 */

#include "spells/classes/hunter/marksmanship/ResistanceIsFutile.h"
#include "spells/classes/hunter/Hunter.h"
#include "combat/ForcedProcRoll.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "movement/MoveSpline.h"
#include "movement/MovementInfo.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const HUNTERS_MARK = 1130;
    uint32 const MARK_OF_DEATH = 88691;
    uint32 const TALENT_RANK_2 = 82894;
    uint32 const TALENT_RANK_1 = 82893;
    uint32 const TRACKER = 83676;
    uint32 const BUFF = 82897;

    /// Whether `hunter` has one of his marks on `target`.
    bool IsMarkedBy(Unit const& target, ObjectGuid hunter)
    {
        return target.Auras().GetSpellAuraHolder(HUNTERS_MARK, hunter) ||
               target.Auras().GetSpellAuraHolder(MARK_OF_DEATH, hunter);
    }

    /// One tracker for all marks of a hunter on the target: a renewed mark leaves it its running second.
    SpellHandlerOutcome<void> TrackMarked(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.caster && !ctx.target.IsLoading() &&
            !ctx.target.Auras().GetSpellAuraHolder(TRACKER, ctx.caster->GetObjectGuid()) &&
            Hunter::HeldRank(*ctx.caster, { TALENT_RANK_2, TALENT_RANK_1 }))
        {
            ctx.CastTriggeredFrom(*ctx.caster, ctx.target, TRACKER);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The tracker goes with the last of its hunter's marks. The holder being removed is off the target already. One that
    /// gives way to another mark leaves the tracker: its hunter's own goes on with it, and after another hunter's the
    /// next tick ends it.
    SpellHandlerOutcome<void> UntrackUnmarked(AuraRemoveContext& ctx)
    {
        if (ctx.mode != AURA_REMOVE_BY_STACK && !IsMarkedBy(ctx.target, ctx.aura.CasterGuid()))
        {
            ctx.RemoveAuraOfCaster(ctx.target, TRACKER);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The tracker's periodic trigger names no spell: this roll is all its tick does. A player's movement is in his
    /// flags, a creature's walk in its spline.
    SpellHandlerOutcome<void> RollFutility(PeriodicTickContext& ctx)
    {
        if (!IsMarkedBy(ctx.target, ctx.aura.CasterGuid()))
        {
            ctx.aura.Remove(AURA_REMOVE_BY_DEFAULT);        // nothing of the holder is read after this
            return SpellHandlerOutcome<void>::Return();
        }
        Unit* hunter = ctx.caster;
        if (hunter && hunter->IsAlive() && ((ctx.target.WireFlags() & uint32(movementFlagsMask)) != 0 ||
                                          !ctx.target.movespline->Finalized()))
        {
            uint32 const rank = Hunter::HeldRank(*hunter, { TALENT_RANK_2, TALENT_RANK_1 });
            if (rank && Combat::ProcChanceLands(hunter->GetObjectGuid(), rank,
                                                float(Hunter::HeldRankAmount(*hunter, { rank }, EFFECT_INDEX_0))))
            {
                ctx.CastTriggeredByAura(*hunter, BUFF);
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

void Hunter::RefundKillCommand(Unit& hunter, uint32 cost)
{
    if (!hunter.Auras().HasAura(BUFF))
    {
        return;
    }
    if (cost > 0)
    {
        hunter.Combat().EnergizeBySpell(&hunter, BUFF, int32(cost), POWER_FOCUS);
    }
    hunter.Auras().RemoveAurasDueToSpell(BUFF);
}

uint32 Hunter::RegisterResistanceIsFutile(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    for (uint32 mark : { HUNTERS_MARK, MARK_OF_DEATH })
    {
        rows += RegisterScript<AuraApplyHook>(registry, mark, &TrackMarked) ? 1 : 0;
        rows += RegisterScript<AuraRemoveHook>(registry, mark, &UntrackUnmarked) ? 1 : 0;
    }
    rows += RegisterScript<PeriodicTickHook>(registry, TRACKER, &RollFutility) ? 1 : 0;
    return rows;
}
