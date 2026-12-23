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

#include "spells/classes/warlock/destruction/BaneOfHavoc.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    /// Bane of Havoc: a dummy aura on the target whose first effect holds the percent of the damage that is copied (15).
    uint32 const BANE_OF_HAVOC[] = { 80240 };
    SpellEffectIndex const PERCENT_EFFECT = EFFECT_INDEX_0;

    /// The tracker, a dummy aura of 300 seconds the warlock casts at himself while his bane stands on a target; its proc
    /// flags and the world's proc row make every damage event of his reach its on-proc row.
    uint32 const HAVOC_TRACKER = 85466;
    uint32 const HAVOC_TRACKER_RANKS[] = { HAVOC_TRACKER };

    /// The copy: fire damage the warlock casts at the baned unit with the share as its base points.
    uint32 const HAVOC_COPY = 85455;

    /// The spells whose damage is not copied, each measured on dummies and bosses (October 2010 to July 2011): the copy
    /// itself (it is on the baned target), Seed of Corruption's explosion and Hellfire's tick at the units around the
    /// warlock ("the explosion from Seed does not produce extra procs from Havoc, nor does Hellfire"). 85455 and 27285
    /// are the copy and the explosion; 5857 is the tick the channel's aura casts at each unit around him. Hellfire's
    /// burn of the warlock himself (1949) is not in the table: the damage he took from it is copied.
    uint32 const NOT_COPIED[] =
    {
        5857,       // Hellfire's tick at the units around the warlock
        27285,      // Seed of Corruption's explosion
        85455,      // Bane of Havoc's copy
    };

    /// The percent the bane copies: its first effect in the client's data (15); 0 when the data lacks it.
    int32 HavocPercent()
    {
        SpellEntry const* bane = sSpellStore.LookupEntry(BANE_OF_HAVOC[0]);
        return bane ? bane->CalculateSimpleValue(PERCENT_EFFECT) : 0;
    }

    /// `damage` as the signed amount the leaves take: at most INT32_MAX.
    int32 Signed(uint32 damage)
    {
        return damage > uint32(INT32_MAX) ? INT32_MAX : int32(damage);
    }

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 80240: the bane's holder once it is on its target (`real`: at the call after the holder is added and its auras
    /// applied; not at the call before the stacking checks). The warlock casts the tracker at himself, triggered, as his
    /// own cast. A recast of the bane at the same target or a bane that moves to another is a new holder after the old
    /// holder's removal (which took the tracker), so the tracker is cast again. Nothing for an aura whose caster cannot
    /// be found.
    SpellHandlerOutcome<void> HavocApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.caster)
        {
            ctx.CastTriggeredFrom(*ctx.caster, *ctx.caster, HAVOC_TRACKER);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 80240: the bane's holder taken off its target, however it ends but with its unit's deletion (the engine runs no
    /// removal row then): the bane moved to another target, overwritten by another bane, dispelled, run out, taken by
    /// the target's death. The warlock's tracker goes with it. Nothing for an aura whose caster cannot be found; a
    /// tracker left on a caster that was away stands inert (the warlock's tracked single-target list holds no bane) until
    /// its own duration ends.
    SpellHandlerOutcome<void> HavocRemoved(AuraRemoveContext& ctx)
    {
        if (ctx.caster)
        {
            ctx.RemoveAura(*ctx.caster, HAVOC_TRACKER);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85466: the tracker's on-proc row, which the engine reaches for each damage event of the warlock that the data's
    /// flags and the world's row take (a direct hit, a tick, each unit of an area spell, his burn of himself). CANT_TRIGGER
    /// for an effect but the first, when the warlock's bane stands on no unit (the unit it stands on is the one his
    /// tracked single-target list names, found on his map and alive: OnProcContext::TrackedSingleTarget), for an event
    /// Warlock::HavocCopies refuses and for a share of 0; otherwise the warlock casts the copy at the baned unit with the
    /// share of the event's damage (the damage after the victim's own absorbs and resistances, a crit included) as its
    /// base points: OK once cast, FAILED when the cast was not made.
    ProcOutcome HavocProcs(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        Unit* const baned = ctx.TrackedSingleTarget(BANE_OF_HAVOC[0]);
        uint32 const procSpellId = ctx.procSpell ? ctx.procSpell->ID : 0;
        if (!baned || !Warlock::HavocCopies(procSpellId, ctx.victim != NULL, Signed(ctx.damage), ctx.victim == baned))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        int32 const share = Warlock::HavocShare(Signed(ctx.damage), HavocPercent());
        if (share <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { share, 0, 0 };
        return ProcOutcome::Return(ctx.CastTriggered(*baned, HAVOC_COPY, basePoints)
                                   ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warlock::RegisterBaneOfHavoc(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraApplyHook>(registry, BANE_OF_HAVOC, &HavocApplied) +
           RegisterRanks<AuraRemoveHook>(registry, BANE_OF_HAVOC, &HavocRemoved) +
           RegisterRanks<OnProcHook>(registry, HAVOC_TRACKER_RANKS, &HavocProcs);
}

int32 Warlock::HavocShare(int32 damage, int32 percent)
{
    if (damage <= 0 || percent <= 0)
    {
        return 0;
    }
    int64 const share = int64(damage) * int64(percent) / 100;
    return share > int64(INT32_MAX) ? INT32_MAX : int32(share);
}

bool Warlock::HavocCopies(uint32 procSpellId, bool hasVictim, int32 damage, bool victimIsBaned)
{
    if (!procSpellId || !hasVictim || damage <= 0 || victimIsBaned)
    {
        return false;
    }
    for (uint32 skipped : NOT_COPIED)
    {
        if (skipped == procSpellId)
        {
            return false;
        }
    }
    return true;
}
