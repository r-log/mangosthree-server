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

#include "spells/classes/priest/shadow/VampiricTouch.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const VAMPIRIC_TOUCH[] = { 34914 };

    /// The mana the priest's party gets back: Replenishment.
    uint32 const REPLENISHMENT = 57669;

    /// 34914: Vampiric Touch: the proc of its two dummy effects (0 and 2; its effect 1 is the periodic damage, whose
    /// proc handler is the engine's own): when the other unit of the event is alive and is the aura's caster, the
    /// caster casts Replenishment at himself, triggered by the aura, as his own cast. Only the first effect casts, so
    /// one hit gives one Replenishment. FAILED for the third effect and for an event with no other unit, a dead one or
    /// one that is not the aura's caster. OK once cast, with no hidden cooldown. The cast passes no item: no
    /// priest's Vampiric Touch is cast from an item.
    ProcOutcome VampiricTouchProc(OnProcContext& ctx)
    {
        if (!Priest::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.victim || !ctx.victim->IsAlive())
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (ctx.aura.CasterGuid() != ctx.victim->GetObjectGuid())
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        ctx.CastTriggeredFrom(*ctx.victim, *ctx.victim, REPLENISHMENT);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Priest::RegisterVampiricTouch(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, VAMPIRIC_TOUCH, &VampiricTouchProc);
}
